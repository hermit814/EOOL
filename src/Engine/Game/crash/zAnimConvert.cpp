#include "xCommon.h"
#include "crash/zAnimConvert.h"

#include "crash/zGoolLog.h"
#include "xstransvc.h"

#include <rwcore.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define RW_ID_ANIMANIMATION 0x1B
#define ANIM_VERSION 0x100
#define HANIM_STD_TYPE 1
#define HANIM_KEY_SIZE 0x24 // a standard keyframe in the file: prev offsets count in these
#define SKB_MAGIC '1BKS'    // iAnimBoneCount's check
#define SKB_FPS 30.0f
#define SKB_MAX_FRAME 0x7FFF
#define SKB_MAX_BONES 0xFFFF

// iAnimSKBHeader as the GameCube lays it out (the pointer is 32 bits there)
struct zSKBHeader
{
    U32 Magic;
    U32 ExtractedData;
    U16 BoneCount;
    U16 TimeCount;
    U16 KeyCount;
    U16 TranCount;
    F32 Scale[3];
};

struct zSKBKey
{
    U16 Frame; // 30 Hz; bit 15: the quaternion's real part is negative
    U16 TranIndex;
    S16 Quat[3];
};

struct zAnimKey
{
    S32 bone;
    F32 time;
    F32 q[4]; // x, y, z, w
    F32 t[3];
};

static void* Alloc(U32 size)
{
    return RWSRCGLOBAL(memoryFuncs).rwmalloc(size ? size : 1, 0);
}

static void Free(void* p)
{
    if (p)
        RWSRCGLOBAL(memoryFuncs).rwfree(p);
}

// ----------------------------------------------------------------------------
// Reading, in either byte order
// ----------------------------------------------------------------------------

struct zAnimReader
{
    const U8* p;
    const U8* end;
    S32 big; // big-endian
};

static U32 RdU32(zAnimReader* r)
{
    U32 v;
    if (r->p + 4 > r->end) {
        r->p = r->end + 1; // past the end: failure
        return 0;
    }
    if (r->big)
        v = ((U32)r->p[0] << 24) | (r->p[1] << 16) | (r->p[2] << 8) | r->p[3];
    else
        v = r->p[0] | (r->p[1] << 8) | (r->p[2] << 16) | ((U32)r->p[3] << 24);
    r->p += 4;
    return v;
}

static F32 RdF32(zAnimReader* r)
{
    U32 v = RdU32(r);
    F32 f;
    memcpy(&f, &v, 4);
    return f;
}

static S32 Plausible(U32 numFrames, F32 duration)
{
    return numFrames > 0 && numFrames < 0x100000 && duration >= 0.0f && duration < 3600.0f;
}

