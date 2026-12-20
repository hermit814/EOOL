#include "xCommon.h"
#include "crash/zGoolRender.h"
#include "crash/zCrashEnv.h"

#include "crash/cGfx.h"
#include "crash/cGool.h"
#include "crash/cNS.h"
#include "crash/zGoolEventBridge.h"
#include "crash/zGoolLog.h"
#include "crash/cPlatform.h"
#include "xCam.h"
#include "xOutputMgr.h"
#include "zGlobals.h"
#include "zRenderState.h"

#include <rwcore.h>

S32 gGoolRenderWorld = 1;
S32 gGoolRenderObjects = 1;

// ----------------------------------------------------------------------------
// Draw list: objects that GOOL drew in the last frame (c1 draws while updating)
// ----------------------------------------------------------------------------

#define DRAW_LIST_MAX 192

static gool_object* sDrawList[DRAW_LIST_MAX];
static S32 sDrawCount;

static void zGoolRenderDrawHook(gool_object* obj)
{
    S32 i;

    for (i = 0; i < sDrawCount; i++) {
        if (sDrawList[i] == obj)
            return;
    }
    if (sDrawCount < DRAW_LIST_MAX)
        sDrawList[sDrawCount++] = obj;
}

void zGoolRender_Init()
{
    gGoolHost.draw = zGoolRenderDrawHook;
    sDrawCount = 0;
}

// ----------------------------------------------------------------------------
// Smoothing: GOOL updates at the PS1's 30 Hz, the screen at 60. Between two GOOL frames
// objects are shown part way from where they were to where they are, by how far the clock
// is into the next GOOL frame (one GOOL frame behind, as any such smoothing is).
// ----------------------------------------------------------------------------

S32 gGoolSmoothMotion = 1;

#define INTERP_SLOTS (GOOL_OBJECT_COUNT + 1) // the object pool, and the main object
#define INTERP_ANG_MASK 0xFFF               // c1 angles: 0x1000 a turn

struct zGoolInterpSlot
{
    cVec trans;
    cAng rot;
    cVec scale;
    cEntry* global;
    S32 valid;
};

static zGoolInterpSlot sPrev[INTERP_SLOTS];  // before the latest GOOL frame
static zGoolInterpSlot sSaved[INTERP_SLOTS]; // the real state, while smoothing
static S32 sInterpActive;

static gool_object* InterpSlotObject(S32 i)
{
    gool_object* obj;

    if (i < GOOL_OBJECT_COUNT)
        obj = gGoolObjects ? &gGoolObjects[i] : NULL;
    else {
        obj = gGoolCrash; // only when it isn't in the pool
        if (obj && gGoolObjects && obj >= gGoolObjects && obj < gGoolObjects + GOOL_OBJECT_COUNT)
            obj = NULL;
    }
    if (!obj || obj->handle.type != GOOL_HANDLE_OBJECT)
        return NULL;
    return obj;
}

static void InterpSnapshot()
{
    S32 i;

    for (i = 0; i < INTERP_SLOTS; i++) {
        gool_object* obj = InterpSlotObject(i);
        zGoolInterpSlot* p = &sPrev[i];

        p->valid = obj != NULL;
        if (!obj)
            continue;
        p->trans = obj->trans;
        p->rot = obj->rot;
        p->scale = obj->scale;
        p->global = obj->global;
    }
}

static inline S32 LerpS32(S32 a, S32 b, F32 t)
{
    return a + (S32)((F32)(b - a) * t);
}

static inline S32 LerpAng(S32 a, S32 b, F32 t)
{
    S32 d = ((b - a + 0x800) & INTERP_ANG_MASK) - 0x800; // the short way round
    S32 r = b - (S32)((F32)d * (1.0f - t));
    if (!((a | b) & ~INTERP_ANG_MASK))
        r &= INTERP_ANG_MASK; // keep angles that were in 0-0xFFF there
    return r;
}

