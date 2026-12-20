#include "crash/zRwClump.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define ID_STRUCT 0x01
#define ID_STRING 0x02
#define ID_EXTENSION 0x03
#define ID_CAMERA 0x05
#define ID_TEXTURE 0x06
#define ID_MATERIAL 0x07
#define ID_MATLIST 0x08
#define ID_FRAMELIST 0x0E
#define ID_GEOMETRY 0x0F
#define ID_CLUMP 0x10
#define ID_LIGHT 0x12
#define ID_ATOMIC 0x14
#define ID_GEOMETRYLIST 0x1A
#define ID_TEXTURENATIVE 0x15
#define ID_TEXDICTIONARY 0x16
#define ID_SKIN 0x116
#define ID_MATFX 0x120
#define ID_MESH 0x50E
#define ID_NATIVEDATA 0x510

#define GEO_TRISTRIP 0x01
#define GEO_TEXTURED 0x04
#define GEO_PRELIT 0x08
#define GEO_NORMALS 0x10
#define GEO_TEXTURED2 0x80
#define GEO_NATIVE 0x01000000
#define GEO_NATIVEINSTANCE 0x02000000

#define PLATFORM_GAMECUBE 6

#define MAX_TEXSETS 8
#define MAX_MORPHS 64

// ----------------------------------------------------------------------------
// Reading chunks
// ----------------------------------------------------------------------------

static U32 LE32(const U8* p)
{
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((U32)p[3] << 24);
}

static U32 LE16(const U8* p)
{
    return p[0] | (p[1] << 8);
}

static F32 LEF32(const U8* p)
{
    U32 v = LE32(p);
    F32 f;
    memcpy(&f, &v, 4);
    return f;
}

static U32 ChunkVersion(U32 libraryID)
{
    if (!(libraryID & 0xFFFF0000))
        return libraryID << 8;
    return (((libraryID >> 14) & 0x3FF00) + 0x30000) | ((libraryID >> 16) & 0x3F);
}

U32 zRwClump_LibraryVersion(U32 libraryID)
{
    return ChunkVersion(libraryID);
}

struct zCk
{
    U32 type;
    U32 size;
    U32 version;
    const U8* head;
    const U8* data;
    const U8* end;
};

static S32 ReadCk(const U8* p, const U8* end, zCk* c)
{
    if (!p || p + 12 > end)
        return 0;
    c->type = LE32(p);
    c->size = LE32(p + 4);
    c->version = ChunkVersion(LE32(p + 8));
    c->head = p;
    c->data = p + 12;
    if (c->size > (U32)(end - c->data))
        return 0;
    c->end = c->data + c->size;
    return 1;
}

static S32 FindCk(const U8* p, const U8* end, U32 type, zCk* c)
{
    while (ReadCk(p, end, c)) {
        if (c->type == type)
            return 1;
        p = c->end;
    }
    return 0;
}

// ----------------------------------------------------------------------------
// Writing
// ----------------------------------------------------------------------------

struct zWr
{
    U8* buf;
    U32 size;
    U32 cap;
    U32 lib;
    U32 version;
    S32 failed;
};

static void Reserve(zWr* w, U32 extra)
{
    U8* nb;
    U32 cap;
    if (w->failed || w->size + extra <= w->cap)
        return;
    cap = w->cap ? w->cap : 0x10000;
    while (cap < w->size + extra)
        cap *= 2;
    nb = (U8*)zRwAlloc(cap);
    if (!nb) {
        w->failed = 1;
        return;
    }
    if (w->buf) {
        memcpy(nb, w->buf, w->size);
        zRwFree(w->buf);
    }
    w->buf = nb;
    w->cap = cap;
}

static void PutBytes(zWr* w, const void* p, U32 n)
{
    Reserve(w, n);
    if (w->failed)
        return;
    memcpy(w->buf + w->size, p, n);
    w->size += n;
}

static void Put32(zWr* w, U32 v)
{
    U8 b[4] = { (U8)v, (U8)(v >> 8), (U8)(v >> 16), (U8)(v >> 24) };
    PutBytes(w, b, 4);
}

static void PutF(zWr* w, F32 f)
{
    U32 v;
    memcpy(&v, &f, 4);
    Put32(w, v);
}

static U32 Begin(zWr* w, U32 type)
{
    U32 at = w->size;
    Put32(w, type);
    Put32(w, 0);
    Put32(w, w->lib);
    return at;
}

static void End(zWr* w, U32 at)
{
    U32 n = w->size - at - 12;
    if (w->failed)
        return;
    w->buf[at + 4] = (U8)n;
    w->buf[at + 5] = (U8)(n >> 8);
    w->buf[at + 6] = (U8)(n >> 16);
    w->buf[at + 7] = (U8)(n >> 24);
}

static void CopyRestamped(zWr* w, const zCk* c);

// The chunks from p to end, each restamped
static void CopyChildren(zWr* w, const U8* p, const U8* end)
{
    zCk c;
    while (ReadCk(p, end, &c)) {
        CopyRestamped(w, &c);
        p = c.end;
    }
}

