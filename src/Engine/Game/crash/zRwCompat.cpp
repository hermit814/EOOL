#include "xCommon.h"
#include "crash/zRwCompat.h"
#include "crash/zRwClump.h"

#include "crash/zGoolLog.h"
#include "xstransvc.h"

#include <rwcore.h>
#include <stdio.h>
#include <string.h>

#define RWID_CLUMP 0x10
#define KEPT_MAX 64

void* zRwAlloc(U32 size)
{
    return RWSRCGLOBAL(memoryFuncs).rwmalloc(size ? size : 1, 0);
}

void zRwFree(void* p)
{
    if (p)
        RWSRCGLOBAL(memoryFuncs).rwfree(p);
}

void zRwCompat_Free(void* p)
{
    zRwFree(p);
}

U32 zRwCompat_LibraryID()
{
    U32 v = rwLIBRARYCURRENTVERSION;
    return (((v - 0x30000) & 0x3FF00) << 14) | ((v & 0x3F) << 16) | 0xFFFF;
}

static const char* Name(U32 aid)
{
    const char* n = xSTAssetName(aid);
    return n ? n : "";
}

static U32 LE32(const U8* p)
{
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((U32)p[3] << 24);
}

void* zRwCompat_ConvertClump(void* indata, U32 insize, U32 aid, U32* outsize)
{
    U8* out = NULL;
    U32 size = 0;
    char err[96];
    S32 rc;

    *outsize = 0;
    if (!indata || !insize)
        return NULL;
    rc = zRwClump_Convert(indata, insize, zRwCompat_LibraryID(), &out, &size, err, sizeof(err));
    if (rc == ZRWCLUMP_CONVERTED) {
        zGoolLog("MODL 0x%08X (%s): converted from an older RenderWare version", aid, Name(aid));
        *outsize = size;
        return out;
    }
    if (rc == ZRWCLUMP_FAILED)
        zGoolLog("MODL 0x%08X (%s) couldn't be converted: %s", aid, Name(aid), err);
    return NULL;
}

void* zRwCompat_ConvertJSP(void* indata, U32 insize, U32 aid, U32* outsize, S32* keep)
{
    const U8* p = (const U8*)indata;
    const U8* end = p + insize;
    const U8* clump = NULL;
    U32 clumpSize = 0;
    U8* conv = NULL;
    U8* out;
    U32 convSize = 0, before, after;
    char err[96];
    S32 rc;

    *outsize = 0;
    *keep = 0;
    if (!indata || !insize)
        return NULL;
    // the clump chunk, among the asset's chunks
    while (p + 12 <= end) {
        U32 type = LE32(p), len = LE32(p + 4);
        if (len > (U32)(end - p - 12))
            break;
        if (type == RWID_CLUMP) {
            clump = p;
            clumpSize = 12 + len;
            break;
        }
        p += 12 + len;
    }
    if (!clump)
        return NULL; // the collision tree and node info: nothing RenderWare reads by version
    rc = zRwClump_Convert(clump, clumpSize, zRwCompat_LibraryID(), &conv, &convSize, err, sizeof(err));
    if (rc == ZRWCLUMP_FAILED)
        zGoolLog("JSP 0x%08X (%s) couldn't be converted: %s", aid, Name(aid), err);
    if (rc != ZRWCLUMP_CONVERTED)
        return NULL;

    // the chunks before and after the clump, as they were
    before = (U32)(clump - (const U8*)indata);
    after = insize - before - clumpSize;
    out = (U8*)zRwAlloc(before + convSize + after);
    if (!out) {
        zRwFree(conv);
        return NULL;
    }
    memcpy(out, indata, before);
    memcpy(out + before, conv, convSize);
    memcpy(out + before + convSize, clump + clumpSize, after);
    zRwFree(conv);
    *outsize = before + convSize + after;
    *keep = before + after > 0;
    zGoolLog("JSP 0x%08X (%s): clump converted from an older RenderWare version", aid, Name(aid));
    return out;
}

static void* sKeptJSP[KEPT_MAX];
static void* sKeptBuf[KEPT_MAX];

void zRwCompat_KeepForJSP(void* jsp, void* buffer)
{
    S32 i;
    for (i = 0; i < KEPT_MAX; i++) {
        if (!sKeptBuf[i]) {
            sKeptJSP[i] = jsp;
            sKeptBuf[i] = buffer;
            return;
        }
    }
    zGoolLog("JSP: too many converted assets kept; one stays allocated");
}

void zRwCompat_FreeForJSP(void* jsp)
{
    S32 i;
    for (i = 0; i < KEPT_MAX; i++) {
        if (sKeptBuf[i] && sKeptJSP[i] == jsp) {
            zRwFree(sKeptBuf[i]);
            sKeptBuf[i] = NULL;
            sKeptJSP[i] = NULL;
        }
    }
}

void* zRwCompat_ConvertTXD(void* indata, U32 insize, U32 aid, U32* outsize)
{
    U8* out = NULL;
    U32 size = 0;

    *outsize = 0;
    if (!indata || !insize || !zRwClump_NeedsConversion(indata, insize, zRwCompat_LibraryID()))
        return NULL;
    if (!zRwClump_Restamp(indata, insize, zRwCompat_LibraryID(), &out, &size)) {
        zGoolLog("RWTX 0x%08X (%s) couldn't be converted", aid, Name(aid));
        return NULL;
    }
    zGoolLog("RWTX 0x%08X (%s): converted from an older RenderWare version", aid, Name(aid));
    *outsize = size;
    return out;
}

void zRwCompat_ReportTXD(void* indata, U32 insize, U32 aid)
{
    // the first texture native's struct: its platform, version and first words, to tell what
    // layout it's in
    const U8* p = (const U8*)indata;
    const U8* end = p + insize;
    S32 depth = 0;
    while (p + 12 <= end && depth < 4) {
        U32 type = LE32(p), len = LE32(p + 4), lib = LE32(p + 8);
        U32 ver = (lib & 0xFFFF0000) ? ((((lib >> 14) & 0x3FF00) + 0x30000) | ((lib >> 16) & 0x3F)) : lib << 8;
        if (type == 0x16 || type == 0x15) { // a dictionary or a texture native: into it
            p += 12;
            depth++;
            continue;
        }
        if (type == 0x01 && depth == 2) {
            const U8* d = p + 12;
            U32 n = len >= 32 ? 8 : len / 4, i;
            char words[8 * 9 + 1];
            words[0] = 0;
            for (i = 0; i < n; i++)
                sprintf(words + i * 9, "%08X ", (d[i * 4] << 24) | (d[i * 4 + 1] << 16) | (d[i * 4 + 2] << 8) | d[i * 4 + 3]);
            zGoolLog("RWTX 0x%08X (%s) didn't load: texture native version 0x%X, struct %d bytes: %s", aid, Name(aid),
                     ver, len, words);
            return;
        }
        p += 12 + len;
    }
    zGoolLog("RWTX 0x%08X (%s) didn't load", aid, Name(aid));
}
