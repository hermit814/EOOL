#include "xCommon.h"
#include "crash/zCrashAssets.h"

#include "crash/cNS.h"
#include "crash/cPlatform.h"
#include "crash/cTypes.h"
#include "crash/zGoolLog.h"
#include "crash/zGoolRender.h"
#include "xstransvc.h"

const U32 gCrashAssetTags[ZCRASH_ASSET_TAG_COUNT] = {
    'CVTX', 'GOOL', 'IMAG', 'INST', 'IPAL', 'MDAT', 'MIDI',
    'PBAK', 'SLST', 'SVTX', 'TGEO', 'WGEO', 'ZDAT', 'TPAG',
};

// The entry type each tag holds
static const S32 sTagTypes[ZCRASH_ASSET_TAG_COUNT] = {
    eCrashEntry_CVTX, eCrashEntry_GOOL, eCrashEntry_IMAG, eCrashEntry_INST, eCrashEntry_IPAL, eCrashEntry_MDAT,
    eCrashEntry_MIDI, eCrashEntry_PBAK, eCrashEntry_SLST, eCrashEntry_SVTX, eCrashEntry_TGEO, eCrashEntry_WGEO,
    eCrashEntry_ZDAT, eCrashEntry_TPAG,
};

static const char* TagName(U32 tag, char* buf)
{
    buf[0] = (char)(tag >> 24);
    buf[1] = (char)(tag >> 16);
    buf[2] = (char)(tag >> 8);
    buf[3] = (char)tag;
    buf[4] = 0;
    return buf;
}

static S32 TagType(U32 tag)
{
    S32 i;
    for (i = 0; i < ZCRASH_ASSET_TAG_COUNT; i++) {
        if (gCrashAssetTags[i] == tag)
            return sTagTypes[i];
    }
    return eCrashEntry_None;
}

void* zCrashAsset_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize)
{
    PKRAssetTOCInfo info;
    char tag[8], name[16];
    eid_t eid = 0;
    U32 typetag = 0;
    S32 type, want = eCrashEntry_None;

    *outsize = insize;
    if (xSTGetAssetInfo(assetid, &info) && info.typeref) {
        typetag = info.typeref->typetag;
        want = TagType(typetag);
    }

    type = cNSResolveEntryData(indata, insize);
    if (CRASH_ISERRORCODE(type)) {
        zGoolLog("asset 0x%08X (%s, '%s', %u bytes) isn't a Crash entry or texture page; left out", assetid,
                 xSTAssetName(assetid), TagName(typetag, tag), insize);
        return indata;
    }
    cNSResolvedType(indata, &eid);
    if (want != eCrashEntry_None && type != want)
        zGoolLog("asset 0x%08X (%s) is tagged '%s' but holds a type %d entry (%s); used as what it holds", assetid,
                 xSTAssetName(assetid), TagName(typetag, tag), type, NSEIDToString(eid, name));
    return indata;
}

S32 zCrashAssets_LoadLevel()
{
    void** list;
    S32 total = 0, n = 0, t, i, res;
    S32 counts[ZCRASH_ASSET_TAG_COUNT];

    if (gCrashNS.inited && gCrashNS.from_assets)
        return gCrashNS.nsd ? (S32)gCrashNS.nsd->page_table_size : 0;

    for (t = 0; t < ZCRASH_ASSET_TAG_COUNT; t++) {
        counts[t] = xSTAssetCountByType(gCrashAssetTags[t]);
        total += counts[t];
    }
    list = (void**)cPlatformAlloc((total ? total : 1) * sizeof(void*), 4);
    if (!list) {
        zGoolLog("out of memory listing %d Crash assets", total);
        return 0;
    }
    for (t = 0; t < ZCRASH_ASSET_TAG_COUNT; t++) {
        for (i = 0; i < counts[t]; i++) {
            U32 size = 0;
            void* data = xSTFindAssetByType(gCrashAssetTags[t], i, &size);
            if (data && !CRASH_ISERRORCODE(cNSResolvedType(data, NULL)))
                list[n++] = data;
        }
    }

    res = cNSInitFromEntries(list, n);
    cPlatformFree(list);
    if (CRASH_ISERRORCODE(res)) {
        zGoolLog("couldn't make the Crash level from %d assets (error %d)", n, res);
        gGoolStatus.levelResult = res;
        return 0;
    }
    gGoolStatus.levelResult = 1;
    gGoolStatus.pageCount = (S32)gCrashNS.nsd->page_table_size;
    zGoolLog("Crash level from assets: %d entries (GOOL %d, ZDAT %d, WGEO %d, TPAG %d, SVTX %d, TGEO %d)",
             (S32)gCrashNS.nsd->page_table_size, counts[1], counts[12], counts[11], counts[13], counts[9], counts[10]);
    if (n < total)
        zGoolLog("%d Crash assets weren't entries and were left out", total - n);
    zGoolRender_PrepareTextures(); // none made while playing
    return (S32)gCrashNS.nsd->page_table_size;
}

cEntry* zCrashAssets_Entry(U32 assetID, S32 type)
{
    void* data;
    S32 have;

    if (!assetID)
        return NULL;
    data = xSTFindAsset(assetID, NULL);
    if (!data)
        return NULL;
    have = cNSResolvedType(data, NULL);
    if (CRASH_ISERRORCODE(have) || have == eCrashEntry_TPAG)
        return NULL;
    if (type >= 0 && have != type)
        return NULL;
    return (cEntry*)data;
}
