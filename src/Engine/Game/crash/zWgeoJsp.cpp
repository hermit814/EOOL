#include "xCommon.h"
#include "crash/zWgeoJsp.h"

#include "crash/cGfx.h"
#include "crash/cNS.h"
#include "crash/zCrashAssets.h"
#include "crash/zGoolEventBridge.h"
#include "crash/zGoolLog.h"
#include "crash/zGoolRender.h"
#include "crash/zJspBuild.h"
#include "iAsync.h"
#include "xJSP.h"
#include "xstransvc.h"

#include <rwcore.h>
#include <rpworld.h>
#include <string.h>

#define WGEO_MAX 64
#define WGEO_MAT_MAX 1024
#define COLL_MAGIC ((((RwUInt32)'C') << 0) | (((RwUInt32)'C') << 8) | (((RwUInt32)'O') << 16) | (((RwUInt32)'L') << 24))
#define HI_COLLTREE 0xBEEF01
#define HI_JSPINFO 0xBEEF02
#define TRI_SOLID 0x04
#define TRI_VISIBLE 0x08
#define TRI_CAMERA 0x40
#define NODE_BOTH_SIDES 0x4

struct zWgeoJsp
{
    U32 aid;
    cEntry* wgeo;
    xJSPHeader* jsp;
    void* buffer; // its collision tree and node info
};

static zWgeoJsp sWgeo[WGEO_MAX];
static S32 sWgeoCount;
static S32 sPrepared;

void* zJspAlloc(U32 size)
{
    return RWSRCGLOBAL(memoryFuncs).rwmalloc(size ? size : 1, 0);
}

void zJspFree(void* p)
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

// ----------------------------------------------------------------------------
// Triangles, by material
// ----------------------------------------------------------------------------

// A material: one texture (a region of a page, with a palette and opacity) and blending
struct zWgeoMat
{
    const U8* page; // NULL: untextured
    U32 colinfo;
    U32 rgninfo;
    U32 extra; // clut x, opaque (what zGoolRender keys textures by)
    S32 blend;
    U32 count;
    U32 start;
    U32 fill;
};

struct zWgeoCollect
{
    S32 pass; // 0 counts, 1 fills
    zWgeoMat* mats;
    S32 numMats;
    S32 last;
    U32 numTris;
    U32 skipped; // backdrop
    zJspTri* tris;
};

static inline U8 Double(U8 c)
{
    return c >= 128 ? 255 : (U8)(c * 2);
}

static S32 FindMat(zWgeoCollect* c, const cGfxTri* tri)
{
    const U8* page = tri->page;
    U32 rgn = page ? tri->rgninfo : 0;
    U32 extra = page ? (CRASH_COLINFO_CLUT_X(tri->colinfo) | ((CRASH_COLINFO_SEMI_TRANS(tri->colinfo) == CRASH_BLEND_OPAQUE) << 4)) : 0;
    S32 i;

    if (c->last >= 0) {
        zWgeoMat* m = &c->mats[c->last];
        if (m->page == page && m->rgninfo == rgn && m->extra == extra && m->blend == tri->blend)
            return c->last;
    }
    for (i = 0; i < c->numMats; i++) {
        zWgeoMat* m = &c->mats[i];
        if (m->page == page && m->rgninfo == rgn && m->extra == extra && m->blend == tri->blend)
            return c->last = i;
    }
    if (c->numMats >= WGEO_MAT_MAX)
        return 0; // out of materials: share the first
    c->mats[c->numMats].page = page;
    c->mats[c->numMats].colinfo = tri->colinfo;
    c->mats[c->numMats].rgninfo = rgn;
    c->mats[c->numMats].extra = extra;
    c->mats[c->numMats].blend = tri->blend;
    c->mats[c->numMats].count = 0;
    return c->last = c->numMats++;
}