// A texture as a material or MatFX holds it (texture chunk at p): restamped
static const U8* CopyTextureAt(zWr* w, const U8* p, const U8* end)
{
    zCk c;
    if (!ReadCk(p, end, &c))
        return end;
    CopyRestamped(w, &c);
    return c.end;
}

// MatFX material data: effect records, some with textures in them
static void CopyMatFX(zWr* w, const zCk* c)
{
    const U8* p = c->data;
    const U8* end = c->end;
    U32 at = Begin(w, c->type), i;

    if (p + 4 > end) {
        PutBytes(w, p, (U32)(end - p));
        End(w, at);
        return;
    }
    PutBytes(w, p, 4); // effects
    p += 4;
    for (i = 0; i < 2 && p + 4 <= end; i++) {
        U32 type = LE32(p);
        PutBytes(w, p, 4);
        p += 4;
        switch (type) {
        case 1: // bump map: coefficient, then two textures each after a flag
            if (p + 8 > end)
                break;
            PutBytes(w, p, 8);
            p += 4;
            if (LE32(p)) {
                p += 4;
                p = CopyTextureAt(w, p, end);
            } else {
                p += 4;
            }
            if (p + 4 > end)
                break;
            PutBytes(w, p, 4);
            if (LE32(p)) {
                p += 4;
                p = CopyTextureAt(w, p, end);
            } else {
                p += 4;
            }
            break;
        case 2: // environment map: coefficient, frame buffer alpha, flag, texture
            if (p + 12 > end)
                break;
            PutBytes(w, p, 12);
            p += 12;
            if (LE32(p - 4))
                p = CopyTextureAt(w, p, end);
            break;
        case 4: // dual: blend modes, flag, texture
            if (p + 12 > end)
                break;
            PutBytes(w, p, 12);
            p += 12;
            if (LE32(p - 4))
                p = CopyTextureAt(w, p, end);
            break;
        default: // none, UV transform
            break;
        }
    }
    if (p < end)
        PutBytes(w, p, (U32)(end - p));
    End(w, at);
}

// A light's struct: before 3.3 the cone angle was a tangent
static void CopyLight(zWr* w, const zCk* c)
{
    zCk st;
    U32 at = Begin(w, c->type);
    const U8* p = c->data;
    if (FindCk(p, c->end, ID_STRUCT, &st) && st.size >= 24) {
        U32 sat = Begin(w, ID_STRUCT);
        PutBytes(w, st.data, 16);
        if (st.version < 0x30300) {
            F32 a = LEF32(st.data + 16);
            PutF(w, -1.0f / (F32)sqrt(a * a + 1.0f));
        } else {
            PutBytes(w, st.data + 16, 4);
        }
        PutBytes(w, st.data + 20, st.size - 20);
        End(w, sat);
        p = st.end;
    }
    CopyChildren(w, p, c->end);
    End(w, at);
}

static void CopyRestamped(zWr* w, const zCk* c)
{
    U32 at;
    switch (c->type) {
    case ID_EXTENSION:
    case ID_TEXTURE:
    case ID_CAMERA:
    case ID_TEXTURENATIVE:
    case ID_TEXDICTIONARY:
        at = Begin(w, c->type);
        CopyChildren(w, c->data, c->end);
        End(w, at);
        return;
    case ID_LIGHT:
        CopyLight(w, c);
        return;
    case ID_MATFX:
        CopyMatFX(w, c);
        return;
    }
    at = Begin(w, c->type);
    PutBytes(w, c->data, c->size);
    End(w, at);
}

// ----------------------------------------------------------------------------
// Geometry
// ----------------------------------------------------------------------------

struct zMesh
{
    U32 mat;
    U32 n;
    U32* idx;
};

struct zMorph
{
    F32 sphere[4];
    F32* verts;
    F32* normals;
};

struct zGeo
{
    U32 flags;
    S32 numTris, numVerts, numMorphs, numSets;
    F32 surf[3];
    U8* colors;
    F32* uv[MAX_TEXSETS];
    U16* tris; // v0, v1, v2, material
    zMorph morph[MAX_MORPHS];
    // materials: each entry's material chunk
    S32 numMats;
    zCk* mats;
    // meshes
    U32 meshFlags;
    S32 numMeshes;
    zMesh* meshes;
    S32 meshesHaveIndices;
    // skin
    S32 hasSkin;
    U8 numBones, numUsed, maxWeights;
    U8 used[256];
    U8* skinIdx;
    F32* skinW;
    F32* inv;
    // other extension chunks, carried over
    S32 numOther;
    zCk other[32];
    // the GameCube's native geometry, carried over
    S32 nativeKeep;
    const U8* structTail; // the struct after the counts (and old surface properties)
    U32 structTailSize;
    S32 hasExt;
    zCk ext;
};

struct zConv
{
    char* err;
    U32 errSize;
    U32 version; // the library version written
};

static S32 Fail(zConv* cv, const char* msg)
{
    if (cv->err && cv->errSize) {
        strncpy(cv->err, msg, cv->errSize - 1);
        cv->err[cv->errSize - 1] = 0;
    }
    return 0;
}