void zGoolRender_InterpBegin(F32 t)
{
    S32 i, far;

    if (sInterpActive || !gGoolSmoothMotion || !gCrashNS.inited)
        return;
    if (t < 0.0f)
        t = 0.0f;
    if (t >= 1.0f)
        return;
    // a jump of more than 2 m in one GOOL frame is a teleport: no smoothing
    far = (S32)(2.0f * zGoolUnitsPerMeterScaled());
    for (i = 0; i < INTERP_SLOTS; i++) {
        gool_object* obj = InterpSlotObject(i);
        zGoolInterpSlot* p = &sPrev[i];
        zGoolInterpSlot* sv = &sSaved[i];

        sv->valid = 0;
        if (!obj || !p->valid || p->global != obj->global || obj == gGoolNoclipObj)
            continue; // spawned since the last GOOL frame, or moved every frame (no-clip)
        if (CRASH_ABS(obj->trans.x - p->trans.x) > far || CRASH_ABS(obj->trans.y - p->trans.y) > far
            || CRASH_ABS(obj->trans.z - p->trans.z) > far)
            continue;
        sv->trans = obj->trans;
        sv->rot = obj->rot;
        sv->scale = obj->scale;
        sv->valid = 1;
        obj->trans.x = LerpS32(p->trans.x, sv->trans.x, t);
        obj->trans.y = LerpS32(p->trans.y, sv->trans.y, t);
        obj->trans.z = LerpS32(p->trans.z, sv->trans.z, t);
        obj->rot.y = LerpAng(p->rot.y, sv->rot.y, t);
        obj->rot.x = LerpAng(p->rot.x, sv->rot.x, t);
        obj->rot.z = LerpAng(p->rot.z, sv->rot.z, t);
        obj->scale.x = LerpS32(p->scale.x, sv->scale.x, t);
        obj->scale.y = LerpS32(p->scale.y, sv->scale.y, t);
        obj->scale.z = LerpS32(p->scale.z, sv->scale.z, t);
    }
    sInterpActive = 1;
}

void zGoolRender_SmoothPose(gool_object* obj, F32 t, cVec* out, S32* yaw)
{
    S32 i, far;

    *out = obj->trans;
    if (yaw)
        *yaw = obj->rot.x; // c1's turn about the vertical (see cGfx ModelXform)
    if (!gGoolSmoothMotion || sInterpActive || obj == gGoolNoclipObj || t >= 1.0f)
        return;
    if (t < 0.0f)
        t = 0.0f;
    far = (S32)(2.0f * zGoolUnitsPerMeterScaled());
    for (i = 0; i < INTERP_SLOTS; i++) {
        zGoolInterpSlot* p = &sPrev[i];
        if (InterpSlotObject(i) != obj)
            continue;
        if (!p->valid || p->global != obj->global || CRASH_ABS(obj->trans.x - p->trans.x) > far
            || CRASH_ABS(obj->trans.y - p->trans.y) > far || CRASH_ABS(obj->trans.z - p->trans.z) > far)
            return;
        out->x = LerpS32(p->trans.x, obj->trans.x, t);
        out->y = LerpS32(p->trans.y, obj->trans.y, t);
        out->z = LerpS32(p->trans.z, obj->trans.z, t);
        if (yaw)
            *yaw = LerpAng(p->rot.x, obj->rot.x, t);
        return;
    }
}

void zGoolRender_InterpEnd()
{
    S32 i;

    if (!sInterpActive)
        return;
    for (i = 0; i < INTERP_SLOTS; i++) {
        gool_object* obj = InterpSlotObject(i);
        zGoolInterpSlot* sv = &sSaved[i];

        if (obj && sv->valid) {
            obj->trans = sv->trans;
            obj->rot = sv->rot;
            obj->scale = sv->scale;
        }
        sv->valid = 0;
    }
    sInterpActive = 0;
}

void zGoolRender_BeginStep()
{
    zGoolRender_InterpEnd(); // never step from a smoothed state
    InterpSnapshot();
    sDrawCount = 0;
}

// ----------------------------------------------------------------------------
// Texture cache: one RwTexture per (page, region, palette, opacity)
// ----------------------------------------------------------------------------

#define TEX_CACHE_SIZE 4096 // power of two

struct zGoolTexEntry
{
    const U8* page;
    U32 rgninfo;
    U32 extra; // clut_x, opaque
    RwTexture* tex;
};

static zGoolTexEntry sTexCache[TEX_CACHE_SIZE];
static S32 sTexCount;
static S32 sTexFlush; // full: empty it before the next frame
static S32 sTexFullWarned;

static RwTexture* zGoolTexCreate(const U8* page, U32 colinfo, U32 rgninfo)
{
    cGfxRegion rg;
    RwImage* image;
    RwRaster* raster;
    RwTexture* tex;

    cGfxRegionGet(rgninfo, &rg);
    image = RwImageCreate(rg.w, rg.h, 32);
    if (!image)
        return NULL;
    RwImageAllocatePixels(image);
    cGfxRegionDecode(page, colinfo, rgninfo, image->cpPixels, image->stride);
    raster = RwRasterCreate(rg.w, rg.h, 0, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888);
    if (!raster) {
        RwImageDestroy(image);
        return NULL;
    }
    RwRasterSetFromImage(raster, image);
    RwImageDestroy(image);
    tex = RwTextureCreate(raster);
    if (!tex) {
        RwRasterDestroy(raster);
        return NULL;
    }
    RwTextureSetFilterMode(tex, rwFILTERNEAREST);
    RwTextureSetAddressing(tex, rwTEXTUREADDRESSCLAMP);
    return tex;
}

static U32 sTexBytes; // texels made, for the log