// The keyframes in file order, each with its bone (from the chain of previous keyframes:
// RenderWare stores every bone's key at the start time first, in bone order). The previous
// keyframe is a byte offset (RenderWare's files: 0x24 bytes a keyframe) or, from some tools,
// an index; which one is worked out from the whole file.
static zAnimKey* ReadKeys(zAnimReader* r, U32 numFrames, S32 isANM, S32* numBones)
{
    zAnimKey* keys = (zAnimKey*)Alloc(numFrames * sizeof(zAnimKey));
    U32* prev = (U32*)Alloc(numFrames * sizeof(U32));
    U32 i, lead = 0;
    S32 asOffsets = 1, asIndices = 1, bones;
    F32 t0 = 0.0f;

    if (!keys || !prev) {
        Free(keys);
        Free(prev);
        return NULL;
    }
    for (i = 0; i < numFrames; i++) {
        zAnimKey* k = &keys[i];
        if (isANM) { // time, rotation, translation, previous
            k->time = RdF32(r);
            k->q[0] = RdF32(r);
            k->q[1] = RdF32(r);
            k->q[2] = RdF32(r);
            k->q[3] = RdF32(r);
        } else { // SKA: rotation (conjugated), translation, time, previous
            k->q[0] = -RdF32(r);
            k->q[1] = -RdF32(r);
            k->q[2] = -RdF32(r);
            k->q[3] = RdF32(r);
        }
        k->t[0] = RdF32(r);
        k->t[1] = RdF32(r);
        k->t[2] = RdF32(r);
        if (!isANM)
            k->time = RdF32(r);
        prev[i] = RdU32(r);
        if (r->p > r->end) {
            Free(keys);
            Free(prev);
            return NULL;
        }
        if (i == 0)
            t0 = k->time;
        if (i == lead && k->time == t0)
            lead++; // the leading keys: one per bone
    }

    // how the previous keyframes are given: each later key's must be an earlier key of the
    // same bone, earlier in time
    for (i = lead; i < numFrames; i++) {
        U32 o = prev[i] / HANIM_KEY_SIZE;
        if (prev[i] % HANIM_KEY_SIZE || o >= i || keys[o].time > keys[i].time)
            asOffsets = 0;
        if (prev[i] >= i || keys[prev[i]].time > keys[i].time)
            asIndices = 0;
    }
    if (!asOffsets && !asIndices) {
        Free(keys);
        Free(prev);
        return NULL;
    }

    bones = 0;
    for (i = 0; i < numFrames; i++) {
        if (i < lead)
            keys[i].bone = bones++;
        else
            keys[i].bone = keys[asOffsets ? prev[i] / HANIM_KEY_SIZE : prev[i]].bone;
    }
    Free(prev);
    *numBones = bones;
    return keys;
}

// ----------------------------------------------------------------------------
// SKB1
// ----------------------------------------------------------------------------

static S32 CmpU16(const void* a, const void* b)
{
    return (S32)*(const U16*)a - (S32)*(const U16*)b;
}

static U16 ToFrame(F32 time)
{
    F32 f = time * SKB_FPS + 0.5f;
    if (f < 0.0f)
        f = 0.0f;
    if (f > SKB_MAX_FRAME)
        f = SKB_MAX_FRAME;
    return (U16)f;
}