static void FreeGeo(zGeo* g)
{
    S32 i;
    zRwFree(g->colors);
    for (i = 0; i < MAX_TEXSETS; i++)
        zRwFree(g->uv[i]);
    zRwFree(g->tris);
    for (i = 0; i < g->numMorphs && i < MAX_MORPHS; i++) {
        zRwFree(g->morph[i].verts);
        zRwFree(g->morph[i].normals);
    }
    zRwFree(g->mats);
    for (i = 0; i < g->numMeshes; i++)
        zRwFree(g->meshes[i].idx);
    zRwFree(g->meshes);
    zRwFree(g->skinIdx);
    zRwFree(g->skinW);
    zRwFree(g->inv);
    memset(g, 0, sizeof(*g));
}

static void* Calloc(U32 n)
{
    void* p = zRwAlloc(n);
    if (p)
        memset(p, 0, n);
    return p;
}

static S32 AllocVertexData(zConv* cv, zGeo* g)
{
    S32 i, n = g->numVerts;
    if (g->flags & GEO_PRELIT) {
        g->colors = (U8*)Calloc(n * 4);
        if (!g->colors)
            return Fail(cv, "out of memory");
    }
    for (i = 0; i < g->numSets; i++) {
        g->uv[i] = (F32*)Calloc(n * 8);
        if (!g->uv[i])
            return Fail(cv, "out of memory");
    }
    for (i = 0; i < g->numMorphs; i++) {
        g->morph[i].verts = (F32*)Calloc(n * 12);
        if (!g->morph[i].verts)
            return Fail(cv, "out of memory");
        if (g->flags & GEO_NORMALS) {
            g->morph[i].normals = (F32*)Calloc(n * 12);
            if (!g->morph[i].normals)
                return Fail(cv, "out of memory");
        }
    }
    return 1;
}

static void ReadFloats(F32* dst, const U8* src, S32 n)
{
    S32 i;
    for (i = 0; i < n; i++)
        dst[i] = LEF32(src + i * 4);
}

// The mesh plugin: its header and, for generic geometry, the indices
static S32 ReadMeshes(zConv* cv, zGeo* g, const zCk* c)
{
    const U8* p = c->data;
    S32 i, native = (g->flags & GEO_NATIVE) != 0, hasData;
    U32 headerSize;
    if (c->size < 12)
        return Fail(cv, "bad mesh plugin");
    g->meshFlags = LE32(p);
    g->numMeshes = (S32)LE32(p + 4);
    if (g->numMeshes < 0 || g->numMeshes > 0x10000)
        return Fail(cv, "bad mesh plugin");
    headerSize = 12 + 8 * g->numMeshes;
    hasData = c->size > headerSize;
    g->meshes = (zMesh*)Calloc(g->numMeshes * sizeof(zMesh) + 1);
    if (!g->meshes)
        return Fail(cv, "out of memory");
    p += 12;
    for (i = 0; i < g->numMeshes; i++) {
        zMesh* m = &g->meshes[i];
        if (p + 8 > c->end)
            return Fail(cv, "bad mesh plugin");
        m->n = LE32(p);
        m->mat = LE32(p + 4);
        p += 8;
        if (!native || hasData) {
            U32 j, sz = native ? 2 : 4; // War Drum keeps 16-bit indices in native data
            if (p + m->n * sz > c->end)
                return Fail(cv, "bad mesh plugin");
            m->idx = (U32*)zRwAlloc(m->n * 4 + 4);
            if (!m->idx)
                return Fail(cv, "out of memory");
            for (j = 0; j < m->n; j++)
                m->idx[j] = sz == 4 ? LE32(p + j * 4) : LE16(p + j * 2);
            p += m->n * sz;
        }
    }
    g->meshesHaveIndices = !native || hasData;
    return 1;
}

// A skin in the generic layout (either the 3.3 and older one or the newer one)
static S32 ReadSkin(zConv* cv, zGeo* g, const zCk* c)
{
    const U8* p = c->data;
    const U8* end = c->end;
    S32 n = g->numVerts, i, old;
    U32 need;
    if (c->size < 4)
        return Fail(cv, "bad skin");
    g->numBones = p[0];
    g->numUsed = p[1];
    g->maxWeights = p[2];
    old = p[1] == 0;
    p += 4;
    need = (old ? 0 : g->numUsed) + n * 4 + n * 16 + g->numBones * (64 + (old ? 4 : 0));
    if ((U32)(end - p) < need)
        return 0; // not the generic layout (another platform's): left out
    if (!old) {
        memcpy(g->used, p, g->numUsed);
        p += g->numUsed;
    }
    g->skinIdx = (U8*)zRwAlloc(n * 4 + 4);
    g->skinW = (F32*)zRwAlloc(n * 16 + 4);
    g->inv = (F32*)zRwAlloc(g->numBones * 64 + 4);
    if (!g->skinIdx || !g->skinW || !g->inv)
        return Fail(cv, "out of memory");
    memcpy(g->skinIdx, p, n * 4);
    p += n * 4;
    ReadFloats(g->skinW, p, n * 4);
    p += n * 16;
    for (i = 0; i < g->numBones; i++) {
        if (old)
            p += 4; // 0xDEADDEAD
        ReadFloats(g->inv + i * 16, p, 16);
        p += 64;
    }
    if (old) { // the used bones and the most weights, as RenderWare works them out
        U8 isUsed[256];
        S32 j;
        memset(isUsed, 0, sizeof(isUsed));
        g->maxWeights = 0;
        for (i = 0; i < n; i++) {
            S32 k = 0;
            for (j = 0; j < 4; j++) {
                if (g->skinW[i * 4 + j] != 0.0f) {
                    isUsed[g->skinIdx[i * 4 + j]] = 1;
                    k = j + 1;
                }
            }
            if (k > g->maxWeights)
                g->maxWeights = (U8)k;
        }
        g->numUsed = 0;
        for (i = 0; i < 256; i++) {
            if (isUsed[i])
                g->used[g->numUsed++] = (U8)i;
        }
    }
    g->hasSkin = 1;
    return 1;
}