// warm: made ahead (zGoolRender_PrepareTextures); a full cache then just stops, it isn't emptied
static RwTexture* zGoolTexFind(const U8* page, U32 colinfo, U32 rgninfo, S32 warm)
{
    U32 extra = CRASH_COLINFO_CLUT_X(colinfo) | ((CRASH_COLINFO_SEMI_TRANS(colinfo) == CRASH_BLEND_OPAQUE) << 4);
    U32 h = ((U32)page >> 4) ^ (rgninfo * 0x9E3779B1u) ^ (extra * 0x85EBCA6Bu);
    S32 i;

    for (i = 0; i < TEX_CACHE_SIZE; i++) {
        zGoolTexEntry* e = &sTexCache[(h + i) & (TEX_CACHE_SIZE - 1)];
        if (!e->page) {
            if (sTexCount >= TEX_CACHE_SIZE * 3 / 4) {
                if (warm)
                    return NULL;
                // full: emptied before the next frame (this one's batches still use them), so
                // the zones loaded then make their own again
                if (!sTexFullWarned)
                    zGoolLog("texture cache full (%d textures); emptied for the next frame", sTexCount);
                sTexFullWarned = 1;
                sTexFlush = 1;
                return NULL;
            }
            e->page = page;
            e->rgninfo = rgninfo;
            e->extra = extra;
            e->tex = zGoolTexCreate(page, colinfo, rgninfo);
            sTexCount++;
            if (e->tex) {
                cGfxRegion rg;
                cGfxRegionGet(rgninfo, &rg);
                sTexBytes += rg.w * rg.h * 4;
            }
            return e->tex;
        }
        if (e->page == page && e->rgninfo == rgninfo && e->extra == extra)
            return e->tex;
    }
    return NULL;
}

static RwTexture* zGoolTexGet(const U8* page, U32 colinfo, U32 rgninfo)
{
    return zGoolTexFind(page, colinfo, rgninfo, 0);
}

static void zGoolTexKill()
{
    S32 i;

    for (i = 0; i < TEX_CACHE_SIZE; i++) {
        if (sTexCache[i].tex)
            RwTextureDestroy(sTexCache[i].tex);
        sTexCache[i].page = NULL;
        sTexCache[i].tex = NULL;
    }
    sTexCount = 0;
    sTexBytes = 0;
    sTexFullWarned = 0;
    sTexFlush = 0;
}

// ----------------------------------------------------------------------------
// Batches
// ----------------------------------------------------------------------------

#define BATCH_VERTS 1536 // a multiple of 3
#define DEFER_MAX 768

struct zGoolDeferred
{
    cGfxTri tri;
    RwTexture* tex;
};

static RwIm3DVertex sVerts[BATCH_VERTS];
static S32 sVertCount;
static RwTexture* sBatchTex;
static S32 sBatchBlend;
static zGoolDeferred sDeferred[DEFER_MAX];
static S32 sDeferredCount;
static S32 sDeferring; // drawing the deferred (blended) triangles
static F32 sCamPos[3];
static F32 sMetersPerUnit;

static void zGoolSetBlend(S32 blend)
{
    switch (blend) {
    case CRASH_BLEND_ADD:
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        break;
    case CRASH_BLEND_SUBTRACT: // the PS1 subtracts; darken instead
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDZERO);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCCOLOR);
        break;
    default: // average, and opaque polygons' transparent texels
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
        break;
    }
    // blended polygons don't hide what's behind them
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)(blend == CRASH_BLEND_OPAQUE));
}

static void zGoolFlush()
{
    if (!sVertCount)
        return;
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, sBatchTex ? (void*)RwTextureGetRaster(sBatchTex) : NULL);
    zGoolSetBlend(sBatchBlend);
    if (RwIm3DTransform(sVerts, sVertCount, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA)) {
        RwIm3DRenderPrimitive(rwPRIMTYPETRILIST);
        RwIm3DEnd();
    }
    sVertCount = 0;
}

static inline U8 Double(U8 c)
{
    return c >= 128 ? 255 : (U8)(c * 2);
}