static void* BuildSKB(const zAnimKey* in, U32 numIn, S32 numBones, U32* outsize)
{
    // per bone: its keys sorted by time, starting at frame 0 and ending at the last frame
    S32* counts;
    S32* starts;
    U16* times = NULL;
    zAnimKey* keys = NULL;
    U16* keyFrames = NULL;
    U32 numTimes = 0, numKeys = 0, i, size;
    S32 b, j, last = 0;
    U8* out;
    zSKBHeader* h;
    zSKBKey* sk;
    U16* st;
    S16* tr;
    U16* off;
    F32 maxT[3] = { 0.0f, 0.0f, 0.0f }, scale[3];

    if (numBones <= 0 || numBones > SKB_MAX_BONES)
        return NULL;
    counts = (S32*)Alloc(numBones * sizeof(S32) * 2);
    if (!counts)
        return NULL;
    starts = counts + numBones;
    memset(counts, 0, numBones * sizeof(S32));

    for (i = 0; i < numIn; i++) {
        if (ToFrame(in[i].time) > last)
            last = ToFrame(in[i].time);
    }
    for (i = 0; i < numIn; i++)
        counts[in[i].bone]++;
    // room for a key added at frame 0 and one at the last frame per bone, and a second key
    // for one-key bones
    for (b = 0; b < numBones; b++)
        numKeys += counts[b] + 2;
    keys = (zAnimKey*)Alloc(numKeys * sizeof(zAnimKey));
    keyFrames = (U16*)Alloc(numKeys * sizeof(U16) * 2);
    if (!keys || !keyFrames)
        goto fail;

    // bucket by bone, in file order (each bone's keys come in time order)
    numKeys = 0;
    for (b = 0; b < numBones; b++) {
        starts[b] = numKeys;
        S32 n0 = numKeys;
        for (i = 0; i < numIn; i++) {
            if (in[i].bone != b)
                continue;
            if (numKeys > (U32)n0 && ToFrame(in[i].time) <= ToFrame(keys[numKeys - 1].time))
                keys[numKeys - 1] = in[i]; // same 30 Hz frame: the later key
            else
                keys[numKeys++] = in[i];
        }
        if (numKeys == (U32)n0)
            goto fail; // a bone with no keys
        // start at frame 0 and end at the last frame (holding the first / last pose)
        if (ToFrame(keys[n0].time) != 0) {
            memmove(&keys[n0 + 1], &keys[n0], (numKeys - n0) * sizeof(zAnimKey));
            keys[n0].time = 0.0f;
            numKeys++;
        }
        if (ToFrame(keys[numKeys - 1].time) != last || numKeys - n0 < 2) {
            keys[numKeys] = keys[numKeys - 1];
            keys[numKeys].time = (F32)last / SKB_FPS;
            numKeys++;
        }
        counts[b] = numKeys - n0;
    }

    // every distinct key time
    for (i = 0; i < numKeys; i++)
        keyFrames[i] = ToFrame(keys[i].time);
    memcpy(keyFrames + numKeys, keyFrames, numKeys * sizeof(U16));
    qsort(keyFrames + numKeys, numKeys, sizeof(U16), CmpU16);
    times = keyFrames + numKeys;
    for (i = 0; i < numKeys; i++) {
        if (!numTimes || times[numTimes - 1] != times[i])
            times[numTimes++] = times[i];
    }
    if (numKeys > 0xFFFF || numTimes > 0xFFFF)
        goto fail;
    if (numTimes == 1 && numKeys != (U32)numBones * 2)
        goto fail; // can't happen: one time means two keys (both frame 0) per bone

    // translations: one per key, 16 bits per axis with a scale per axis
    for (i = 0; i < numKeys; i++) {
        for (j = 0; j < 3; j++) {
            if (fabs(keys[i].t[j]) > maxT[j])
                maxT[j] = (F32)fabs(keys[i].t[j]);
        }
    }
    for (j = 0; j < 3; j++)
        scale[j] = maxT[j] > 0.0f ? maxT[j] / 32767.0f : 1.0f;

    size = sizeof(zSKBHeader) + numKeys * sizeof(zSKBKey) + ((numTimes + 1) & ~1) * sizeof(U16)
           + ((numKeys * 3 + 1) & ~1) * sizeof(S16) + numTimes * numBones * sizeof(U16);
    out = (U8*)Alloc(size);
    if (!out)
        goto fail;
    memset(out, 0, size);
    h = (zSKBHeader*)out;
    h->Magic = SKB_MAGIC;
    h->ExtractedData = 0;
    h->BoneCount = (U16)numBones;
    h->TimeCount = (U16)numTimes;
    h->KeyCount = (U16)numKeys;
    h->TranCount = (U16)numKeys;
    h->Scale[0] = scale[0];
    h->Scale[1] = scale[1];
    h->Scale[2] = scale[2];
    sk = (zSKBKey*)(h + 1);
    st = (U16*)(sk + numKeys);
    tr = (S16*)(st + ((numTimes + 1) & ~1));
    off = (U16*)(tr + ((numKeys * 3 + 1) & ~1));

    for (i = 0; i < numKeys; i++) {
        const zAnimKey* k = &keys[i];
        F32 qx = k->q[0], qy = k->q[1], qz = k->q[2], qw = k->q[3];
        F32 len = (F32)sqrt(qx * qx + qy * qy + qz * qz + qw * qw);
        if (len < 1e-6f) {
            qx = qy = qz = 0.0f;
            qw = 1.0f;
        } else {
            qx /= len;
            qy /= len;
            qz /= len;
            qw /= len;
        }
        sk[i].Frame = ToFrame(k->time) | (qw < 0.0f ? 0x8000 : 0);
        sk[i].TranIndex = (U16)i;
        sk[i].Quat[0] = (S16)floor(qx * 32767.0f + 0.5f);
        sk[i].Quat[1] = (S16)floor(qy * 32767.0f + 0.5f);
        sk[i].Quat[2] = (S16)floor(qz * 32767.0f + 0.5f);
        for (j = 0; j < 3; j++)
            tr[i * 3 + j] = (S16)floor(k->t[j] / scale[j] + (k->t[j] >= 0.0f ? 0.5f : -0.5f));
    }
    memcpy(st, times, numTimes * sizeof(U16));

    // for every time and bone, the bone's key at or before it that has a key after it
    for (i = 0; i < numTimes; i++) {
        for (b = 0; b < numBones; b++) {
            S32 k0 = starts[b], kEnd = starts[b] + counts[b] - 1;
            while (k0 + 1 < kEnd && (sk[k0 + 1].Frame & 0x7FFF) <= times[i])
                k0++;
            off[i * numBones + b] = (U16)k0;
        }
    }

    Free(keys);
    Free(keyFrames);
    Free(counts);
    *outsize = size;
    return out;

fail:
    Free(keys);
    Free(keyFrames);
    Free(counts);
    return NULL;
}

