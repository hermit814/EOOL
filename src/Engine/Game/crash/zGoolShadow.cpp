#include "xCommon.h"
#include "crash/zGoolShadow.h"
#include "crash/zCrashEnv.h"

#include "crash/cGfx.h"
#include "crash/cGool.h"
#include "crash/cNS.h"
#include "crash/cPlatform.h"
#include "crash/zGoolCollide.h"
#include "crash/zGoolEventBridge.h"
#include "crash/zGoolRender.h"
#include "xEnt.h"
#include "xMath.h"
#include "xRenderState.h"
#include "xShadow.h"
#include "xShadowSimple.h"

#include <rwcore.h>

S32 gGoolShadowsCast = 1;
S32 gGoolShadowsReceive = 1;
F32 gGoolShadowStrength = 0.3f;
F32 gGoolShadowDistance = 30.0f;

#define SHADOW_DEPTH 10.0f       // how far below a caster its shadow reaches (EvilEngine's default)
#define SHADOW_CAM_DEPTH 286.4786f // where the shadow camera looks (xShadow.cpp)
#define SHADOW_EPSILON 0.00001f

// Crash world units (cGfxVertex) to meters
static F32 sMetersPerUnit;

static inline void ToMeters(const cGfxVertex* v, xVec3* m)
{
    m->x = v->x * sMetersPerUnit + gGoolWorldOrigin[0];
    m->y = v->y * sMetersPerUnit + gGoolWorldOrigin[1];
    m->z = v->z * sMetersPerUnit + gGoolWorldOrigin[2];
}

static void UpdateScale()
{
    sMetersPerUnit = 256.0f / zGoolUnitsPerMeterScaled();
}

static gool_object* sSelf; // the caster, which doesn't receive its own shadow

// Emits the drawn objects (but the caster), which receive shadows; the loaded worlds' triangles
// come from their meshes (zGoolRender_ForEachWorldTri)
static void EmitReceivers(cGfxTriFunc func, void* ctx)
{
    F32 right[3], up[3];
    S32 i;

    zGoolRender_CameraAxes(right, up, NULL);
    for (i = 0; i < zGoolRender_DrawnCount(); i++) {
        gool_object* obj = zGoolRender_Drawn(i);
        if (obj != sSelf)
            cGfxEmitObject(obj, right, up, func, ctx);
    }
}

// ----------------------------------------------------------------------------
// Receiving projected shadows: Crash triangles join a shadow cache
// ----------------------------------------------------------------------------

struct FillContext
{
    xShadowCache* cache;
    F32 minNormY;
    F32 lo[3], hi[3];
};