static void zGoolAddTri(const cGfxTri* tri, RwTexture* tex)
{
    S32 k;

    if (tex != sBatchTex || tri->blend != sBatchBlend || sVertCount + 3 > BATCH_VERTS) {
        zGoolFlush();
        sBatchTex = tex;
        sBatchBlend = tri->blend;
    }
    for (k = 0; k < 3; k++) {
        const cGfxVertex* v = &tri->v[k];
        RwIm3DVertex* o = &sVerts[sVertCount++];
        S32 units[3];
        F32 pos[3];
        U8 a;

        units[0] = (S32)(v->x * 256.0f);
        units[1] = (S32)(v->y * 256.0f);
        units[2] = (S32)(v->z * 256.0f);
        if (tri->backdrop) { // sky: around the camera
            pos[0] = sCamPos[0] + v->x * sMetersPerUnit;
            pos[1] = sCamPos[1] + v->y * sMetersPerUnit;
            pos[2] = sCamPos[2] + v->z * sMetersPerUnit;
        } else {
            zGoolUnitsToMeters(units, pos);
        }
        // untextured blended polygons are half transparent
        a = (!tex && tri->blend == CRASH_BLEND_AVERAGE) ? 0x80 : v->a;
        RwIm3DVertexSetPos(o, pos[0], pos[1], pos[2]);
        if (tex) { // the PS1 shows texel * color / 128
            RwIm3DVertexSetRGBA(o, Double(v->r), Double(v->g), Double(v->b), a);
        } else {
            RwIm3DVertexSetRGBA(o, v->r, v->g, v->b, a);
        }
        RwIm3DVertexSetUV(o, v->u, v->v);
    }
}

static S32 sTriangles;

static void zGoolTriFunc(const cGfxTri* tri, void*)
{
    sTriangles++;
    RwTexture* tex = tri->page ? zGoolTexGet(tri->page, tri->colinfo, tri->rgninfo) : NULL;

    if (tri->blend != CRASH_BLEND_OPAQUE && !sDeferring) {
        if (sDeferredCount < DEFER_MAX) {
            sDeferred[sDeferredCount].tri = *tri;
            sDeferred[sDeferredCount].tex = tex;
            sDeferredCount++;
            return;
        }
        // out of room: draw it now, unsorted
    }
    zGoolAddTri(tri, tex);
}

// ----------------------------------------------------------------------------
// World meshes: a loaded world's triangles whose textures don't animate, converted once (to
// meters, PS1 colors, UVs) and grouped by texture, so a frame draws each group with one call
// instead of decoding, looking up and converting every polygon. Freed a while after the world
// stops being drawn (its zone unloaded), and remade if the world's origin or scale changes.
// Animated polygons, and backdrops (skies, around the camera), are drawn polygon by polygon.
// ----------------------------------------------------------------------------

#define WORLD_MESH_MAX 512
#define WORLD_BUCKET_MAX 768
#define WORLD_IDLE_FRAMES 60   // a second at 60 Hz without being drawn: freed
#define WORLD_DRAW_CHUNK 6144  // vertices per RwIm3DTransform (a multiple of 3)
#define BLEND_DEFER_MAX 1024

struct zWorldBucket
{
    const U8* page; // NULL: untextured
    U32 colinfo;
    U32 rgninfo;
    U32 extra;      // what zGoolTexGet keys by, besides page and region
    S32 blend;
    U32 first;      // vertices
    U32 count;
};

struct zWorldMesh
{
    cEntry* wgeo;
    F32 sig[4];         // the world origin and scale it was made at
    U32 lastUsed;
    S32 bucketCount;
    zWorldBucket* buckets;
    RwIm3DVertex* verts;
    U32 vertCount;
    F32 lo[3], hi[3];   // its box, meters
    S32 failed;         // couldn't be made: drawn polygon by polygon
    S32 pinned;         // made ahead (a Crash environment's): kept until the scene ends
};

struct zWorldBlend
{
    zWorldMesh* mesh;
    S32 bucket;
};

static zWorldMesh sWorldMeshes[WORLD_MESH_MAX];
static zWorldBlend sWorldBlend[BLEND_DEFER_MAX];
static S32 sWorldBlendCount;
static U32 sWorldFrame;

static void* WorldAlloc(U32 size)
{
    return RWSRCGLOBAL(memoryFuncs).rwmalloc(size ? size : 4, 0);
}

static void WorldFree(void* p)
{
    if (p)
        RWSRCGLOBAL(memoryFuncs).rwfree(p);
}

static void WorldMeshFree(zWorldMesh* m)
{
    WorldFree(m->buckets);
    WorldFree(m->verts);
    cPlatformMemSet(m, 0, sizeof(*m));
}

static void WorldSig(F32* sig)
{
    sig[0] = gGoolWorldOrigin[0];
    sig[1] = gGoolWorldOrigin[1];
    sig[2] = gGoolWorldOrigin[2];
    sig[3] = zGoolUnitsPerMeterScaled();
}

struct zWorldBuild
{
    zWorldMesh* mesh;
    S32 pass;       // 0 counts by bucket, 1 fills
    S32 last;
    S32 overflow;
    U32* fill;
};