void* zAnimConvert_ToSKB(const void* data, U32 size, S32 isANM, U32* outsize, U32 aid)
{
    zAnimReader r;
    U32 numFrames = 0, order;
    F32 duration = 0.0f;
    zAnimKey* keys = NULL;
    S32 numBones = 0;
    void* skb;

    for (order = 0; order < 2; order++) { // little-endian (as written on PC), then big
        r.p = (const U8*)data;
        r.end = (const U8*)data + size;
        r.big = order;
        if (isANM) {
            U32 type = RdU32(&r), version, typeID;
            if (type != RW_ID_ANIMANIMATION)
                continue;
            RdU32(&r); // chunk size
            RdU32(&r); // library version
            version = RdU32(&r);
            typeID = RdU32(&r);
            if (version != ANIM_VERSION)
                continue;
            if (typeID != HANIM_STD_TYPE) {
                zGoolLog("ANM 0x%08X: keyframe type %d isn't supported (standard HAnim keyframes are)", aid, typeID);
                return NULL;
            }
        }
        numFrames = RdU32(&r);
        RdU32(&r); // flags
        duration = RdF32(&r);
        if (r.p <= r.end && Plausible(numFrames, duration))
            break;
    }
    if (order == 2) {
        zGoolLog("%s 0x%08X: not a RenderWare animation", isANM ? "ANM" : "SKA", aid);
        return NULL;
    }
    keys = ReadKeys(&r, numFrames, isANM, &numBones);
    if (!keys) {
        zGoolLog("%s 0x%08X: bad keyframes", isANM ? "ANM" : "SKA", aid);
        return NULL;
    }
    skb = BuildSKB(keys, numFrames, numBones, outsize);
    Free(keys);
    if (!skb)
        zGoolLog("%s 0x%08X: couldn't convert (%d keyframes, %d bones)", isANM ? "ANM" : "SKA", aid, numFrames,
                 numBones);
    else
        zGoolLog("%s 0x%08X: %d bones, %d keyframes, %.2f s", isANM ? "ANM" : "SKA", aid, numBones, numFrames,
                 duration);
    return skb;
}

void* zAnimConvert_SKA_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize)
{
    void* skb = indata && insize ? zAnimConvert_ToSKB(indata, insize, 0, outsize, assetid) : NULL;
    if (!skb)
        *outsize = 0;
    return skb;
}

void* zAnimConvert_ANM_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize)
{
    void* skb = indata && insize ? zAnimConvert_ToSKB(indata, insize, 1, outsize, assetid) : NULL;
    if (!skb)
        *outsize = 0;
    return skb;
}

void zAnimConvert_Unload(void* userdata, U32)
{
    Free(userdata);
}