static void FillTriMeters(const xVec3* v, FillContext* fc)
{
    xShadowCache* cache = fc->cache;
    xVec3 e1, e2, n;
    F32 len, dydx, dydz, depth0;
    xShadowPoly* poly;
    S32 k;

    if (cache->polyCount >= SHADOW_CACHE_POLY_MAX)
        return;
    // bounds
    if ((v[0].x < fc->lo[0] && v[1].x < fc->lo[0] && v[2].x < fc->lo[0])
        || (v[0].x > fc->hi[0] && v[1].x > fc->hi[0] && v[2].x > fc->hi[0])
        || (v[0].y < fc->lo[1] && v[1].y < fc->lo[1] && v[2].y < fc->lo[1])
        || (v[0].y > fc->hi[1] && v[1].y > fc->hi[1] && v[2].y > fc->hi[1])
        || (v[0].z < fc->lo[2] && v[1].z < fc->lo[2] && v[2].z < fc->lo[2])
        || (v[0].z > fc->hi[2] && v[1].z > fc->hi[2] && v[2].z > fc->hi[2]))
        return;
    // normal, facing up (PS1 winding depended on the screen)
    e1.x = v[1].x - v[0].x; e1.y = v[1].y - v[0].y; e1.z = v[1].z - v[0].z;
    e2.x = v[2].x - v[0].x; e2.y = v[2].y - v[0].y; e2.z = v[2].z - v[0].z;
    n.x = e1.y * e2.z - e1.z * e2.y;
    n.y = e1.z * e2.x - e1.x * e2.z;
    n.z = e1.x * e2.y - e1.y * e2.x;
    len = xsqrt(n.x * n.x + n.y * n.y + n.z * n.z);
    if (len <= SHADOW_EPSILON)
        return;
    if (n.y < 0.0f)
        len = -len;
    n.x /= len; n.y /= len; n.z /= len;
    if (n.y < fc->minNormY || n.y <= SHADOW_EPSILON)
        return;

    // as shadowCacheEnvCB (xShadow.cpp) does for the scene's own triangles
    poly = &cache->poly[cache->polyCount++];
    for (k = 0; k < 3; k++) {
        poly->vert[k].x = v[k].x;
        poly->vert[k].y = v[k].y;
        poly->vert[k].z = v[k].z;
    }
    poly->vert[0].w = n.x;
    poly->vert[1].w = n.y;
    poly->vert[2].w = n.z;

    dydx = -n.x / n.y;
    dydz = -n.z / n.y;
    depth0 = v[0].y + (dydx * (cache->pos.x - v[0].x) + dydz * (cache->pos.z - v[0].z));
    poly->depth = cache->pos.y - v[0].y;
    if (poly->depth < cache->minDepth)
        cache->minDepth = poly->depth;
    if (poly->depth > cache->maxDepth)
        cache->maxDepth = poly->depth;

    {
        F32 n0x = v[0].z - v[1].z, n0z = v[1].x - v[0].x;
        F32 n0d = n0x * (cache->pos.x - v[0].x) + n0z * (cache->pos.z - v[0].z);
        F32 n1x = v[1].z - v[2].z, n1z = v[2].x - v[1].x;
        F32 n1d = n1x * (cache->pos.x - v[1].x) + n1z * (cache->pos.z - v[1].z);
        F32 n2x = v[2].z - v[0].z, n2z = v[0].x - v[2].x;
        F32 n2d = n2x * (cache->pos.x - v[2].x) + n2z * (cache->pos.z - v[2].z);
        F32 rx = 0.5f * cache->radius.x, rz = 0.5f * cache->radius.y;
        F32 d;

        // the winding the edge tests expect is the scene's; try both
        F32 s = (n0d <= SHADOW_EPSILON && n1d <= SHADOW_EPSILON && n2d <= SHADOW_EPSILON) ? 1.0f : -1.0f;
        n0d *= s; n1d *= s; n2d *= s;
        n0x *= s; n1x *= s; n2x *= s;
        n0z *= s; n1z *= s; n2z *= s;

        if (n0d <= SHADOW_EPSILON && n1d <= SHADOW_EPSILON && n2d <= SHADOW_EPSILON) {
            d = depth0;
            if (d > cache->polyRayDepth[0]) cache->polyRayDepth[0] = d;
        }
        if (n0d + n0x * rx <= SHADOW_EPSILON && n1d + n1x * rx <= SHADOW_EPSILON && n2d + n2x * rx <= SHADOW_EPSILON) {
            d = depth0 + dydx * rx;
            if (d > cache->polyRayDepth[1]) cache->polyRayDepth[1] = d;
        }
        if (n0d - n0x * rx <= SHADOW_EPSILON && n1d - n1x * rx <= SHADOW_EPSILON && n2d - n2x * rx <= SHADOW_EPSILON) {
            d = depth0 - dydx * rx;
            if (d > cache->polyRayDepth[2]) cache->polyRayDepth[2] = d;
        }
        if (n0d + n0z * rz <= SHADOW_EPSILON && n1d + n1z * rz <= SHADOW_EPSILON && n2d + n2z * rz <= SHADOW_EPSILON) {
            d = depth0 + dydz * rz;
            if (d > cache->polyRayDepth[3]) cache->polyRayDepth[3] = d;
        }
        if (n0d - n0z * rz <= SHADOW_EPSILON && n1d - n1z * rz <= SHADOW_EPSILON && n2d - n2z * rz <= SHADOW_EPSILON) {
            d = depth0 - dydz * rz;
            if (d > cache->polyRayDepth[4]) cache->polyRayDepth[4] = d;
        }
    }
}

static void FillTri(const cGfxTri* tri, void* data)
{
    xVec3 v[3];
    S32 k;

    if (tri->backdrop)
        return;
    for (k = 0; k < 3; k++)
        ToMeters(&tri->v[k], &v[k]);
    FillTriMeters(v, (FillContext*)data);
}

