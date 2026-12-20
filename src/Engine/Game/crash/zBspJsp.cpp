#include "xCommon.h"
#include "crash/zBspJsp.h"
#include "crash/zBspConvert.h"

#include "crash/zGoolLog.h"
#include "iAsync.h"
#include "xJSP.h"
#include "xstransvc.h"

#include <rwcore.h>
#include <rpworld.h>
#include <string.h>

#define ZBSP_MAX_WORLDS 64
#define COLL_MAGIC ((((RwUInt32)'C') << 0) | (((RwUInt32)'C') << 8) | (((RwUInt32)'O') << 16) | (((RwUInt32)'L') << 24))
#define HI_COLLTREE 0xBEEF01
#define HI_JSPINFO 0xBEEF02
#define TRI_SOLID 0x04
#define TRI_VISIBLE 0x08
#define TRI_CAMERA 0x40

// The JSPs made from BSPs, with the buffers their collision tree and node info live in
static xJSPHeader* sJsp[ZBSP_MAX_WORLDS];
static void* sBuffer[ZBSP_MAX_WORLDS];

// Returned for a BSP that couldn't be converted (no 'JSP' tag: the env leaves it out)
static xJSPHeader sNoJsp;

void* zBspAlloc(U32 size)
{
    return RWSRCGLOBAL(memoryFuncs).rwmalloc(size ? size : 1, 0);
}

void zBspFree(void* p)
{
    if (p)
        RWSRCGLOBAL(memoryFuncs).rwfree(p);
}

// The library ID RenderWare stamps on the chunks it writes, for this library's version
static U32 LibraryID()
{
    U32 v = rwLIBRARYCURRENTVERSION;
    return (((v - 0x30000) & 0x3FF00) << 14) | ((v & 0x3F) << 16) | 0xFFFF;
}

static void PutLE32(U8* p, U32 v)
{
    p[0] = (U8)v;
    p[1] = (U8)(v >> 8);
    p[2] = (U8)(v >> 16);
    p[3] = (U8)(v >> 24);
}

// A chunk header as xJSP_MultiStreamRead reads it (little-endian, like a stream)
static U8* PutMark(U8* p, U32 type, U32 length)
{
    PutLE32(p, type);
    PutLE32(p + 4, length);
    PutLE32(p + 8, LibraryID());
    return p + 12;
}

struct zAtomList
{
    RpAtomic** list;
    S32 count;
};

static RpAtomic* ListAtomicCB(RpAtomic* atomic, void* data)
{
    zAtomList* l = (zAtomList*)data;
    l->list[l->count++] = atomic;
    return atomic;
}

// Each geometry's position in the clump's atomic list (what JSP node indices count): found
// by matching the geometries, since the list's order isn't the stream's
static S32 MatchAtomics(RpClump* clump, const zBspConv* conv, S32* iterOf)
{
    zAtomList l;
    S32 g, k, ok = 1;
    U8* taken;

    l.list = (RpAtomic**)zBspAlloc(conv->numGeoms * sizeof(RpAtomic*));
    taken = (U8*)zBspAlloc(conv->numGeoms);
    if (!l.list || !taken) {
        zBspFree(l.list);
        zBspFree(taken);
        return 0;
    }
    l.count = 0;
    if (RpClumpGetNumAtomics(clump) != conv->numGeoms) {
        ok = 0;
    } else {
        RpClumpForAllAtomics(clump, ListAtomicCB, &l);
    }
    memset(taken, 0, conv->numGeoms);
    for (g = 0; ok && g < conv->numGeoms; g++) {
        const zBspGeom* geom = &conv->geoms[g];
        iterOf[g] = -1;
        for (k = 0; k < l.count; k++) {
            RpGeometry* rg = l.list[k]->geometry;
            const RwV3d* v;
            if (taken[k] || !rg || rg->numVertices != (S32)geom->numVerts || rg->numTriangles != (S32)geom->numTris)
                continue;
            v = rg->morphTarget[0].verts;
            if (v && v->x == geom->firstVert[0] && v->y == geom->firstVert[1] && v->z == geom->firstVert[2]) {
                iterOf[g] = k;
                taken[k] = 1;
                break;
            }
        }
        if (iterOf[g] < 0)
            ok = 0;
    }
    zBspFree(l.list);
    zBspFree(taken);
    return ok;
}

