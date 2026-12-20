#ifndef ZMODELVIEW_H
#define ZMODELVIEW_H

// A built-in clmpview: an in-game viewer for the MODL assets in the open HIP/HOP files,
// modeled on RenderWare's clmpview sample (rotate a clump with the stick, zoom, reset, and
// its statistics on screen).
//
// It picks three kinds of asset, each by its ID the same way; Y cycles the mode
// MODL (model) -> LKIT (light kit) -> ANIM (animation, also SKA and ANM assets) -> DEBUG
// (the debug display menu, zDebugView). The light kit lights the model and
// the animation plays on it (looping), and both carry over to the next model loaded.
//
// On the active controller (every press acts once; nothing repeats while held):
//   Z + Start        open / close the viewer (the game ignores that controller while it's open)
//   Y                next mode: MODL, LKIT, ANIM, DEBUG
// In the DEBUG mode (wireframe, bounding volumes, vertex normals, skeleton, frame axes,
// statistics, highlight material, full-bright lighting, textures off, show in gameplay):
//   D-pad up/down    pick a display
//   A, left/right    turn it on / off (left/right on the highlight picks the material)
// In the asset modes:
//   D-pad up/down    change the selected digit of the mode's asset ID
//   D-pad left/right select a digit (column)
//   L / R            the previous / next asset ID of the mode's type in the open HIP/HOP files
//   A                find that asset in the open HIP/HOP files and load / apply / play it
//   B                remove the mode's asset (unload the model, back to the scene's lighting,
//                    stop the animation)
// In every mode:
//   left stick       rotate the model
//   C-stick up/down  zoom in / out
//   X                reset the view
//   Z (alone)        show / hide the text (on release, so Z + Start and Z + L / R don't)
// Before A, the asset's name (when the files carry names) and whether an asset of the mode's
// type with that ID is open are shown under the ID.

#include "types.h"

extern S32 gModelViewEnabled; // 0 turns the viewer off entirely (default 1)

// Hooks
void zModelView_PadUpdate(F32 dt); // xPadUpdateAllPads, after every pad is read
void zModelView_Render();          // the end of zSceneRender (also draws the gameplay debug displays)
S32 zModelView_IsOpen();

#endif
