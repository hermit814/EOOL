#include "xCommon.h"
#include "crash/zRwTex.h"
#include "crash/zRwTexNative.h"
#include "crash/zBspConvert.h"
#include "crash/zImageTex.h"

#include "crash/zGoolLog.h"
#include "iAsync.h"
#include "xString.h"
#include "xstransvc.h"

#include <rwcore.h>
#include <string.h>

#define RWID_STRUCT 0x01
#define RWID_EXTENSION 0x03
#define RWID_TEXTURENATIVE 0x15
#define RWID_TEXDICTIONARY 0x16

// A 'TXD ' asset's textures (allocated with room for all of them)
struct zRwTxd
{
    zRwTxd* next;
    U32 aid;
    S32 count;
    RwTexture* tex[1];
};

static zRwTxd* sTxds;

static U32 LE32(const U8* p)
{
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((U32)p[3] << 24);
}

static U32 ChunkVersion(U32 libraryID)
{
    if (!(libraryID & 0xFFFF0000))
        return libraryID << 8;
    return (((libraryID >> 14) & 0x3FF00) + 0x30000) | ((libraryID >> 16) & 0x3F);
}

struct zXChunk
{
    U32 type;
    U32 size;
    U32 version;
    const U8* head;
    const U8* data;
    const U8* end;
};

static S32 ReadChunk(const U8* p, const U8* end, zXChunk* c)
{
    if (p + 12 > end)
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

static S32 FindChunk(const U8* p, const U8* end, U32 type, zXChunk* c)
{
    while (ReadChunk(p, end, c)) {
        if (c->type == type)
            return 1;
        p = c->end;
    }
    return 0;
}

static RwTexture* TexCB(RwTexture* texture, void* data)
{
    RwTexture** found = (RwTexture**)data;
    if (!*found)
        *found = texture;
    return texture;
}

// A GameCube texture native, read by RenderWare through a one-texture dictionary
static RwTexture* ReadGameCube(const zXChunk* txdStruct, const zXChunk* native)
{
    U32 structLen = txdStruct->size, total = 12 + 12 + structLen + 12 + native->size + 12;
    U8* buf = (U8*)zBspAlloc(total);
    U8* p;
    RwMemory mem;
    RwStream* stream;
    RwTexDictionary* txd;
    RwTexture* tex = NULL;

    if (!buf)
        return NULL;
    p = buf;
    // the dictionary's header, its struct (with a count of 1), the texture, an extension
    {
        U32 lib = LE32(native->head + 8);
        U32 v[3] = { RWID_TEXDICTIONARY, total - 12, lib };
        S32 i;
        for (i = 0; i < 3; i++) {
            p[i * 4 + 0] = (U8)v[i];
            p[i * 4 + 1] = (U8)(v[i] >> 8);
            p[i * 4 + 2] = (U8)(v[i] >> 16);
            p[i * 4 + 3] = (U8)(v[i] >> 24);
        }
    }
    p += 12;
    memcpy(p, txdStruct->head, 12 + structLen);
    if (structLen >= 2) { // the count: 32 bits, or 16 then the device ID (kept)
        p[12] = 1;
        p[13] = 0;
    }
    p += 12 + structLen;
    memcpy(p, native->head, 12 + native->size);
    p += 12 + native->size;
    {
        U32 lib = LE32(native->head + 8);
        U32 v[3] = { RWID_EXTENSION, 0, lib };
        S32 i;
        for (i = 0; i < 3; i++) {
            p[i * 4 + 0] = (U8)v[i];
            p[i * 4 + 1] = (U8)(v[i] >> 8);
            p[i * 4 + 2] = (U8)(v[i] >> 16);
            p[i * 4 + 3] = (U8)(v[i] >> 24);
        }
    }

    iAsyncLockRW();
    mem.start = buf;
    mem.length = total;
    stream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &mem);
    if (stream) {
        if (RwStreamFindChunk(stream, rwID_TEXDICTIONARY, NULL, NULL)) {
            txd = RwTexDictionaryStreamRead(stream);
            if (txd) {
                RwTexDictionaryForAllTextures(txd, TexCB, &tex);
                if (tex) {
                    RwTexDictionaryRemoveTexture(tex);
                    RwTextureAddRef(tex);
                }
                RwTexDictionaryDestroy(txd);
            }
        }
        RwStreamClose(stream, NULL);
    }
    iAsyncUnlockRW();
    zBspFree(buf);
    return tex;
}