static S32 WorldBucketFor(zWorldBuild* b, const cGfxTri* tri)
{
    zWorldMesh* m = b->mesh;
    const U8* page = tri->page;
    U32 rgn = page ? tri->rgninfo : 0;
    U32 extra = page ? (CRASH_COLINFO_CLUT_X(tri->colinfo) | ((CRASH_COLINFO_SEMI_TRANS(tri->colinfo) == CRASH_BLEND_OPAQUE) << 4)) : 0;
    S32 i;

    if (b->last >= 0) {
        zWorldBucket* k = &m->buckets[b->last];
        if (k->page == page && k->rgninfo == rgn && k->extra == extra && k->blend == tri->blend)
            return b->last;
    }
    for (i = 0; i < m->bucketCount; i++) {
        zWorldBucket* k = &m->buckets[i];
        if (k->page == page && k->rgninfo == rgn && k->extra == extra && k->blend == tri->blend)
            return b->last = i;
    }
    if (b->pass || m->bucketCount >= WORLD_BUCKET_MAX) {
        b->overflow = 1;
        return -1;
    }
    m->buckets[m->bucketCount].page = page;
    m->buckets[m->bucketCount].colinfo = tri->colinfo;
    m->buckets[m->bucketCount].rgninfo = rgn;
    m->buckets[m->bucketCount].extra = extra;
    m->buckets[m->bucketCount].blend = tri->blend;
    m->buckets[m->bucketCount].count = 0;
    return b->last = m->bucketCount++;
}

static void WorldBuildTri(const cGfxTri* tri, void* data)
{
    zWorldBuild* b = (zWorldBuild*)data;
    zWorldMesh* m = b->mesh;
    S32 i = WorldBucketFor(b, tri), k;
    RwIm3DVertex* o;

    if (i < 0)
        return;
    if (b->pass == 0) {
        m->buckets[i].count += 3;
        return;
    }
    o = &m->verts[m->buckets[i].first + b->fill[i]];
    b->fill[i] += 3;
    for (k = 0; k < 3; k++, o++) {
        const cGfxVertex* v = &tri->v[k];
        S32 units[3];
        F32 pos[3];
        U8 a = (!tri->page && tri->blend == CRASH_BLEND_AVERAGE) ? 0x80 : v->a;
        S32 c;

        units[0] = (S32)(v->x * 256.0f);
        units[1] = (S32)(v->y * 256.0f);
        units[2] = (S32)(v->z * 256.0f);
        zGoolUnitsToMeters(units, pos);
        for (c = 0; c < 3; c++) {
            if (pos[c] < m->lo[c])
                m->lo[c] = pos[c];
            if (pos[c] > m->hi[c])
                m->hi[c] = pos[c];
        }
        RwIm3DVertexSetPos(o, pos[0], pos[1], pos[2]);
        if (tri->page) // the PS1 shows texel * color / 128
            RwIm3DVertexSetRGBA(o, Double(v->r), Double(v->g), Double(v->b), a);
        else
            RwIm3DVertexSetRGBA(o, v->r, v->g, v->b, a);
        RwIm3DVertexSetUV(o, v->u, v->v);
    }
}

static S32 WorldMeshBuild(zWorldMesh* m, cEntry* wgeo)
{
    zWorldBuild b;
    U32 at = 0;
    S32 i;

    cPlatformMemSet(m, 0, sizeof(*m));
    m->wgeo = wgeo;
    WorldSig(m->sig);
    m->lo[0] = m->lo[1] = m->lo[2] = 1e30f;
    m->hi[0] = m->hi[1] = m->hi[2] = -1e30f;
    m->buckets = (zWorldBucket*)WorldAlloc(WORLD_BUCKET_MAX * sizeof(zWorldBucket));
    if (!m->buckets) {
        m->failed = 1;
        return 0;
    }
    cPlatformMemSet(&b, 0, sizeof(b));
    b.mesh = m;
    b.last = -1;
    cGfxEmitWorldPolys(wgeo, 0, CGFX_POLYS_STATIC, WorldBuildTri, &b);
    if (b.overflow) {
        zGoolLog("a world has over %d textures; drawn polygon by polygon", WORLD_BUCKET_MAX);
        WorldFree(m->buckets);
        m->buckets = NULL;
        m->failed = 1;
        return 0;
    }
    for (i = 0; i < m->bucketCount; i++) {
        m->buckets[i].first = at;
        at += m->buckets[i].count;
    }
    m->vertCount = at;
    m->verts = (RwIm3DVertex*)WorldAlloc(at * sizeof(RwIm3DVertex));
    b.fill = (U32*)WorldAlloc(m->bucketCount * sizeof(U32));
    if (!m->verts || !b.fill) {
        WorldFree(b.fill);
        WorldFree(m->buckets);
        WorldFree(m->verts);
        m->buckets = NULL;
        m->verts = NULL;
        m->failed = 1;
        zGoolLog("out of memory for a world's mesh (%u vertices); drawn polygon by polygon", at);
        return 0;
    }
    cPlatformMemSet(b.fill, 0, m->bucketCount * sizeof(U32));
    b.pass = 1;
    b.last = -1;
    cGfxEmitWorldPolys(wgeo, 0, CGFX_POLYS_STATIC, WorldBuildTri, &b);
    WorldFree(b.fill);
    return 1;
}