// ----------------------------------------------------------------------------
// The older ANIM layout ('BNIM' assets)
// ----------------------------------------------------------------------------
//
// Earlier EvilEngine games (The Incredibles' decompilation shows it) keep skeletal
// animations in an older version of the same '1BKS' format: a 32-bit key count; keys of a
// time index, a full 16-bit quaternion and a 16-bit translation each; key times as floats in
// seconds; and the same per-time, per-bone key offsets. It's rewritten into the current
// layout, which plays the same keys: times on the 30 Hz clock (kept strictly increasing),
// the quaternion as x, y, z with the sign of w, the translations and their scale unchanged.

struct zOldSKBHeader
{
    U32 Magic;
    U32 ExtractedData;
    U16 BoneCount;
    U16 TimeCount;
    U32 KeyCount;
    F32 Scale[3];
};

struct zOldSKBKey
{
    U16 TimeIndex;
    S16 Quat[4];
    S16 Tran[3];
};

static U32 Swap32(U32 v)
{
    return (v >> 24) | ((v >> 8) & 0xFF00) | ((v << 8) & 0xFF0000) | (v << 24);
}

static U16 Swap16(U16 v)
{
    return (U16)((v >> 8) | (v << 8));
}

static U32 NewLayoutSize(U32 bones, U32 times, U32 keys)
{
    return sizeof(zSKBHeader) + keys * sizeof(zSKBKey) + ((times + 1) & ~1) * sizeof(U16) +
           ((keys * 3 + 1) & ~1) * sizeof(S16) + times * bones * sizeof(U16);
}

// The older layout keeps key offsets for every time but the last (playback never starts a
// segment at the last time)
static U32 OldOffsetRows(U32 times)
{
    return times > 1 ? times - 1 : 0;
}

static U32 OldLayoutSize(U32 bones, U32 times, U32 keys)
{
    return sizeof(zOldSKBHeader) + keys * sizeof(zOldSKBKey) + times * sizeof(F32) +
           OldOffsetRows(times) * bones * sizeof(U16);
}

// Whether the data is in the current layout already (what the read handler made)
static S32 IsCurrentLayout(const void* data, U32 size)
{
    const zSKBHeader* h = (const zSKBHeader*)data;
    return size >= sizeof(zSKBHeader) && h->Magic == SKB_MAGIC && h->TranCount == h->KeyCount &&
           NewLayoutSize(h->BoneCount, h->TimeCount, h->KeyCount) == size;
}