// The used bones and the most weights per vertex, as RenderWare works them out
static void SkinUsage(zGeo* g)
{
    U8 isUsed[256];
    S32 i, j;
    memset(isUsed, 0, sizeof(isUsed));
    g->maxWeights = 0;
    for (i = 0; i < g->numVerts; i++) {
        S32 k = 0;
        for (j = 0; j < 4; j++) {
            if (g->skinW[i * 4 + j] != 0.0f) {
                isUsed[g->skinIdx[i * 4 + j]] = 1;
                k = j + 1;
            }
        }
        if (k > g->maxWeights)
            g->maxWeights = (U8)k;
    }
    g->numUsed = 0;
    for (i = 0; i < 256; i++) {
        if (isUsed[i])
            g->used[g->numUsed++] = (U8)i;
    }
}

// A skin in the oldest layout: in the atomic's extension (3.1 and before), its bones' hierarchy
// node info beside each inverse matrix (the hierarchy is in the frames' HAnim data too). It
// becomes the geometry's skin, in the current layout. FALSE if the chunk isn't one.
static S32 ReadAtomicSkin(zConv* cv, zGeo* g, const zCk* c)
{
    const U8* p = c->data;
    S32 numBones, numVerts, i;
    if (c->size < 8 || g->hasSkin || g->nativeKeep)
        return 0;
    numBones = (S32)LE32(p);
    numVerts = (S32)LE32(p + 4);
    if (numBones <= 0 || numBones > 256 || numVerts != g->numVerts ||
        c->size != 8 + (U32)numVerts * 20 + (U32)numBones * (12 + 64))
        return 0;
    p += 8;
    g->numBones = (U8)(numBones == 256 ? 255 : numBones);
    g->skinIdx = (U8*)zRwAlloc(numVerts * 4 + 4);
    g->skinW = (F32*)zRwAlloc(numVerts * 16 + 4);
    g->inv = (F32*)zRwAlloc(numBones * 64 + 4);
    if (!g->skinIdx || !g->skinW || !g->inv)
        return Fail(cv, "out of memory");
    memcpy(g->skinIdx, p, numVerts * 4);
    p += numVerts * 4;
    ReadFloats(g->skinW, p, numVerts * 4);
    p += numVerts * 16;
    for (i = 0; i < numBones; i++) {
        p += 12; // the node's ID, index and flags
        ReadFloats(g->inv + i * 16, p, 16);
        p += 64;
    }
    SkinUsage(g);
    g->hasSkin = 1;
    return 1;
}

static S32 ReadMaterials(zConv* cv, zGeo* g, const zCk* list)
{
    zCk st, c;
    const U8* p;
    S32 i, n, u = 0;
    if (!FindCk(list->data, list->end, ID_STRUCT, &st) || st.size < 4)
        return Fail(cv, "bad material list");
    n = (S32)LE32(st.data);
    if (n < 0 || n > 0x10000 || st.size < 4 + 4 * (U32)n)
        return Fail(cv, "bad material list");
    g->numMats = n;
    g->mats = (zCk*)Calloc((n + 1) * sizeof(zCk));
    if (!g->mats)
        return Fail(cv, "out of memory");
    p = st.end;
    for (i = 0; i < n; i++) {
        S32 ref = (S32)LE32(st.data + 4 + i * 4);
        if (ref >= 0 && ref < i) {
            g->mats[i] = g->mats[ref];
            continue;
        }
        if (!FindCk(p, list->end, ID_MATERIAL, &c))
            return Fail(cv, "missing material");
        g->mats[i] = c;
        p = c.end;
        u++;
    }
    return 1;
}

