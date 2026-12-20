#ifndef ZGOOLSHADOW_H
#define ZGOOLSHADOW_H

// EvilEngine shadows and Crash Bandicoot geometry.
//
// Receiving: EvilEngine's projected shadows (xShadowVertical_FillCache, used for the
// player, NPCs and here for GOOL objects) gather the triangles a shadow can fall on; the
// triangles of the current zone's worlds and of the drawn GOOL objects join them, so
// shadows land on Crash scenery and on GOOL objects. Blob shadows (xShadowSimple) also find
// Crash floors under them (through the scenery's collision).
//
// Giving: each GOOL object near the camera (up to GOOL_SHADOW_MAX) casts a projected shadow
// of its own shape, rendered into EvilEngine's shadow camera like an entity's model, onto
// EvilEngine level geometry, entities, Crash scenery and other GOOL objects.
//
// Crash scenery itself casts no shadows, like EvilEngine's own level geometry: its shading
// is baked into its vertex colors.

#include "types.h"

struct xShadowCache;
struct xShadowSimpleCache;
struct xVec3;

#define GOOL_SHADOW_MAX 4

extern S32 gGoolShadowsCast;    // GOOL objects cast shadows (default 1)
extern S32 gGoolShadowsReceive; // Crash geometry receives shadows (default 1)
extern F32 gGoolShadowStrength; // 0-1 (default 0.3, like entities)
extern F32 gGoolShadowDistance; // meters from the camera within which objects cast (default 30)

// Hooks (under CRASH_SUPPORT)
void zGoolShadowFillCache(xShadowCache* cache, F32 minNormY);       // xShadowVertical_FillCache
void zGoolShadowSimpleRay(xShadowSimpleCache* cache, const xVec3* start, F32 length); // xShadowSimple_SceneCollide
void zGoolShadow_Render();     // zSceneRender, after xShadowManager_Render
void zGoolShadow_SceneExit();

#endif