// One texture native: decoded, or for the GameCube read by RenderWare
static RwTexture* ReadNative(const zXChunk* txdStruct, const zXChunk* native, U32 aid)
{
    zRwImage img;
    char err[96];
    RwTexture* tex;
    S32 rc = zRwTexNative_Decode(native->data, native->size, native->version, &img, err, sizeof(err));

    if (rc == ZRWTEX_GAMECUBE)
        return ReadGameCube(txdStruct, native);
    if (rc != ZRWTEX_DECODED) {
        zGoolLog("texture dictionary 0x%08X: a texture couldn't be read: %s", aid, err);
        return NULL;
    }
    tex = zImageTex_Create(img.rgba, img.width, img.height, img.name, aid);
    zRwImage_Free(&img);
    if (tex) {
        // filtering and addressing as the texture had them
        tex->filterAddressing = img.filterAddressing ? img.filterAddressing : tex->filterAddressing;
    } else {
        zGoolLog("texture dictionary 0x%08X: texture '%s' couldn't be made", aid, img.name);
    }
    return tex;
}

static S32 OpenDictionary(const U8* data, U32 size, zXChunk* txd, zXChunk* st)
{
    if (!data || !FindChunk(data, data + size, RWID_TEXDICTIONARY, txd))
        return 0;
    return FindChunk(txd->data, txd->end, RWID_STRUCT, st);
}

void* zRwTex_TXD_Read(void*, U32 aid, void* indata, U32 insize, U32* outsize)
{
    zXChunk txd, st, c;
    const U8* p;
    S32 count = 0;
    zRwTxd* set;

    *outsize = 0;
    if (!OpenDictionary((const U8*)indata, insize, &txd, &st)) {
        zGoolLog("TXD 0x%08X (%s) isn't a texture dictionary", aid, xSTAssetName(aid));
        return NULL;
    }
    for (p = st.end; FindChunk(p, txd.end, RWID_TEXTURENATIVE, &c); p = c.end)
        count++;
    set = (zRwTxd*)zBspAlloc(sizeof(zRwTxd) + (count > 0 ? count - 1 : 0) * sizeof(RwTexture*));
    if (!set)
        return NULL;
    set->aid = aid;
    set->count = 0;
    for (p = st.end; FindChunk(p, txd.end, RWID_TEXTURENATIVE, &c); p = c.end) {
        RwTexture* tex = ReadNative(&st, &c, aid);
        if (tex)
            set->tex[set->count++] = tex;
    }
    set->next = sTxds;
    sTxds = set;
    zGoolLog("TXD 0x%08X (%s): %d of %d textures loaded", aid, xSTAssetName(aid), set->count, count);
    *outsize = sizeof(zRwTxd);
    return set;
}

void zRwTex_TXD_Unload(void* userdata, U32)
{
    zRwTxd* set = (zRwTxd*)userdata;
    zRwTxd** link;
    S32 i;

    if (!set)
        return;
    for (link = &sTxds; *link; link = &(*link)->next) {
        if (*link == set) {
            *link = set->next;
            break;
        }
    }
    for (i = 0; i < set->count; i++) {
        set->tex[i]->refCount = 1;
        RwTextureDestroy(set->tex[i]);
    }
    zBspFree(set);
}

S32 zRwTex_ReadForeignRWTX(void* indata, U32 insize, U32 aid, RwTexture** tex)
{
    zXChunk txd, st, c;
    U32 platform;

    *tex = NULL;
    if (!OpenDictionary((const U8*)indata, insize, &txd, &st) || !FindChunk(st.end, txd.end, RWID_TEXTURENATIVE, &c))
        return 0;
    platform = zRwTexNative_Platform(c.data, c.size);
    if (platform == ZRW_PLATFORM_GAMECUBE || platform == 0)
        return 0; // RenderWare's
    *tex = ReadNative(&st, &c, aid);
    if (*tex)
        RwTextureSetFilterMode(*tex, rwFILTERLINEARMIPLINEAR);
    return 1;
}

RwTexture* zRwTex_FindByName(const char* name)
{
    zRwTxd* set;
    S32 i;
    for (set = sTxds; set; set = set->next) {
        for (i = 0; i < set->count; i++) {
            if (!xStricmp(set->tex[i]->name, name))
                return set->tex[i];
        }
    }
    return NULL;
}