static S32 ReadGeometry(zConv* cv, zGeo* g, const zCk* geo)
{
    zCk st, c, ext, native;
    const U8* p;
    S32 i, haveNative = 0, haveSkin = 0;
    U32 platform = 0;
    zCk skinCk;

    memset(g, 0, sizeof(*g));
    if (!FindCk(geo->data, geo->end, ID_STRUCT, &st) || st.size < 16)
        return Fail(cv, "bad geometry");
    p = st.data;
    g->flags = LE32(p);
    g->numTris = (S32)LE32(p + 4);
    g->numVerts = (S32)LE32(p + 8);
    g->numMorphs = (S32)LE32(p + 12);
    p += 16;
    g->surf[0] = g->surf[1] = g->surf[2] = 1.0f;
    if (st.version < 0x34000) {
        if (p + 12 > st.end)
            return Fail(cv, "bad geometry");
        ReadFloats(g->surf, p, 3);
        p += 12;
    }
    if (g->numVerts < 0 || g->numVerts > 0xFFFF || g->numTris < 0 || g->numMorphs < 1 || g->numMorphs > MAX_MORPHS)
        return Fail(cv, "bad geometry counts");
    g->numSets = (g->flags >> 16) & 0xFF;
    if (!g->numSets)
        g->numSets = g->flags & GEO_TEXTURED2 ? 2 : (g->flags & GEO_TEXTURED ? 1 : 0);
    if (g->numSets > MAX_TEXSETS)
        return Fail(cv, "bad geometry flags");

    if (g->flags & GEO_NATIVE) {
        // native geometry: only the GameCube's own can be read here; it's carried over as
        // it is, its struct without the old surface properties
        g->nativeKeep = 1;
        g->structTail = p;
        g->structTailSize = (U32)(st.end - p);
        if (!FindCk(st.end, geo->end, ID_MATLIST, &c) || !ReadMaterials(cv, g, &c))
            return Fail(cv, "geometry without a material list");
        if (FindCk(c.end, geo->end, ID_EXTENSION, &ext)) {
            g->hasExt = 1;
            g->ext = ext;
            p = ext.data;
            while (ReadCk(p, ext.end, &c)) {
                if (c.type == ID_NATIVEDATA && FindCk(c.data, c.end, ID_STRUCT, &native) && native.size >= 4)
                    platform = LE32(native.data);
                p = c.end;
            }
        }
        if (platform != PLATFORM_GAMECUBE)
            return Fail(cv, "native geometry from another platform");
        return 1;
    }

    if (!AllocVertexData(cv, g))
        return 0;

    if (!(g->flags & GEO_NATIVE)) {
        S32 n = g->numVerts;
        U32 need = (g->flags & GEO_PRELIT ? n * 4 : 0) + g->numSets * n * 8 + g->numTris * 8;
        if ((U32)(st.end - p) < need)
            return Fail(cv, "geometry data cut short");
        if (g->colors) {
            memcpy(g->colors, p, n * 4);
            p += n * 4;
        }
        for (i = 0; i < g->numSets; i++) {
            ReadFloats(g->uv[i], p, n * 2);
            p += n * 8;
        }
        g->tris = (U16*)zRwAlloc(g->numTris * 8 + 8);
        if (!g->tris)
            return Fail(cv, "out of memory");
        for (i = 0; i < g->numTris; i++) {
            U32 a = LE32(p + i * 8), b = LE32(p + i * 8 + 4);
            g->tris[i * 4 + 0] = (U16)(a >> 16);
            g->tris[i * 4 + 1] = (U16)a;
            g->tris[i * 4 + 2] = (U16)(b >> 16);
            g->tris[i * 4 + 3] = (U16)b;
        }
        p += g->numTris * 8;
    }
    for (i = 0; i < g->numMorphs; i++) {
        U32 hasV, hasN;
        if (p + 24 > st.end)
            return Fail(cv, "geometry morph targets cut short");
        ReadFloats(g->morph[i].sphere, p, 4);
        hasV = LE32(p + 16);
        hasN = LE32(p + 20);
        p += 24;
        if (g->flags & GEO_NATIVE)
            continue;
        if (hasV) {
            if (p + g->numVerts * 12 > st.end)
                return Fail(cv, "geometry vertices cut short");
            ReadFloats(g->morph[i].verts, p, g->numVerts * 3);
            p += g->numVerts * 12;
        }
        if (hasN) {
            if (p + g->numVerts * 12 > st.end)
                return Fail(cv, "geometry normals cut short");
            if (g->morph[i].normals)
                ReadFloats(g->morph[i].normals, p, g->numVerts * 3);
            p += g->numVerts * 12;
        }
    }

    if (!FindCk(st.end, geo->end, ID_MATLIST, &c) || !ReadMaterials(cv, g, &c))
        return Fail(cv, "geometry without a material list");

    // its plugins
    if (FindCk(c.end, geo->end, ID_EXTENSION, &ext)) {
        p = ext.data;
        while (ReadCk(p, ext.end, &c)) {
            switch (c.type) {
            case ID_MESH:
                if (!ReadMeshes(cv, g, &c))
                    return 0;
                break;
            case ID_NATIVEDATA:
                if (FindCk(c.data, c.end, ID_STRUCT, &native) && native.size >= 4) {
                    platform = LE32(native.data);
                    haveNative = 1;
                }
                break;
            case ID_SKIN:
                skinCk = c;
                haveSkin = 1;
                break;
            default:
                if (g->numOther < (S32)(sizeof(g->other) / sizeof(g->other[0])))
                    g->other[g->numOther++] = c;
                break;
            }
            p = c.end;
        }
    }

    if (haveSkin && !ReadSkin(cv, g, &skinCk) && cv->err && cv->err[0])
        return 0;

    return 1;
}

