#ifndef ZGOOLRENDER_H
#define ZGOOLRENDER_H

#include "types.h"

// Draws the loaded Crash level in the EvilEngine scene with RenderWare immediate mode:
// the scene's Crash environments' worlds (zCrashEnv; without any, the current zone's world
// geometry) and every GOOL object that drew itself during the
// last GOOL frame (vertex-animated models and camera-facing sprites). Textures are
// decoded from the level's texture pages on first use and cached until the scene ends.
//
// Positions go through zGoolUnitsToMeters, so the level appears at gGoolWorldOrigin.

struct gool_object;

extern S32 gGoolRenderWorld;   // draw zone geometry (default 1)
extern S32 gGoolRenderObjects; // draw GOOL objects (default 1)

void zGoolRender_Init();       // installs the GOOL draw hook
void zGoolRender_BeginStep();  // before each GOOL frame: start a new draw list
void zGoolRender_SceneRender(); // zSceneRenderPreFX, after the environment
void zGoolRender_SceneExit();  // frees the textures and world meshes

// Makes a world's mesh now and keeps it until the scene ends (a Crash environment's worlds, so
// none is made while the game runs). Returns its triangles (0: a sky, or it couldn't be made).
struct cEntry;
S32 zGoolRender_PrepareWorld(cEntry* wgeo);

// Makes every texture the loaded worlds (WGEO) and models (TGEO) use now, so none is made
// while the game runs (a zone coming into view, an object spawning)
void zGoolRender_PrepareTextures();

// Every triangle (meters) of the loaded worlds whose box meets lo-hi (zGoolShadow's receivers)
typedef void (*zGoolWorldTriFunc)(const F32* p0, const F32* p1, const F32* p2, void* context);
void zGoolRender_ForEachWorldTri(const F32* lo, const F32* hi, zGoolWorldTriFunc func, void* context);

// Smooth motion: GOOL runs at the PS1's 30 Hz while EvilEngine draws at 60, so while the
// scene is drawn (and EvilEngine entities follow their GOOL objects) every object is placed
// part way (t, 0-1) between its last two GOOL frames, then put back.
extern S32 gGoolSmoothMotion; // default 1
void zGoolRender_InterpBegin(F32 t);
void zGoolRender_InterpEnd();
// Where obj is shown at t (its smoothed position, and its turn about the vertical in c1
// angle units, 0x1000 a turn; yaw may be NULL), without moving it
struct cVec;
void zGoolRender_SmoothPose(gool_object* obj, F32 t, cVec* out, S32* yaw);

// For shadows (zGoolShadow): the objects GOOL drew in its last frame, and the main
// camera's screen axes (sprites face them)
S32 zGoolRender_DrawnCount();
gool_object* zGoolRender_Drawn(S32 i);
void zGoolRender_CameraAxes(F32* right, F32* up, F32* pos);

#endif