static void FillWorldTri(const F32* p0, const F32* p1, const F32* p2, void* data)
{
    xVec3 v[3];

    v[0].x = p0[0]; v[0].y = p0[1]; v[0].z = p0[2];
    v[1].x = p1[0]; v[1].y = p1[1]; v[1].z = p1[2];
    v[2].x = p2[0]; v[2].y = p2[1]; v[2].z = p2[2];
    FillTriMeters(v, (FillContext*)data);
}

void zGoolShadowFillCache(xShadowCache* cache, F32 minNormY)
{
    FillContext fc;
    F32 r = cache->radius.x;

    if (!gGoolShadowsReceive || !gCrashNS.inited || !cache || !cache->poly)
        return;
    UpdateScale();
    fc.cache = cache;
    fc.minNormY = minNormY;
    // the box xShadowVertical_FillCache queries the scene with
    fc.lo[0] = cache->pos.x - r;
    fc.hi[0] = cache->pos.x + r;
    fc.lo[1] = cache->pos.y - r - SHADOW_DEPTH;
    fc.hi[1] = cache->pos.y + r;
    fc.lo[2] = cache->pos.z - r;
    fc.hi[2] = cache->pos.z + r;
    zGoolRender_ForEachWorldTri(fc.lo, fc.hi, FillWorldTri, &fc); // worlds near the shadow
    EmitReceivers(FillTri, &fc);
}

// ----------------------------------------------------------------------------
// Receiving blob shadows: the Crash floor under the shadow
// ----------------------------------------------------------------------------

void zGoolShadowSimpleRay(xShadowSimpleCache* cache, const xVec3* start, F32 length)
{
    xVec3 down, contact;
    F32 dist, frac;

    if (!gGoolShadowsReceive || !gCrashNS.inited || !cache || length <= 0.0f)
        return;
    down.x = 0.0f;
    down.y = -1.0f;
    down.z = 0.0f;
    if (!zGoolSweepSphere(start, &down, 0.02f, length, &dist, &contact))
        return;
    frac = (start->y - contact.y) / length; // xShadowSimple measures along its ray, 0-1
    if (frac < 0.0f)
        frac = 0.0f;
    if (frac >= cache->envHeight)
        return; // the scene's own floor is nearer
    cache->envHeight = frac;
    // a flat triangle around the contact (the collision cells' tops are flat)
    cache->poly.vert[0].x = contact.x - 4.0f;
    cache->poly.vert[0].y = contact.y;
    cache->poly.vert[0].z = contact.z - 4.0f;
    cache->poly.vert[1].x = contact.x + 8.0f;
    cache->poly.vert[1].y = contact.y;
    cache->poly.vert[1].z = contact.z - 4.0f;
    cache->poly.vert[2].x = contact.x - 4.0f;
    cache->poly.vert[2].y = contact.y;
    cache->poly.vert[2].z = contact.z + 8.0f;
    cache->poly.norm.x = 0.0f;
    cache->poly.norm.y = 1.0f;
    cache->poly.norm.z = 0.0f;
}

// ----------------------------------------------------------------------------
// Giving: GOOL objects cast projected shadows
// ----------------------------------------------------------------------------

struct zGoolShadowSlot
{
    gool_object* obj;
    xShadowCache cache;
    S32 ready;
    U32 lastUsed;
};

static zGoolShadowSlot sSlots[GOOL_SHADOW_MAX];
static xShadowPoly* sPolys;
static S32 sPolysPerSlot;
static U32 sFrame;
static S32 sNextRefill;

// the caster being drawn into the shadow camera
static xVec3 sCasterOrigin;
static xVec3 sCasterScale;

#define CAST_VERTS 768
static RwIm3DVertex sCastVerts[CAST_VERTS];
static S32 sCastCount;

static void CastFlush()
{
    if (!sCastCount)
        return;
    if (RwIm3DTransform(sCastVerts, sCastCount, NULL, rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA)) {
        RwIm3DRenderPrimitive(rwPRIMTYPETRILIST);
        RwIm3DEnd();
    }
    sCastCount = 0;
}