static void WriteMaterial(zWr* w, const zGeo* g, const zCk* m)
{
    zCk st;
    const U8* p = m->data;
    U32 at = Begin(w, ID_MATERIAL), sat;
    if (FindCk(m->data, m->end, ID_STRUCT, &st) && st.size >= 16) {
        sat = Begin(w, ID_STRUCT);
        PutBytes(w, st.data, 16); // flags, color, unused, textured
        if (st.version > 0x30400 && st.size >= 28) {
            PutBytes(w, st.data + 16, 12);
        } else { // surface properties: the geometry's, before materials had them
            PutF(w, g->surf[0]);
            PutF(w, g->surf[1]);
            PutF(w, g->surf[2]);
        }
        End(w, sat);
        p = st.end;
    }
    CopyChildren(w, p, m->end); // texture, extension
    End(w, at);
}

static void WriteGeometry(zWr* w, const zGeo* g)
{
    U32 at = Begin(w, ID_GEOMETRY), st, ml, ext, i, j;
    S32 m, n = g->numVerts;

    if (g->nativeKeep) {
        st = Begin(w, ID_STRUCT);
        Put32(w, g->flags);
        Put32(w, g->numTris);
        Put32(w, n);
        Put32(w, g->numMorphs);
        PutBytes(w, g->structTail, g->structTailSize); // the morph targets' spheres
        End(w, st);
        ml = Begin(w, ID_MATLIST);
        st = Begin(w, ID_STRUCT);
        Put32(w, g->numMats);
        for (m = 0; m < g->numMats; m++)
            Put32(w, 0xFFFFFFFF);
        End(w, st);
        for (m = 0; m < g->numMats; m++)
            WriteMaterial(w, g, &g->mats[m]);
        End(w, ml);
        if (g->hasExt) {
            CopyRestamped(w, &g->ext);
        } else {
            ext = Begin(w, ID_EXTENSION);
            End(w, ext);
        }
        End(w, at);
        return;
    }

    st = Begin(w, ID_STRUCT);
    Put32(w, g->flags & ~(GEO_NATIVE | GEO_NATIVEINSTANCE));
    Put32(w, g->numTris);
    Put32(w, n);
    Put32(w, g->numMorphs);
    if (g->colors)
        PutBytes(w, g->colors, n * 4);
    for (m = 0; m < g->numSets; m++) {
        for (i = 0; i < (U32)n * 2; i++)
            PutF(w, g->uv[m][i]);
    }
    for (i = 0; i < (U32)g->numTris; i++) {
        const U16* t = g->tris + i * 4;
        Put32(w, ((U32)t[0] << 16) | t[1]);
        Put32(w, ((U32)t[2] << 16) | t[3]);
    }
    for (m = 0; m < g->numMorphs; m++) {
        const zMorph* mt = &g->morph[m];
        for (i = 0; i < 4; i++)
            PutF(w, mt->sphere[i]);
        Put32(w, 1);
        Put32(w, mt->normals ? 1 : 0);
        for (i = 0; i < (U32)n * 3; i++)
            PutF(w, mt->verts[i]);
        if (mt->normals) {
            for (i = 0; i < (U32)n * 3; i++)
                PutF(w, mt->normals[i]);
        }
    }
    End(w, st);

    ml = Begin(w, ID_MATLIST);
    st = Begin(w, ID_STRUCT);
    Put32(w, g->numMats);
    for (m = 0; m < g->numMats; m++)
        Put32(w, 0xFFFFFFFF);
    End(w, st);
    for (m = 0; m < g->numMats; m++)
        WriteMaterial(w, g, &g->mats[m]);
    End(w, ml);

    ext = Begin(w, ID_EXTENSION);
    if (g->meshes && g->meshesHaveIndices) {
        U32 total = 0, bm = Begin(w, ID_MESH);
        for (m = 0; m < g->numMeshes; m++)
            total += g->meshes[m].n;
        Put32(w, g->meshFlags & 1);
        Put32(w, g->numMeshes);
        Put32(w, total);
        for (m = 0; m < g->numMeshes; m++) {
            Put32(w, g->meshes[m].n);
            Put32(w, g->meshes[m].mat);
            for (j = 0; j < g->meshes[m].n; j++)
                Put32(w, g->meshes[m].idx[j]);
        }
        End(w, bm);
    }
    if (g->hasSkin) {
        U32 sk = Begin(w, ID_SKIN);
        U8 h[4] = { g->numBones, g->numUsed, g->maxWeights, 0 };
        PutBytes(w, h, 4);
        PutBytes(w, g->used, g->numUsed);
        PutBytes(w, g->skinIdx, n * 4);
        for (i = 0; i < (U32)n * 4; i++)
            PutF(w, g->skinW[i]);
        for (i = 0; i < (U32)g->numBones * 16; i++)
            PutF(w, g->inv[i]);
        Put32(w, 0); // no split data: bone limit, meshes, RLE size
        Put32(w, 0);
        Put32(w, 0);
        End(w, sk);
    }
    for (m = 0; m < g->numOther; m++)
        CopyRestamped(w, &g->other[m]);
    End(w, ext);
    End(w, at);
}

// ----------------------------------------------------------------------------
// The clump
// ----------------------------------------------------------------------------

