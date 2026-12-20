#ifndef ZDEBUGVIEW_H
#define ZDEBUGVIEW_H

// Debug displays for models, written for this engine: wireframe, bounding volumes, vertex
// normals, skeleton, frame axes, statistics, a highlighted material, full-bright lighting and
// untextured drawing. Each is a separate option. They show on the clump viewer's model
// (zModelView), whose Y menu toggles them, and, with the gameplay option on, on every model
// the game draws.

#include "types.h"

struct xModelInstance;

enum
{
    DV_WIREFRAME = 0x1,
    DV_BOUNDS = 0x2,
    DV_NORMALS = 0x4,
    DV_SKELETON = 0x8,
    DV_AXES = 0x10,
    DV_STATS = 0x20,
    DV_HIGHLIGHT = 0x40,
    DV_FULLBRIGHT = 0x80,
    DV_NOTEXTURES = 0x100,
    DV_GAMEPLAY = 0x200 // in normal gameplay too, on every model drawn
};

extern U32 gDebugViewFlags;
extern S32 gDebugViewMaterial; // the highlighted material (counting through the viewer model)

struct zDebugViewStats
{
    S32 models;
    S32 atomics;
    S32 vertices;
    S32 triangles;
    S32 materials;
    S32 bones;
};

// The clump viewer's model while it's open (NULL when it's closed)
void zDebugView_SetViewerModel(xModelInstance* model);

// Hooks: xModelRenderSingle, around iModelRender
void zDebugView_ModelPreRender(xModelInstance* model);
void zDebugView_ModelPostRender(xModelInstance* model);

// The line displays for a model chain (the viewer's)
void zDebugView_DrawChain(xModelInstance* model);

// The line displays for every model drawn this frame (gameplay), then forgets them
void zDebugView_DrawGameplay();

// Counts for a model chain, or (NULL) for the models drawn in gameplay last frame
void zDebugView_GetStats(xModelInstance* model, zDebugViewStats* stats);

// The number of materials in a model chain
S32 zDebugView_MaterialCount(xModelInstance* model);

#endif
