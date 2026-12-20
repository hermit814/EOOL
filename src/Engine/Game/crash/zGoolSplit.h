#ifndef ZGOOLSPLIT_H
#define ZGOOLSPLIT_H

// Horizontal split screen for Crash Bandicoot's player.
//
// When the loaded Crash level holds the player's GOOL executable (WillC), the screen splits
// in two: the top half is EvilEngine's own camera, and the bottom half follows the WillC
// object with a camera of its own. That camera is turned with the C stick of the GameCube
// controller that plays Crash (port 4, see sGoolPadPorts in zGoolObject.cpp), the way
// EvilEngine's player turns theirs: left and right orbit around Crash, up and down raise
// and lower the camera, which settles back when the stick is let go.
//
// The scene is drawn once per half; the HUD and other 2D overlays are drawn once over the
// whole screen.

#include "types.h"

struct RwCamera;

extern S32 gGoolSplitScreen;      // 1: split when WillC is in the level (default), 0: never
extern S32 gGoolSplitPadPort;     // GameCube port whose C stick turns the camera (default 3 = port 4)
extern S32 gGoolSplitInvertX;     // 1 flips the stick's left/right
extern S32 gGoolSplitInvertY;     // 1 flips the stick's up/down
extern F32 gGoolSplitDistance;    // camera distance, in Crash heights (default 3.5)

// Whether the screen is split this frame
S32 zGoolSplit_Active();

// Draws the scene's 3D part (render3D) once in each half; called by zSceneRender with the
// main camera between begin and end update, and returns the same way.
void zGoolSplit_Render(void (*render3D)());

// RwCameraBeginUpdateWrapper (iCamera.cpp): keeps a half's viewport when anything restarts
// the main camera's update while that half is drawn (shadows, flares, camera textures).
void zGoolSplit_CameraBegun(RwCamera* camera);

void zGoolSplit_SceneExit();

#endif