// Whether the clump needs rewriting: chunks stamped with versions this RenderWare doesn't
// read
static S32 NeedsConversion(const U8* p, const U8* end, U32 current, S32 depth)
{
    zCk c;
    S32 need = 0;
    if (depth > 12)
        return 0;
    while (ReadCk(p, end, &c)) {
        if (c.version < ZRWCLUMP_OLDEST_READ || c.version > current)
            need = 1;
        switch (c.type) {
        case ID_CLUMP:
        case ID_FRAMELIST:
        case ID_GEOMETRYLIST:
        case ID_GEOMETRY:
        case ID_ATOMIC:
        case ID_EXTENSION:
        case ID_MATLIST:
        case ID_MATERIAL:
        case ID_TEXTURE:
        case ID_TEXTURENATIVE:
        case ID_TEXDICTIONARY:
            need |= NeedsConversion(c.data, c.end, current, depth + 1);
            break;
        }
        p = c.end;
    }
    return need;
}

S32 zRwClump_Convert(const void* data, U32 size, U32 libraryID, U8** out, U32* outSize, char* err, U32 errSize)
{
    const U8* base = (const U8*)data;
    zCk clump, st, fl, gl, c;
    zConv cv;
    zWr w;
    zGeo* geos = NULL;
    S32 numAtomics, numLights = 0, numCameras = 0, numGeos = 0, i, ok = 0;
    const U8* p;
    const U8* atomicsStart;

    *out = NULL;
    *outSize = 0;
    if (err && errSize)
        err[0] = 0;
    cv.err = err;
    cv.errSize = errSize;
    cv.version = ChunkVersion(libraryID);
    memset(&w, 0, sizeof(w));
    w.lib = libraryID;
    w.version = cv.version;

    if (!FindCk(base, base + size, ID_CLUMP, &clump))
        return ZRWCLUMP_UNCHANGED; // not a clump stream: whatever reads it decides
    if (!NeedsConversion(base, base + size, cv.version, 0))
        return ZRWCLUMP_UNCHANGED;

    if (!FindCk(clump.data, clump.end, ID_STRUCT, &st) || st.size < 4) {
        Fail(&cv, "bad clump");
        return ZRWCLUMP_FAILED;
    }
    numAtomics = (S32)LE32(st.data);
    if (st.size >= 12 && st.version > 0x33000) {
        numLights = (S32)LE32(st.data + 4);
        numCameras = (S32)LE32(st.data + 8);
    }
    if (!FindCk(st.end, clump.end, ID_FRAMELIST, &fl)) {
        Fail(&cv, "clump without frames");
        return ZRWCLUMP_FAILED;
    }
    p = fl.end;

    // geometries: in a list (3.4 on) or inside the atomics
    if (FindCk(p, clump.end, ID_GEOMETRYLIST, &gl) && ReadCk(p, clump.end, &c) && c.type == ID_GEOMETRYLIST) {
        zCk gst;
        if (!FindCk(gl.data, gl.end, ID_STRUCT, &gst) || gst.size < 4) {
            Fail(&cv, "bad geometry list");
            return ZRWCLUMP_FAILED;
        }
        numGeos = (S32)LE32(gst.data);
        if (numGeos < 0 || numGeos > 0x10000) {
            Fail(&cv, "bad geometry list");
            return ZRWCLUMP_FAILED;
        }
        geos = (zGeo*)Calloc((numGeos + 1) * sizeof(zGeo));
        if (!geos) {
            Fail(&cv, "out of memory");
            return ZRWCLUMP_FAILED;
        }
        p = gst.end;
        for (i = 0; i < numGeos; i++) {
            if (!FindCk(p, gl.end, ID_GEOMETRY, &c) || !ReadGeometry(&cv, &geos[i], &c))
                goto done;
            p = c.end;
        }
        atomicsStart = gl.end;
    } else {
        // geometry in each atomic: as many as atomics
        numGeos = numAtomics;
        geos = (zGeo*)Calloc((numGeos + 1) * sizeof(zGeo));
        if (!geos) {
            Fail(&cv, "out of memory");
            return ZRWCLUMP_FAILED;
        }
        atomicsStart = fl.end;
    }

    {
        U32 cl = Begin(&w, ID_CLUMP), sat, at;
        const U8* ap = atomicsStart;
        S32 a;

        sat = Begin(&w, ID_STRUCT);
        Put32(&w, numAtomics);
        Put32(&w, numLights);
        Put32(&w, numCameras);
        End(&w, sat);

        // frames: the same layout in every version
        at = Begin(&w, ID_FRAMELIST);
        CopyChildren(&w, fl.data, fl.end);
        End(&w, at);

        // the atomics' structs first, to read any geometries inside them
        {
            U32* frameOf = (U32*)Calloc((numAtomics + 1) * 4 * 3);
            U32* geoOf;
            U32* flagsOf;
            zCk* extOf = (zCk*)Calloc((numAtomics + 1) * sizeof(zCk));
            U8* skinMoved = (U8*)Calloc(numAtomics + 1);
            if (!frameOf || !extOf || !skinMoved) {
                zRwFree(frameOf);
                zRwFree(extOf);
                zRwFree(skinMoved);
                Fail(&cv, "out of memory");
                goto done;
            }
            geoOf = frameOf + numAtomics + 1;
            flagsOf = geoOf + numAtomics + 1;
            for (a = 0; a < numAtomics; a++) {
                zCk ac, ast, inner;
                if (!FindCk(ap, clump.end, ID_ATOMIC, &ac) || !FindCk(ac.data, ac.end, ID_STRUCT, &ast) || ast.size < 12) {
                    zRwFree(frameOf);
                    zRwFree(extOf);
                    zRwFree(skinMoved);
                    Fail(&cv, "bad atomic");
                    goto done;
                }
                frameOf[a] = LE32(ast.data);
                geoOf[a] = LE32(ast.data + 4);
                flagsOf[a] = LE32(ast.data + 8);
                inner.type = 0;
                if (FindCk(ast.end, ac.end, ID_GEOMETRY, &inner)) { // a geometry of its own
                    if (a >= numGeos || !ReadGeometry(&cv, &geos[a], &inner)) {
                        zRwFree(frameOf);
                        zRwFree(extOf);
                        zRwFree(skinMoved);
                        goto done;
                    }
                    geoOf[a] = a;
                }
                if (!FindCk(ast.end, ac.end, ID_EXTENSION, &extOf[a]))
                    extOf[a].type = 0;
                else if (geoOf[a] < (U32)numGeos) {
                    // an atomic's skin (the oldest layout): moved to its geometry
                    zCk sk;
                    if (FindCk(extOf[a].data, extOf[a].end, ID_SKIN, &sk)) {
                        if (ReadAtomicSkin(&cv, &geos[geoOf[a]], &sk))
                            skinMoved[a] = 1;
                        else if (cv.err && cv.err[0]) {
                            zRwFree(frameOf);
                            zRwFree(extOf);
                            zRwFree(skinMoved);
                            goto done;
                        }
                    }
                }
                ap = ac.end;
            }

            at = Begin(&w, ID_GEOMETRYLIST);
            sat = Begin(&w, ID_STRUCT);
            Put32(&w, numGeos);
            End(&w, sat);
            for (i = 0; i < numGeos; i++)
                WriteGeometry(&w, &geos[i]);
            End(&w, at);

            for (a = 0; a < numAtomics; a++) {
                U32 aat = Begin(&w, ID_ATOMIC);
                sat = Begin(&w, ID_STRUCT);
                Put32(&w, frameOf[a]);
                Put32(&w, geoOf[a]);
                Put32(&w, flagsOf[a]);
                Put32(&w, 0);
                End(&w, sat);
                if (extOf[a].type && skinMoved[a]) { // without the skin, now the geometry's
                    U32 e = Begin(&w, ID_EXTENSION);
                    const U8* q = extOf[a].data;
                    zCk ch;
                    while (ReadCk(q, extOf[a].end, &ch)) {
                        if (ch.type != ID_SKIN)
                            CopyRestamped(&w, &ch);
                        q = ch.end;
                    }
                    End(&w, e);
                } else if (extOf[a].type) {
                    CopyRestamped(&w, &extOf[a]);
                } else {
                    U32 e = Begin(&w, ID_EXTENSION);
                    End(&w, e);
                }
                End(&w, aat);
            }
            zRwFree(frameOf);
            zRwFree(extOf);
            zRwFree(skinMoved);
        }

        // lights, cameras and the clump's extension: what follows the atomics. Old streams can
        // end the clump without its extension (written after the clump instead): it's moved in,
        // or an empty one is written, as this RenderWare reads one there.
        {
            const U8* q = ap;
            zCk ch, after;
            S32 hasExt = 0;
            while (ReadCk(q, clump.end, &ch)) {
                if (ch.type == ID_EXTENSION)
                    hasExt = 1;
                CopyRestamped(&w, &ch);
                q = ch.end;
            }
            if (!hasExt) {
                if (ReadCk(clump.end, base + size, &after) && after.type == ID_EXTENSION) {
                    CopyRestamped(&w, &after);
                } else {
                    U32 e = Begin(&w, ID_EXTENSION);
                    End(&w, e);
                }
            }
        }
        End(&w, cl);
    }
    if (w.failed) {
        Fail(&cv, "out of memory");
        goto done;
    }
    *out = w.buf;
    *outSize = w.size;
    w.buf = NULL;
    ok = 1;

done:
    if (geos) {
        for (i = 0; i < numGeos; i++)
            FreeGeo(&geos[i]);
        zRwFree(geos);
    }
    zRwFree(w.buf);
    return ok ? ZRWCLUMP_CONVERTED : ZRWCLUMP_FAILED;
}

S32 zRwClump_NeedsConversion(const void* data, U32 size, U32 libraryID)
{
    return data && NeedsConversion((const U8*)data, (const U8*)data + size, ChunkVersion(libraryID), 0);
}

S32 zRwClump_Restamp(const void* data, U32 size, U32 libraryID, U8** out, U32* outSize)
{
    zWr w;
    memset(&w, 0, sizeof(w));
    w.lib = libraryID;
    w.version = ChunkVersion(libraryID);
    *out = NULL;
    *outSize = 0;
    CopyChildren(&w, (const U8*)data, (const U8*)data + size);
    if (w.failed || !w.size) {
        zRwFree(w.buf);
        return 0;
    }
    *out = w.buf;
    *outSize = w.size;
    return 1;
}