void* zAnimConvert_OldSKBtoSKB(const void* data, U32 size, U32* outsize, U32 aid)
{
    const U8* src = (const U8*)data;
    zOldSKBHeader oh;
    S32 swap;
    U32 bones, times, keys, i, j, total;
    U8* out;
    zSKBHeader* h;
    zSKBKey* sk;
    U16* st;
    S16* tr;
    U16* off;
    U16* frames;

    *outsize = 0;
    if (!data || size < sizeof(zOldSKBHeader))
        return NULL;
    memcpy(&oh, src, sizeof(oh));
    if (oh.Magic == SKB_MAGIC)
        swap = 0;
    else if (Swap32(oh.Magic) == SKB_MAGIC)
        swap = 1; // written for the other byte order
    else {
        zGoolLog("BNIM 0x%08X: not an animation ('1BKS')", aid);
        return NULL;
    }
    bones = swap ? Swap16(oh.BoneCount) : oh.BoneCount;
    times = swap ? Swap16(oh.TimeCount) : oh.TimeCount;
    keys = swap ? Swap32(oh.KeyCount) : oh.KeyCount;
    if (!swap && IsCurrentLayout(data, size)) { // the current layout already: a copy
        out = (U8*)Alloc(size);
        if (out)
            memcpy(out, data, size);
        *outsize = out ? size : 0;
        return out;
    }
    if (!bones || !times || !keys || keys > 0xFFFF || times > 0xFFFF || bones > 0xFFFF ||
        OldLayoutSize(bones, times, keys) > size) {
        zGoolLog("BNIM 0x%08X: bad counts (%d bones, %d times, %d keys, %d bytes)", aid, bones, times, keys, size);
        return NULL;
    }
    for (i = 0; i < 3; i++) {
        U32 v;
        memcpy(&v, &oh.Scale[i], 4);
        if (swap)
            v = Swap32(v);
        memcpy(&oh.Scale[i], &v, 4);
    }

    total = NewLayoutSize(bones, times, keys);
    out = (U8*)Alloc(total);
    frames = (U16*)Alloc(times * sizeof(U16));
    if (!out || !frames) {
        Free(out);
        Free(frames);
        return NULL;
    }
    memset(out, 0, total);
    h = (zSKBHeader*)out;
    h->Magic = SKB_MAGIC;
    h->BoneCount = (U16)bones;
    h->TimeCount = (U16)times;
    h->KeyCount = (U16)keys;
    h->TranCount = (U16)keys;
    h->Scale[0] = oh.Scale[0];
    h->Scale[1] = oh.Scale[1];
    h->Scale[2] = oh.Scale[2];
    sk = (zSKBKey*)(h + 1);
    st = (U16*)(sk + keys);
    tr = (S16*)(st + ((times + 1) & ~1));
    off = (U16*)(tr + ((keys * 3 + 1) & ~1));

    // the times, on the 30 Hz clock, each after the one before
    {
        const U8* tp = src + sizeof(zOldSKBHeader) + keys * sizeof(zOldSKBKey);
        for (i = 0; i < times; i++) {
            U32 v;
            F32 t;
            S32 f;
            memcpy(&v, tp + i * 4, 4);
            if (swap)
                v = Swap32(v);
            memcpy(&t, &v, 4);
            f = (S32)(t * SKB_FPS + 0.5f);
            if (f < 0)
                f = 0;
            if (i && f <= (S32)frames[i - 1])
                f = frames[i - 1] + 1;
            if (f > SKB_MAX_FRAME)
                f = SKB_MAX_FRAME;
            frames[i] = (U16)f;
            st[i] = (U16)f;
        }
    }

    // the keys
    for (i = 0; i < keys; i++) {
        const U8* kp = src + sizeof(zOldSKBHeader) + i * sizeof(zOldSKBKey);
        U16 ti;
        S16 q[4], t[3];
        F32 x, y, z, w, len;
        memcpy(&ti, kp, 2);
        memcpy(q, kp + 2, 8);
        memcpy(t, kp + 10, 6);
        if (swap) {
            ti = Swap16(ti);
            for (j = 0; j < 4; j++)
                q[j] = (S16)Swap16((U16)q[j]);
            for (j = 0; j < 3; j++)
                t[j] = (S16)Swap16((U16)t[j]);
        }
        if (ti >= times)
            ti = (U16)(times - 1);
        x = q[0] / 32767.0f;
        y = q[1] / 32767.0f;
        z = q[2] / 32767.0f;
        w = q[3] / 32767.0f;
        len = (F32)sqrt(x * x + y * y + z * z + w * w);
        if (len < 1e-6f) {
            x = y = z = 0.0f;
            w = 1.0f;
        } else {
            x /= len;
            y /= len;
            z /= len;
            w /= len;
        }
        sk[i].Frame = frames[ti] | (w < 0.0f ? 0x8000 : 0);
        sk[i].TranIndex = (U16)i;
        sk[i].Quat[0] = (S16)floor(x * 32767.0f + 0.5f);
        sk[i].Quat[1] = (S16)floor(y * 32767.0f + 0.5f);
        sk[i].Quat[2] = (S16)floor(z * 32767.0f + 0.5f);
        tr[i * 3 + 0] = t[0];
        tr[i * 3 + 1] = t[1];
        tr[i * 3 + 2] = t[2];
    }

    // the key offsets: the same table, the last time's row (never used) repeating the one before
    {
        const U8* op = src + sizeof(zOldSKBHeader) + keys * sizeof(zOldSKBKey) + times * sizeof(F32);
        U32 rows = OldOffsetRows(times);
        for (i = 0; i < rows * bones; i++) {
            U16 v;
            memcpy(&v, op + i * 2, 2);
            if (swap)
                v = Swap16(v);
            if (v + 1 >= keys)
                v = (U16)(keys >= 2 ? keys - 2 : 0); // keep k[0], k[1] inside the keys
            off[i] = v;
        }
        for (i = rows * bones; i < times * bones; i++)
            off[i] = rows ? off[i - bones] : 0;
    }

    Free(frames);
    zGoolLog("BNIM 0x%08X: %d bones, %d keys, %d times, %.2f s", aid, bones, keys, times, st[times - 1] / SKB_FPS);
    *outsize = total;
    return out;
}