// The world's mesh, made if it isn't (or was made at another origin or scale); NULL if it
// can't be (draw it polygon by polygon)
static zWorldMesh* WorldMeshGet(cEntry* wgeo)
{
    zWorldMesh* free = NULL;
    zWorldMesh* oldest = NULL;
    F32 sig[4];
    S32 i;

    WorldSig(sig);
    for (i = 0; i < WORLD_MESH_MAX; i++) {
        zWorldMesh* m = &sWorldMeshes[i];
        if (m->wgeo == wgeo) {
            if (m->sig[0] != sig[0] || m->sig[1] != sig[1] || m->sig[2] != sig[2] || m->sig[3] != sig[3]) {
                S32 pinned = m->pinned; // remade where the world now is, still kept
                WorldMeshFree(m);
                WorldMeshBuild(m, wgeo);
                m->pinned = pinned;
                m->lastUsed = sWorldFrame;
                return m->failed ? NULL : m;
            }
            m->lastUsed = sWorldFrame;
            return m->failed ? NULL : m;
        }
        if (!m->wgeo && !free)
            free = m;
        // when all are in use, the one drawn longest ago goes, made-ahead ones last
        if (m->wgeo && (!oldest || (oldest->pinned && !m->pinned)
                        || (oldest->pinned == m->pinned && m->lastUsed < oldest->lastUsed)))
            oldest = m;
    }
    if (!free) {
        if (!oldest || oldest->lastUsed == sWorldFrame)
            return NULL;
        WorldMeshFree(oldest);
        free = oldest;
    }
    WorldMeshBuild(free, wgeo);
    free->lastUsed = sWorldFrame;
    return free->failed ? NULL : free;
}

// Textures made ahead: making one (decoding the region, converting it to a GameCube raster)
// is the slow part of a zone coming into view, so every world's and model's are made when
// the level loads, not when they're first drawn.
static void PrepareTexture(const U8* page, U32 colinfo, U32 rgninfo, void* context)
{
    S32* stopped = (S32*)context;

    if (!*stopped && !zGoolTexFind(page, colinfo, rgninfo, 1) && sTexCount >= TEX_CACHE_SIZE * 3 / 4)
        *stopped = 1;
}

static void PrepareEntryTextures(cEntry* en, void* context)
{
    cGfxForEachTexture(en, PrepareTexture, context);
}

void zGoolRender_PrepareTextures()
{
    S32 stopped = 0;
    S32 before = sTexCount;

    if (!gCrashNS.inited)
        return;
    NSForEachEntry(eCrashEntry_WGEO, PrepareEntryTextures, &stopped);
    NSForEachEntry(eCrashEntry_TGEO, PrepareEntryTextures, &stopped);
    zGoolLog("%d Crash textures made ahead (%d in all, %u KB)%s", sTexCount - before, sTexCount, sTexBytes / 1024,
             stopped ? "; the cache is full, the rest are made when drawn" : "");
}

S32 zGoolRender_PrepareWorld(cEntry* wgeo)
{
    zWorldMesh* m;

    if (!gCrashNS.inited || !wgeo || CRASH_ISERRORCODE(wgeo) || cGfxWorldIsBackdrop(wgeo))
        return 0;
    m = WorldMeshGet(wgeo);
    if (!m)
        return 0;
    m->pinned = 1;
    return (S32)(m->vertCount / 3);
}

// Frees the meshes of worlds not drawn for a while (their zones unloaded), but made-ahead ones
static void WorldMeshesAge()
{
    S32 i;

    sWorldFrame++;
    for (i = 0; i < WORLD_MESH_MAX; i++) {
        zWorldMesh* m = &sWorldMeshes[i];
        if (m->wgeo && !m->pinned && sWorldFrame - m->lastUsed > WORLD_IDLE_FRAMES)
            WorldMeshFree(m);
    }
}

static void WorldMeshesKill()
{
    S32 i;

    for (i = 0; i < WORLD_MESH_MAX; i++) {
        if (sWorldMeshes[i].wgeo)
            WorldMeshFree(&sWorldMeshes[i]);
    }
    sWorldBlendCount = 0;
}

static void WorldDrawBucket(const zWorldMesh* m, const zWorldBucket* k)
{
    RwTexture* tex = k->page ? zGoolTexGet(k->page, k->colinfo, k->rgninfo) : NULL;
    U32 at = 0;

    sTriangles += k->count / 3;
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, tex ? (void*)RwTextureGetRaster(tex) : NULL);
    zGoolSetBlend(k->blend);
    while (at < k->count) {
        U32 n = k->count - at;
        if (n > WORLD_DRAW_CHUNK)
            n = WORLD_DRAW_CHUNK;
        if (RwIm3DTransform(m->verts + k->first + at, n, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA)) {
            RwIm3DRenderPrimitive(rwPRIMTYPETRILIST);
            RwIm3DEnd();
        }
        at += n;
    }
}