static void CollectTri(const cGfxTri* tri, void* context)
{
    zWgeoCollect* c = (zWgeoCollect*)context;
    zWgeoMat* m;
    zJspTri* o;
    S32 k, mi;

    if (tri->backdrop) { // a sky around the camera: no place in the level
        if (!c->pass)
            c->skipped++;
        return;
    }
    if (c->pass == 0) {
        mi = FindMat(c, tri);
        c->mats[mi].count++;
        c->numTris++;
        return;
    }
    mi = FindMat(c, tri);
    m = &c->mats[mi];
    if (m->fill >= m->count)
        return;
    o = &c->tris[m->start + m->fill++];
    for (k = 0; k < 3; k++) {
        const cGfxVertex* v = &tri->v[k];
        S32 units[3];
        units[0] = (S32)(v->x * 256.0f);
        units[1] = (S32)(v->y * 256.0f);
        units[2] = (S32)(v->z * 256.0f);
        zGoolUnitsToMeters(units, o->pos[k]);
        o->uv[k][0] = v->u;
        o->uv[k][1] = v->v;
        if (tri->page) { // the PS1 shows texel * color / 128
            o->rgba[k][0] = Double(v->r);
            o->rgba[k][1] = Double(v->g);
            o->rgba[k][2] = Double(v->b);
            o->rgba[k][3] = v->a;
        } else { // untextured blended polygons are half transparent
            o->rgba[k][0] = v->r;
            o->rgba[k][1] = v->g;
            o->rgba[k][2] = v->b;
            o->rgba[k][3] = tri->blend == CRASH_BLEND_AVERAGE ? 0x80 : v->a;
        }
    }
}

