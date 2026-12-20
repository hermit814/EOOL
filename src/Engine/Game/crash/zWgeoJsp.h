#ifndef ZWGEOJSP_H
#define ZWGEOJSP_H

// WGEO assets (Crash world geometry, zCrashAssets) loaded the way JSP assets are. When the
// scene's environment loads its JSPs (xEnvLoadJSPList), each WGEO asset is made into a JSP
// (zJspBuild: a clump with one atomic per texture, a collision tree, node info) and goes in
// the scene's JSP list beside the JSPs, under its own asset ID. So it draws, sorts, collides
// (players, NPCs, the camera, GOOL objects), and answers the same events as a JSP:
//
//   - On, Off, JSPVisibilityIncrement and JSPVisibilityDecrement sent to the Env with the
//     WGEO asset as the parameter widget show and hide it (zEnvEventCB);
//   - JSP Extra Data naming a WGEO asset ties a group to its visibility.
//
// Texture pages come from the scene's TPAG assets; a polygon whose page isn't loaded is
// drawn untextured. Vertex colors are the PS1's (textured polygons show texel * color / 128).
// Both sides of every polygon are drawn, as the PS1 drew most of them; blended polygons sort
// after the opaque ones (additive and subtractive blending draw as averages), and animated
// textures keep their first frame. Backdrop polygons (skies drawn around the camera) are left
// out. Positions go through zGoolUnitsToMeters, so worlds line up with GOOL objects.
//
// The JSPs are made per scene and freed when it ends (zWgeoJsp_SceneExit).

#include "types.h"

struct xJSPHeader;

// Makes a JSP of every WGEO asset loaded (once per scene). Returns how many there are.
S32 zWgeoJsp_Prepare();
// The ones made: the i-th JSP, and the WGEO asset it was made from
xJSPHeader* zWgeoJsp_Get(S32 i, U32* assetID);
S32 zWgeoJsp_Count();

// An event's parameter widget, for the Env: a WGEO asset's data becomes its JSP. Anything
// else comes back unchanged.
void* zWgeoJsp_Widget(void* widget, U32 widgetID);

void zWgeoJsp_SceneExit();

#endif
