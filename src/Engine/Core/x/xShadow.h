#ifndef XSHADOW_H
#define XSHADOW_H

#include "xMath2.h"
#include "xMath3.h"

#include <rwcore.h>
#include <rpworld.h>

struct xEnt;
struct xModelInstance;

#define SHADOW_CACHE_ENT_MAX 16 // GUESSED NAME
#if IN_JUL19
#define SHADOW_CACHE_POLY_MAX 256
#endif

struct xShadowPoly
{
#if IN_JUL19
    xVec3 vert[3];
    xVec3 norm;
#else
    xVec4 vert[3];
#endif
#if RAT || ROTU
    F32 depth;
    F32 pad[3];
#endif
};

struct xShadowCache
{
    xVec3 pos;
#if RAT || ROTU
    xVec2 radius;
#else
    F32 radius;
#endif
    S32 entCount;
    S32 polyCount;
    F32 polyRayDepth[5];
    U16 castOnEnt;
    U16 castOnPoly;
#if RAT || ROTU
    F32 minDepth;
    F32 maxDepth;
    U32 pad[3];
#elif !IN_JUL19
    U32 pad;
#endif
    xEnt* ent[SHADOW_CACHE_ENT_MAX];
#if IN_JUL19
    xShadowPoly poly[SHADOW_CACHE_POLY_MAX];
#else
    xShadowPoly* poly;
#endif
};

extern RwCamera* ShadowCamera;
#if !IN_JUL19
extern S32 SHADOW_CACHE_POLY_MAX;
#endif
#if RAT || ROTU
extern xVec3 gShadowObjectRadius;
#else
extern F32 gShadowObjectRadius;
#endif

void xShadowInit();
void xShadowExit(); // UNUSED
#if IN_JUL19
void xShadowManager_Init(S32 numEnts);
#elif IN_SEP12 || IN_SEP13
void xShadowManager_Init(S32 numEnts, S32 maxPolys);
#else
void xShadowManager_Init(S32 numEnts, S32 maxPolys, S32 maxCaches);
#endif
void xShadowManager_Reset(); // UNUSED
void xShadowManager_Add(xEnt* ent);
void xShadowManager_Remove(xEnt* ent); // UNUSED
void xShadowManager_PreRender();
void xShadowManager_Render();
void xShadowSetWorld(RpWorld* world);
void xShadowSetLight(xVec3* target_pos, xVec3* in_vec, F32 = 1.0f);
S32 xShadowCameraCreate();
void xShadowCameraUpdatePreRendered(void* model, void (*renderCB)(void*), xVec3* center, xVec3* radius, S32 preRenderedSlot, S32 shadowMode);
#if RAT || ROTU
void xShadowCameraUpdate(void* model, void (*renderCB)(void*), xVec3* center, xVec3* radius, S32 shadowMode);
#else
void xShadowCameraUpdate(void* model, void (*renderCB)(void*), xVec3* center, F32 radius, S32 shadowMode);
#endif
void xShadowCameraUpdate(xModelInstance* modelInst, RwV3d*, xVec3*, RwRGBA bgcolor); // UNUSED
void xShadowCameraFlushPreRendered(void* model, void (*renderCB)(void*), xVec3* center, xVec3* radius, S32 preRenderedSlot, S32 shadowMode);
U32 xShadowEntIsOutsideFrustum(xEnt* ent); // UNUSED
U32 xShadowReceiveShadowSetup(xEnt* ent);
void xShadowReceiveShadow(xEnt* ent, F32 shadowFactor, S32 shadowMode, RwMatrix* shadowMat, RwRaster* shadowRast);
void xShadowDebug();
void xShadow_ListAdd(xEnt* ent);
void xShadowCameraDestroy(); // UNUSED
RwRaster* xShadowCameraGetRaster(); // UNUSED
void xShadowCameraSetRaster(RwRaster* raster); // UNUSED
void GameCubeCameraTextureFlush(RwRaster* raster, S32 boxFilter);
RwRaster* ShadowRasterRender(RwRaster* shadowRaster, RwV2d* vx);
RwRaster* ShadowRasterRender(RwRaster* shadowRaster, RwV2d* vx, RwBlendFunction src, RwBlendFunction dest); // UNUSED
void GCSaveFrameBuffer();
void GCRestoreFrameBuffer();
void xShadowVertical_FillCache(xShadowCache* cache, xVec3* pos, xVec2& radius, xBox& worldBox, F32 depth, F32 minNormY, bool castOnJSP, bool castOnEnts); // UNUSED
#if RAT || ROTU
void xShadowVertical_FillCache(xShadowCache* cache, xVec3* pos, F32 r, F32 depth, F32 minNormY, bool castOnJSP, bool castOnEnts);
#else
void xShadowVertical_FillCache(xShadowCache* cache, xVec3* pos, F32 r, F32 depth, F32 minNormY);
#endif
void xShadowVertical_DrawCache(xShadowCache* cache, F32 shadowFactor, F32 fadeDist, S32 shadowMode, RwMatrix* shadowMat, RwRaster* shadowRast);
void xShadowModelFileRender(RpAtomic* model, RwMatrix* animMat);

#endif