// Draws a world: its mesh's opaque groups now, blended ones after everything opaque, and
// animated polygons as they are this frame
static void WorldDraw(cEntry* wgeo, void*)
{
    zWorldMesh* m;
    S32 i;

    if (cGfxWorldIsBackdrop(wgeo)) { // a sky: around the camera, polygon by polygon
        cGfxEmitWorld(wgeo, gGoolFramesElapsed, zGoolTriFunc, NULL);
        return;
    }
    m = WorldMeshGet(wgeo);
    if (!m) {
        cGfxEmitWorld(wgeo, gGoolFramesElapsed, zGoolTriFunc, NULL);
        return;
    }
    zGoolFlush(); // what's batched goes first
    for (i = 0; i < m->bucketCount; i++) {
        const zWorldBucket* k = &m->buckets[i];
        if (!k->count)
            continue;
        if (k->blend != CRASH_BLEND_OPAQUE) {
            if (sWorldBlendCount < BLEND_DEFER_MAX) {
                sWorldBlend[sWorldBlendCount].mesh = m;
                sWorldBlend[sWorldBlendCount].bucket = i;
                sWorldBlendCount++;
                continue;
            }
        }
        WorldDrawBucket(m, k);
    }
    sBatchTex = NULL;
    sBatchBlend = -1; // the render states changed: the next batch sets its own
    cGfxEmitWorldPolys(wgeo, gGoolFramesElapsed, CGFX_POLYS_ANIMATED, zGoolTriFunc, NULL);
}

static void WorldDrawBlended()
{
    S32 i;

    zGoolFlush();
    for (i = 0; i < sWorldBlendCount; i++)
        WorldDrawBucket(sWorldBlend[i].mesh, &sWorldBlend[i].mesh->buckets[sWorldBlend[i].bucket]);
    sWorldBlendCount = 0;
    sBatchTex = NULL;
    sBatchBlend = -1;
}

// The current zone's worlds (a scene without Crash environments)
static void ZoneWorldsDraw(cEntry* zone)
{
    cZoneHeader* header;
    S32 i;

    if (!zone || CRASH_ISERRORCODE(zone) || zone->type != eCrashEntry_ZDAT || zone->item_count < 1)
        return;
    header = (cZoneHeader*)CRASH_ITEM(zone, 0);
    for (i = 0; i < (S32)header->world_count && i < 8; i++) {
        U32 ref = header->worlds[i].eid;
        cEntry* wgeo = NSLookup(&ref);
        if (!CRASH_ISERRORCODE(wgeo))
            WorldDraw(wgeo, NULL);
    }
}

struct zWorldTriWalk
{
    const F32* lo;
    const F32* hi;
    zGoolWorldTriFunc func;
    void* context;
};

static void WorldWalk(cEntry* wgeo, void* data)
{
    zWorldTriWalk* w = (zWorldTriWalk*)data;
    zWorldMesh* m;
    U32 i;

    if (cGfxWorldIsBackdrop(wgeo))
        return;
    m = WorldMeshGet(wgeo);
    if (!m)
        return;
    if (m->hi[0] < w->lo[0] || m->lo[0] > w->hi[0] || m->hi[1] < w->lo[1] || m->lo[1] > w->hi[1]
        || m->hi[2] < w->lo[2] || m->lo[2] > w->hi[2])
        return; // nowhere near
    for (i = 0; i + 2 < m->vertCount; i += 3) {
        const RwIm3DVertex* v = &m->verts[i];
        F32 p[3][3];
        S32 k;
        for (k = 0; k < 3; k++) {
            p[k][0] = v[k].x;
            p[k][1] = v[k].y;
            p[k][2] = v[k].z;
        }
        w->func(p[0], p[1], p[2], w->context);
    }
}

void zGoolRender_ForEachWorldTri(const F32* lo, const F32* hi, zGoolWorldTriFunc func, void* context)
{
    zWorldTriWalk w;

    if (!gCrashNS.inited)
        return;
    w.lo = lo;
    w.hi = hi;
    w.func = func;
    w.context = context;
    if (zCrashEnv_Count()) {
        zCrashEnv_ForEachWorld(WorldWalk, &w);
    } else if (gGoolCurZone && !CRASH_ISERRORCODE(gGoolCurZone) && gGoolCurZone->type == eCrashEntry_ZDAT) {
        cZoneHeader* header = (cZoneHeader*)CRASH_ITEM(gGoolCurZone, 0);
        S32 i;
        for (i = 0; i < (S32)header->world_count && i < 8; i++) {
            U32 ref = header->worlds[i].eid;
            cEntry* wgeo = NSLookup(&ref);
            if (!CRASH_ISERRORCODE(wgeo))
                WorldWalk(wgeo, &w);
        }
    }
}