// Like xShadowModelRender: the caster's shape, relative to its origin and scaled to the
// shadow radius, in front of the shadow camera, in black (the raster is inverted after)
static void CastTri(const cGfxTri* tri, void*)
{
    RwMatrix* shadowMatrix = RwFrameGetMatrix(RwCameraGetFrame(ShadowCamera));
    RwV3d* at = RwMatrixGetAt(shadowMatrix);
    RwV3d* cp = RwMatrixGetPos(shadowMatrix);
    S32 k;

    if (sCastCount + 3 > CAST_VERTS)
        CastFlush();
    for (k = 0; k < 3; k++) {
        xVec3 m;
        RwIm3DVertex* o = &sCastVerts[sCastCount++];
        ToMeters(&tri->v[k], &m);
        RwIm3DVertexSetPos(o, cp->x + at->x * SHADOW_CAM_DEPTH + (m.x - sCasterOrigin.x) * sCasterScale.x,
                           cp->y + at->y * SHADOW_CAM_DEPTH + (m.y - sCasterOrigin.y) * sCasterScale.y,
                           cp->z + at->z * SHADOW_CAM_DEPTH + (m.z - sCasterOrigin.z) * sCasterScale.z);
        RwIm3DVertexSetRGBA(o, 0, 0, 0, 255);
    }
}

static void CastRender(void* model)
{
    F32 right[3], up[3];

    zGoolRender_CameraAxes(right, up, NULL);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
    sCastCount = 0;
    cGfxEmitObject((gool_object*)model, right, up, CastTri, NULL);
    CastFlush();
}

struct BoundContext
{
    xVec3 lo, hi;
    S32 count;
};

static void BoundTri(const cGfxTri* tri, void* data)
{
    BoundContext* bc = (BoundContext*)data;
    S32 k;

    for (k = 0; k < 3; k++) {
        xVec3 m;
        ToMeters(&tri->v[k], &m);
        if (!bc->count && !k) {
            bc->lo = m;
            bc->hi = m;
        }
        if (m.x < bc->lo.x) bc->lo.x = m.x;
        if (m.y < bc->lo.y) bc->lo.y = m.y;
        if (m.z < bc->lo.z) bc->lo.z = m.z;
        if (m.x > bc->hi.x) bc->hi.x = m.x;
        if (m.y > bc->hi.y) bc->hi.y = m.y;
        if (m.z > bc->hi.z) bc->hi.z = m.z;
    }
    bc->count++;
}

static S32 AllocSlots()
{
    S32 i;

    if (sPolys)
        return 1;
    if (SHADOW_CACHE_POLY_MAX <= 0)
        return 0;
    sPolysPerSlot = SHADOW_CACHE_POLY_MAX;
    sPolys = (xShadowPoly*)cPlatformAlloc(sizeof(xShadowPoly) * sPolysPerSlot * GOOL_SHADOW_MAX, 16);
    if (!sPolys)
        return 0;
    for (i = 0; i < GOOL_SHADOW_MAX; i++) {
        cPlatformMemSet(&sSlots[i], 0, sizeof(sSlots[i]));
        sSlots[i].cache.poly = sPolys + i * sPolysPerSlot;
    }
    return 1;
}

static zGoolShadowSlot* SlotFor(gool_object* obj, S32* fresh)
{
    zGoolShadowSlot* oldest = NULL;
    S32 i;

    *fresh = 0;
    for (i = 0; i < GOOL_SHADOW_MAX; i++) {
        if (sSlots[i].obj == obj)
            return &sSlots[i];
    }
    for (i = 0; i < GOOL_SHADOW_MAX; i++) {
        if (sSlots[i].lastUsed != sFrame && (!oldest || sSlots[i].lastUsed < oldest->lastUsed))
            oldest = &sSlots[i];
    }
    if (!oldest)
        return NULL;
    oldest->obj = obj;
    oldest->ready = 0;
    *fresh = 1;
    return oldest;
}