// ----------------------------------------------------------------------------
// The JSP
// ----------------------------------------------------------------------------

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
// by matching the geometries, since the list's order isn't the stream's. Also gives back the
// list.
static S32 MatchAtomics(RpClump* clump, const zJspMesh* mesh, S32* iterOf, RpAtomic** atoms)
{
    zAtomList l;
    S32 g, k, ok = 1;
    U8* taken;

    l.list = atoms;
    l.count = 0;
    if (RpClumpGetNumAtomics(clump) != mesh->numGeoms)
        return 0;
    taken = (U8*)zJspAlloc(mesh->numGeoms);
    if (!taken)
        return 0;
    RpClumpForAllAtomics(clump, ListAtomicCB, &l);
    memset(taken, 0, mesh->numGeoms);
    for (g = 0; ok && g < mesh->numGeoms; g++) {
        const zJspGeom* geom = &mesh->geoms[g];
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
    zJspFree(taken);
    return ok;
}

// The collision tree and node info chunks (as in a JSP asset), then an empty chunk header
// to end them
static void* BuildCollChunks(const zJspMesh* mesh, const S32* iterOf, U32* size)
{
    zJspCollTree tree;
    U32 collLen, infoLen, total;
    S32 g, i, n = mesh->numGeoms;
    S32* triGeom;
    U8* buf;
    U8* p;
    U32* hdr;
    xClumpCollBSPBranchNode* br;
    xClumpCollBSPTriangle* tri;
    xJSPHeader* jh;
    xJSPNodeInfo* nodes;

    if (!zJspBuildCollTree(mesh, &tree))
        return NULL;
    triGeom = (S32*)zJspAlloc(mesh->numTris * sizeof(S32));
    if (!triGeom) {
        zJspCollTreeFree(&tree);
        return NULL;
    }
    for (g = 0; g < n; g++) {
        for (i = 0; i < (S32)mesh->geoms[g].numTris; i++)
            triGeom[mesh->geoms[g].triStart + i] = g;
    }

    collLen = 12 + tree.numBranches * sizeof(xClumpCollBSPBranchNode) + mesh->numTris * sizeof(xClumpCollBSPTriangle);
    infoLen = sizeof(xJSPHeader) + n * sizeof(xJSPNodeInfo);
    total = 12 + collLen + 12 + infoLen + 12;
    buf = (U8*)zJspAlloc(total);
    if (!buf) {
        zJspFree(triGeom);
        zJspCollTreeFree(&tree);
        return NULL;
    }
    memset(buf, 0, total);

    p = PutMark(buf, HI_COLLTREE, collLen);
    hdr = (U32*)p;
    hdr[0] = COLL_MAGIC;
    hdr[1] = tree.numBranches;
    hdr[2] = mesh->numTris;
    br = (xClumpCollBSPBranchNode*)(hdr + 3);
    for (i = 0; i < tree.numBranches; i++) {
        br[i].leftInfo = tree.branchInfo[i * 2];
        br[i].rightInfo = tree.branchInfo[i * 2 + 1];
        br[i].leftValue = tree.branchValue[i * 2];
        br[i].rightValue = tree.branchValue[i * 2 + 1];
    }
    tri = (xClumpCollBSPTriangle*)(br + tree.numBranches);
    for (i = 0; i < mesh->numTris; i++) {
        S32 t = tree.triOrder[i];
        S32 tg = triGeom[t];
        S32 k = iterOf[tg];
        // the atomic's strip vectors are its mesh indices' vertices, 3 per triangle here;
        // xJSP numbers atomics from the end of the atomic list
        tri[i].v.i.atomIndex = (U16)(n - 1 - k);
        tri[i].v.i.meshVertIndex = (U16)((t - mesh->geoms[tg].triStart) * 3);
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
        node->originalMatIndex = mesh->geoms[g].matIndex;
        node->nodeFlags = mesh->geoms[g].nodeFlags;
        node->sortOrder = mesh->geoms[g].sortOrder;
    }
    PutMark(p + infoLen, 0, 0); // ends the chunks (xJSP_MultiStreamRead looks past the last)

    zJspFree(triGeom);
    zJspCollTreeFree(&tree);
    *size = total;
    return buf;
}

static void Fail(U32 aid, const char* why)
{
    zGoolLog("WGEO 0x%08X (%s) isn't loaded as a JSP: %s", aid, xSTAssetNameOrID(aid), why);
}

static S32 MakeJsp(zWgeoJsp* out, cEntry* wgeo, U32 aid)
{
    zWgeoCollect c;
    zJspMat* jmats = NULL;
    zJspMesh mesh;
    xJSPHeader* jsp = NULL;
    S32* iterOf = NULL;
    RpAtomic** atoms = NULL;
    void* coll;
    U32 collSize = 0, at = 0;
    S32 i, g, untextured = 0;

    memset(&c, 0, sizeof(c));
    memset(&mesh, 0, sizeof(mesh));
    c.last = -1;
    c.mats = (zWgeoMat*)zJspAlloc(WGEO_MAT_MAX * sizeof(zWgeoMat));
    if (!c.mats) {
        Fail(aid, "out of memory");
        return 0;
    }

    // the world's triangles (first frame of animated textures), counted by material, then
    // laid out material after material
    cGfxEmitWorld(wgeo, 0, CollectTri, &c);
    if (!c.numTris) {
        zJspFree(c.mats);
        Fail(aid, c.skipped ? "it's all backdrop (sky)" : "it has no polygons");
        return 0;
    }
    c.tris = (zJspTri*)zJspAlloc(c.numTris * sizeof(zJspTri));
    jmats = (zJspMat*)zJspAlloc(c.numMats * sizeof(zJspMat));
    if (!c.tris || !jmats) {
        zJspFree(c.tris);
        zJspFree(jmats);
        zJspFree(c.mats);
        Fail(aid, "out of memory");
        return 0;
    }
    for (i = 0; i < c.numMats; i++) {
        c.mats[i].start = at;
        c.mats[i].fill = 0;
        at += c.mats[i].count;
    }
    c.pass = 1;
    c.last = -1;
    cGfxEmitWorld(wgeo, 0, CollectTri, &c);
    for (i = 0; i < c.numMats; i++) {
        jmats[i].tris = c.tris + c.mats[i].start;
        jmats[i].numTris = c.mats[i].fill;
        jmats[i].sortOrder = c.mats[i].blend != CRASH_BLEND_OPAQUE ? 2 : 0;
        jmats[i].nodeFlags = NODE_BOTH_SIDES;
    }

    // the clump, read as a JSP's is
    i = zJspBuildMesh(jmats, c.numMats, LibraryID(), &mesh);
    zJspFree(c.tris);
    zJspFree(jmats);
    if (!i) {
        zJspFree(c.mats);
        Fail(aid, "out of memory");
        return 0;
    }
    xJSP_MultiStreamRead(mesh.clump, mesh.clumpSize, &jsp, aid);
    zJspFree(mesh.clump);
    mesh.clump = NULL;
    if (!jsp || !jsp->clump) {
        if (jsp)
            RwFree(jsp);
        zJspMeshFree(&mesh);
        zJspFree(c.mats);
        Fail(aid, "its clump didn't read");
        return 0;
    }
    iterOf = (S32*)zJspAlloc(mesh.numGeoms * sizeof(S32));
    atoms = (RpAtomic**)zJspAlloc(mesh.numGeoms * sizeof(RpAtomic*));
    if (!iterOf || !atoms || !MatchAtomics(jsp->clump, &mesh, iterOf, atoms)) {
        zJspFree(iterOf);
        zJspFree(atoms);
        RpClumpDestroy(jsp->clump);
        RwFree(jsp);
        zJspMeshFree(&mesh);
        zJspFree(c.mats);
        Fail(aid, "its clump didn't come out as written");
        return 0;
    }

    // textures from the scene's texture pages (zGoolRender's cache)
    for (g = 0; g < mesh.numGeoms; g++) {
        const zWgeoMat* m = &c.mats[mesh.geoms[g].matIndex];
        RpGeometry* geo = RpAtomicGetGeometry(atoms[iterOf[g]]);
        RwTexture* tex;
        if (!m->page || !geo || RpGeometryGetNumMaterials(geo) < 1)
            continue;
        tex = zGoolRender_Texture(m->page, m->colinfo, m->rgninfo);
        if (tex)
            RpMaterialSetTexture(RpGeometryGetMaterial(geo, 0), tex);
        else
            untextured++;
    }

    iAsyncLockRW();
    coll = BuildCollChunks(&mesh, iterOf, &collSize);
    iAsyncUnlockRW();
    zJspFree(iterOf);
    zJspFree(atoms);
    if (!coll) {
        RpClumpDestroy(jsp->clump);
        RwFree(jsp);
        zJspMeshFree(&mesh);
        zJspFree(c.mats);
        Fail(aid, "out of memory");
        return 0;
    }
    xJSP_MultiStreamRead(coll, collSize, &jsp, aid);

    out->aid = aid;
    out->wgeo = wgeo;
    out->jsp = jsp;
    out->buffer = coll;
    zGoolLog("WGEO 0x%08X (%s) loaded as a JSP: %d triangles, %d materials%s", aid, xSTAssetNameOrID(aid),
             mesh.numTris, c.numMats, c.numMats >= WGEO_MAT_MAX ? " (too many: some share)" : "");
    if (untextured)
        zGoolLog("WGEO 0x%08X: %d of its textures couldn't be made", aid, untextured);
    zJspMeshFree(&mesh);
    zJspFree(c.mats);
    return 1;
}

// ----------------------------------------------------------------------------
// The scene
// ----------------------------------------------------------------------------

S32 zWgeoJsp_Prepare()
{
    S32 count, i;

    if (sPrepared)
        return sWgeoCount;
    sPrepared = 1;
    sWgeoCount = 0;
    count = xSTAssetCountByType('WGEO');
    if (!count)
        return 0;
    zCrashAssets_LoadLevel(); // texture pages are found by EID, in the scene's Crash level
    for (i = 0; i < count; i++) {
        PKRAssetTOCInfo info;
        U32 size = 0;
        void* data = xSTFindAssetByType('WGEO', i, &size);
        U32 aid = xSTGetAssetInfoByType('WGEO', i, &info) ? info.aid : 0;
        if (!data || cNSResolvedType(data, NULL) != eCrashEntry_WGEO) {
            Fail(aid, "it isn't world geometry (see the asset's message above)");
            continue;
        }
        if (sWgeoCount >= WGEO_MAX) {
            Fail(aid, "too many WGEO assets in the scene");
            break;
        }
        if (MakeJsp(&sWgeo[sWgeoCount], (cEntry*)data, aid))
            sWgeoCount++;
    }
    return sWgeoCount;
}

S32 zWgeoJsp_Count()
{
    return sWgeoCount;
}

xJSPHeader* zWgeoJsp_Get(S32 i, U32* assetID)
{
    if (i < 0 || i >= sWgeoCount)
        return NULL;
    if (assetID)
        *assetID = sWgeo[i].aid;
    return sWgeo[i].jsp;
}

void* zWgeoJsp_Widget(void* widget, U32 widgetID)
{
    S32 i;

    if (!widget && !widgetID)
        return widget;
    for (i = 0; i < sWgeoCount; i++) {
        if (widget == (void*)sWgeo[i].wgeo || (widgetID && widgetID == sWgeo[i].aid))
            return sWgeo[i].jsp;
    }
    return widget;
}

void zWgeoJsp_SceneExit()
{
    S32 i;

    // as JSP assets are unloaded: the first destroyed takes the environment's world with it
    for (i = 0; i < sWgeoCount; i++) {
        if (sWgeo[i].jsp)
            xJSP_Destroy(sWgeo[i].jsp);
        zJspFree(sWgeo[i].buffer);
        memset(&sWgeo[i], 0, sizeof(sWgeo[i]));
    }
    sWgeoCount = 0;
    sPrepared = 0;
}