// The collision tree and node info chunks (as in a JSP asset), then an empty chunk header
// to end them
static void* BuildCollChunks(const zBspConv* conv, const S32* iterOf, U32* size)
{
    zBspCollTree tree;
    U32 collLen, infoLen, total;
    S32 g, i, n = conv->numGeoms;
    S32* triGeom;
    U8* buf;
    U8* p;
    U32* hdr;
    xClumpCollBSPBranchNode* br;
    xClumpCollBSPTriangle* tri;
    xJSPHeader* jh;
    xJSPNodeInfo* nodes;

    if (!zBspBuildCollTree(conv, &tree))
        return NULL;
    triGeom = (S32*)zBspAlloc(conv->numTris * sizeof(S32));
    if (!triGeom) {
        zBspCollTreeFree(&tree);
        return NULL;
    }
    for (g = 0; g < n; g++) {
        for (i = 0; i < (S32)conv->geoms[g].numTris; i++)
            triGeom[conv->geoms[g].triStart + i] = g;
    }

    collLen = 12 + tree.numBranches * sizeof(xClumpCollBSPBranchNode) + conv->numTris * sizeof(xClumpCollBSPTriangle);
    infoLen = sizeof(xJSPHeader) + n * sizeof(xJSPNodeInfo);
    total = 12 + collLen + 12 + infoLen + 12;
    buf = (U8*)zBspAlloc(total);
    if (!buf) {
        zBspFree(triGeom);
        zBspCollTreeFree(&tree);
        return NULL;
    }
    memset(buf, 0, total);

    p = PutMark(buf, HI_COLLTREE, collLen);
    hdr = (U32*)p;
    hdr[0] = COLL_MAGIC;
    hdr[1] = tree.numBranches;
    hdr[2] = conv->numTris;
    br = (xClumpCollBSPBranchNode*)(hdr + 3);
    for (i = 0; i < tree.numBranches; i++) {
        br[i].leftInfo = tree.branchInfo[i * 2];
        br[i].rightInfo = tree.branchInfo[i * 2 + 1];
        br[i].leftValue = tree.branchValue[i * 2];
        br[i].rightValue = tree.branchValue[i * 2 + 1];
    }
    tri = (xClumpCollBSPTriangle*)(br + tree.numBranches);
    for (i = 0; i < conv->numTris; i++) {
        S32 t = tree.triOrder[i];
        S32 tg = triGeom[t];
        S32 k = iterOf[tg];
        // the atomic's strip vectors are its mesh indices' vertices, 3 per triangle here;
        // xJSP numbers atomics from the end of the atomic list
        tri[i].v.i.atomIndex = (U16)(n - 1 - k);
        tri[i].v.i.meshVertIndex = (U16)((t - conv->geoms[tg].triStart) * 3);
        tri[i].flags = TRI_SOLID | TRI_VISIBLE | TRI_CAMERA | (tree.triMore[i] ? 0x1 : 0);
        tri[i].detailed_info_cache_index = 0;
        tri[i].matIndex = (U16)k; // the node, whose original material index replaces it
    }

    p = PutMark(p + collLen, HI_JSPINFO, infoLen);
    jh = (xJSPHeader*)p;
    jh->idtag[0] = 'J';
    jh->idtag[1] = 'S';
    jh->idtag[2] = 'P';
    jh->idtag[3] = 0;
    jh->version = 3;
    jh->jspNodeCount = n;
    nodes = (xJSPNodeInfo*)(jh + 1);
    for (g = 0; g < n; g++) {
        xJSPNodeInfo* node = &nodes[iterOf[g]];
        node->originalMatIndex = conv->geoms[g].matIndex;
        node->nodeFlags = 0;
        node->sortOrder = conv->geoms[g].sortOrder;
    }
    PutMark(p + infoLen, 0, 0); // ends the chunks (xJSP_MultiStreamRead looks past the last)

    zBspFree(triGeom);
    zBspCollTreeFree(&tree);
    *size = total;
    return buf;
}

static void* Fail(U32 aid, const char* why)
{
    zGoolLog("BSP 0x%08X (%s) isn't loaded as a JSP: %s", aid, xSTAssetName(aid), why);
    return &sNoJsp;
}

void* zBspJsp_Read(void*, U32 aid, void* indata, U32 insize, U32* outsize)
{
    zBspConv conv;
    char err[96];
    xJSPHeader* jsp = NULL;
    S32* iterOf;
    void* coll;
    U32 collSize = 0;
    S32 slot;

    *outsize = sizeof(xJSPHeader);
    for (slot = 0; slot < ZBSP_MAX_WORLDS && sJsp[slot]; slot++) {
    }
    if (slot == ZBSP_MAX_WORLDS)
        return Fail(aid, "too many BSPs loaded");
    if (!indata || !insize)
        return Fail(aid, "no data");
    if (!zBspConvert(indata, insize, LibraryID(), &conv, err, sizeof(err)))
        return Fail(aid, err);

    xJSP_MultiStreamRead(conv.clump, conv.clumpSize, &jsp, aid);
    zBspFree(conv.clump);
    conv.clump = NULL;
    if (!jsp || !jsp->clump) {
        if (jsp)
            RwFree(jsp);
        zBspConvertFree(&conv);
        return Fail(aid, "its clump didn't read");
    }

    iterOf = (S32*)zBspAlloc(conv.numGeoms * sizeof(S32));
    if (!iterOf || !MatchAtomics(jsp->clump, &conv, iterOf)) {
        zBspFree(iterOf);
        RpClumpDestroy(jsp->clump);
        RwFree(jsp);
        zBspConvertFree(&conv);
        return Fail(aid, "its clump didn't come out as written");
    }

    iAsyncLockRW();
    coll = BuildCollChunks(&conv, iterOf, &collSize);
    iAsyncUnlockRW();
    zBspFree(iterOf);
    zBspConvertFree(&conv);
    if (!coll) {
        RpClumpDestroy(jsp->clump);
        RwFree(jsp);
        return Fail(aid, "out of memory");
    }

    xJSP_MultiStreamRead(coll, collSize, &jsp, aid);
    sJsp[slot] = jsp;
    sBuffer[slot] = coll;
    zGoolLog("BSP 0x%08X (%s) loaded as a JSP: %d nodes", aid, xSTAssetName(aid), jsp->jspNodeCount);
    return jsp;
}

void zBspJsp_Unload(void* userdata, U32)
{
    S32 i;
    for (i = 0; i < ZBSP_MAX_WORLDS; i++) {
        if (sJsp[i] && sJsp[i] == userdata) {
            xJSP_Destroy(sJsp[i]);
            zBspFree(sBuffer[i]);
            sJsp[i] = NULL;
            sBuffer[i] = NULL;
            return;
        }
    }
}

xJSPHeader* zBspJsp_Get(void* assetData)
{
    xJSPHeader* jsp = (xJSPHeader*)assetData;
    if (!jsp || jsp == &sNoJsp)
        return NULL;
    return jsp;
}