void zGoolShadow_Render()
{
    gool_object* chosen[GOOL_SHADOW_MAX];
    F32 dist2[GOOL_SHADOW_MAX];
    F32 right[3], up[3], cam[3];
    S32 count = 0, i, j, refilled = 0;

    if (!gGoolShadowsCast || !gCrashNS.inited || !ShadowCamera || !AllocSlots())
        return;
    UpdateScale();
    sFrame++;
    zGoolRender_CameraAxes(right, up, cam);

    // the nearest drawn objects
    for (i = 0; i < zGoolRender_DrawnCount(); i++) {
        gool_object* obj = zGoolRender_Drawn(i);
        S32 units[3];
        F32 p[3], d;

        if (!obj || obj->handle.type != GOOL_HANDLE_OBJECT || (obj->status_b & (GOOL_FLAG_INVISIBLE | GOOL_FLAG_2D)))
            continue;
        units[0] = obj->trans.x;
        units[1] = obj->trans.y;
        units[2] = obj->trans.z;
        zGoolUnitsToMeters(units, p);
        d = (p[0] - cam[0]) * (p[0] - cam[0]) + (p[1] - cam[1]) * (p[1] - cam[1]) + (p[2] - cam[2]) * (p[2] - cam[2]);
        if (d > gGoolShadowDistance * gGoolShadowDistance)
            continue;
        if (count < GOOL_SHADOW_MAX) {
            chosen[count] = obj;
            dist2[count++] = d;
            continue;
        }
        for (j = 0; j < GOOL_SHADOW_MAX; j++) {
            if (d < dist2[j]) {
                chosen[j] = obj;
                dist2[j] = d;
                break;
            }
        }
    }

    for (i = 0; i < count; i++) {
        gool_object* obj = chosen[i];
        zGoolShadowSlot* slot;
        BoundContext bc;
        xVec3 center, radius, light, down;
        S32 units[3], fresh;
        F32 p[3], cacheR;

        bc.count = 0;
        cGfxEmitObject(obj, right, up, BoundTri, &bc);
        if (!bc.count)
            continue;
        slot = SlotFor(obj, &fresh);
        if (!slot)
            continue;
        slot->lastUsed = sFrame;

        units[0] = obj->trans.x;
        units[1] = obj->trans.y;
        units[2] = obj->trans.z;
        zGoolUnitsToMeters(units, p);
        center.x = 0.5f * (bc.lo.x + bc.hi.x);
        center.y = 0.5f * (bc.lo.y + bc.hi.y);
        center.z = 0.5f * (bc.lo.z + bc.hi.z);
        radius.x = 0.508f * (bc.hi.x - bc.lo.x) + 0.01f;
        radius.y = 0.508f * (bc.hi.y - bc.lo.y) + 0.01f;
        radius.z = 0.508f * (bc.hi.z - bc.lo.z) + 0.01f;

        // which triangles it falls on: refreshed for new casters, and one other a frame
        if (fresh || !slot->ready || (i == sNextRefill % count && !refilled)) {
            cacheR = radius.x > radius.z ? radius.x : radius.z;
            if (radius.y > cacheR)
                cacheR = radius.y;
            cacheR *= 1.5f;
            sSelf = obj;
            xShadowVertical_FillCache(&slot->cache, &center, cacheR, SHADOW_DEPTH, 0.0871557f, true, true);
            sSelf = NULL;
            slot->ready = 1;
            if (!fresh)
                refilled = 1;
        }

        light.x = p[0];
        light.y = p[1] + 1.0f;
        light.z = p[2];
        down.x = 0.0f;
        down.y = -1.0f;
        down.z = 0.0f;
        xShadowSetLight(&light, &down);

        sCasterOrigin.x = p[0];
        sCasterOrigin.y = p[1];
        sCasterOrigin.z = p[2];
        sCasterScale.x = 0.5f / radius.x;
        sCasterScale.y = 0.5f / radius.y;
        sCasterScale.z = 0.5f / radius.z;
        xShadowCameraUpdate(obj, CastRender, &center, &radius, 0);

        xShadowVertical_DrawCache(&slot->cache, gGoolShadowStrength, 0.0f, 0, NULL, NULL);
        for (j = 0; j < slot->cache.entCount; j++) { // and on entities, as the player's does
            xEnt* ep = slot->cache.ent[j];
            if (xShadowReceiveShadowSetup(ep))
                xShadowReceiveShadow(ep, gGoolShadowStrength, 0, NULL, NULL);
        }
    }
    sNextRefill++;
    for (i = 0; i < GOOL_SHADOW_MAX; i++) { // forget casters that are gone
        if (sSlots[i].lastUsed != sFrame)
            sSlots[i].obj = NULL;
    }
    xRenderStateResetAlphaDiscard();
}

void zGoolShadow_SceneExit()
{
    S32 i;

    cPlatformFree(sPolys); // the scene heap: memory goes with the scene
    sPolys = NULL;
    for (i = 0; i < GOOL_SHADOW_MAX; i++)
        cPlatformMemSet(&sSlots[i], 0, sizeof(sSlots[i]));
}