// ----------------------------------------------------------------------------
// Scene
// ----------------------------------------------------------------------------

static void zGoolCameraAxes(F32* right, F32* up)
{
    RwCamera* cam = globals.screen ? globals.screen->icam : NULL;
    RwMatrix* m;
    F32 at[3];

    right[0] = 1.0f; right[1] = 0.0f; right[2] = 0.0f;
    up[0] = 0.0f; up[1] = 1.0f; up[2] = 0.0f;
    sCamPos[0] = sCamPos[1] = sCamPos[2] = 0.0f;
    if (!cam || !RwCameraGetFrame(cam))
        return;
    m = RwFrameGetLTM(RwCameraGetFrame(cam));
    if (!m)
        return;
    up[0] = m->up.x;
    up[1] = m->up.y;
    up[2] = m->up.z;
    at[0] = m->at.x;
    at[1] = m->at.y;
    at[2] = m->at.z;
    // screen right = at x up (whatever handedness the camera frame's own right has)
    right[0] = at[1] * up[2] - at[2] * up[1];
    right[1] = at[2] * up[0] - at[0] * up[2];
    right[2] = at[0] * up[1] - at[1] * up[0];
    sCamPos[0] = m->pos.x;
    sCamPos[1] = m->pos.y;
    sCamPos[2] = m->pos.z;
}

S32 zGoolRender_DrawnCount()
{
    return sDrawCount;
}

gool_object* zGoolRender_Drawn(S32 i)
{
    return (i >= 0 && i < sDrawCount) ? sDrawList[i] : NULL;
}

void zGoolRender_CameraAxes(F32* right, F32* up, F32* pos)
{
    zGoolCameraAxes(right, up);
    if (pos) {
        pos[0] = sCamPos[0];
        pos[1] = sCamPos[1];
        pos[2] = sCamPos[2];
    }
}

void zGoolRender_SceneRender()
{
    F32 right[3], up[3];
    S32 i;

    if (!gCrashNS.inited)
        return;
    zCrashEnv_Update(); // the zones the players are in and next to are the ones loaded
    if (sTexFlush) {
        zGoolTexKill();
        sTexFlush = 0;
    }

    zGoolCameraAxes(right, up);
    sMetersPerUnit = 256.0f / zGoolUnitsPerMeterScaled();
    sVertCount = 0;
    sBatchTex = NULL;
    sBatchBlend = CRASH_BLEND_OPAQUE;
    sDeferredCount = 0;
    sDeferring = 0;

    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERNEAREST);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);

    sTriangles = 0;
    // the Crash environments' worlds, wherever the camera is; a scene without one draws the
    // current zone's worlds, as c1 does
    WorldMeshesAge();
    sWorldBlendCount = 0;
    if (gGoolRenderWorld && zCrashEnv_Count())
        zCrashEnv_ForEachWorld(WorldDraw, NULL);
    else if (gGoolRenderWorld && gGoolCurZone && (gGoolGlobals.cur_display_flags & GOOL_FLAG_DISPLAY_WORLDS))
        ZoneWorldsDraw(gGoolCurZone);

    gGoolStatus.drawn = 0;
    if (gGoolRenderObjects) {
        for (i = 0; i < sDrawCount; i++) {
            if (cGfxEmitObject(sDrawList[i], right, up, zGoolTriFunc, NULL))
                gGoolStatus.drawn++;
        }
    }
    zGoolFlush();
    gGoolStatus.triangles = sTriangles;

    WorldDrawBlended(); // the worlds' blended groups, after everything opaque
    sDeferring = 1;
    for (i = 0; i < sDeferredCount; i++)
        zGoolAddTri(&sDeferred[i].tri, sDeferred[i].tex);
    zGoolFlush();
    sDeferring = 0;

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
    // everything zRenderState tracks may have changed
    zRenderStateSetDirty(k_ZRENDERSTATE_TEXTUREFILTER | k_ZRENDERSTATE_TEXTUREADDRESS | k_ZRENDERSTATE_FOG
                         | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_CULLMODE | k_ZRENDERSTATE_SRCBLEND
                         | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_SHADEMODE | k_ZRENDERSTATE_ZWRITE
                         | k_ZRENDERSTATE_ZTEST);
}

void zGoolRender_SceneExit()
{
    zGoolRender_InterpEnd();
    cPlatformMemSet(sPrev, 0, sizeof(sPrev));
    zGoolTexKill();
    WorldMeshesKill();
    sDrawCount = 0;
    sDeferredCount = 0;
    if (gGoolHost.draw == zGoolRenderDrawHook)
        gGoolHost.draw = NULL;
}