void* zAnimConvert_BNIM_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize)
{
    void* skb = zAnimConvert_OldSKBtoSKB(indata, insize, outsize, assetid);
    if (!skb)
        *outsize = 0;
    return skb;
}

// ----------------------------------------------------------------------------
// Finding animations by ID
// ----------------------------------------------------------------------------

#define FOUND_MAX 128
#define ZANIMLIST_COUNT 10 // zAnimListAsset: ids[10] first

static U32 sFoundId[FOUND_MAX];
static void* sFoundSKB[FOUND_MAX];
static U32 sFoundSize[FOUND_MAX];
static S32 sFoundCount;

void* zAnimConvert_FindAnim(U32 assetid, U32* size)
{
    U32 sz = 0, type = 0, outsize = 0;
    void* buf;
    void* skb;
    PKRAssetTOCInfo info;
    S32 i;

    if (size)
        *size = 0;
    if (!assetid)
        return NULL;
    buf = xSTFindAsset(assetid, &sz);
    if (!buf)
        return NULL;
    if (size)
        *size = sz;
    if (xSTGetAssetInfo(assetid, &info) && info.typeref)
        type = info.typeref->typetag;
    if (type == 'BNIM' ? IsCurrentLayout(buf, sz) : (sz >= sizeof(zSKBHeader) && *(U32*)buf == SKB_MAGIC))
        return buf; // ANIM's format already (an ANIM, or a converted SKA, ANM or BNIM)

    if (type == 'ALST') {
        // an animation list where an animation was expected (a simple object's animation
        // list ID when the list's table isn't used): its first animation that's there,
        // idle first
        const U32* ids = (const U32*)buf;
        for (i = 0; i < ZANIMLIST_COUNT && (U32)((i + 1) * 4) <= sz; i++) {
            if (ids[i] && ids[i] != assetid) {
                void* anim = zAnimConvert_FindAnim(ids[i], size);
                if (anim && *(U32*)anim == SKB_MAGIC)
                    return anim;
            }
        }
        if (size)
            *size = 0;
        return NULL;
    }
    if (type != 'SKA ' && type != 'ANM ' && type != 'BNIM')
        return buf; // something else (a morph sequence...): as it is

    // the package didn't run the read handler: convert it now, once
    for (i = 0; i < sFoundCount; i++) {
        if (sFoundId[i] == assetid) {
            if (size)
                *size = sFoundSize[i];
            return sFoundSKB[i];
        }
    }
    if (sFoundCount == FOUND_MAX) {
        zGoolLog("0x%08X: too many animations converted on the fly", assetid);
        return NULL;
    }
    skb = type == 'BNIM' ? zAnimConvert_OldSKBtoSKB(buf, sz, &outsize, assetid)
                         : zAnimConvert_ToSKB(buf, sz, type == 'ANM ', &outsize, assetid);
    if (!skb)
        return NULL;
    sFoundId[sFoundCount] = assetid;
    sFoundSKB[sFoundCount] = skb;
    sFoundSize[sFoundCount] = outsize;
    sFoundCount++;
    if (size)
        *size = outsize;
    return skb;
}

void zAnimConvert_FreeFound()
{
    S32 i;
    for (i = 0; i < sFoundCount; i++)
        Free(sFoundSKB[i]);
    sFoundCount = 0;
}
