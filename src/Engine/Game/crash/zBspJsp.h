#ifndef ZBSPJSP_H
#define ZBSPJSP_H

// BSP assets (RenderWare worlds) loaded the way JSP assets are: each is converted, when it
// loads (zBspConvert), into a JSP (a clump with one atomic per material, a collision tree,
// node info) through xJSP_MultiStreamRead, and xEnvLoadJSPList puts it in the scene's JSP
// list beside the JSPs. So it draws, sorts by material, collides (players, NPCs, the camera,
// GOOL objects), lights and turns on and off with JSP events like any JSP. Surfaces are
// looked up the way a JSP's are: by the asset ID with the world material's index.
//
// A BSP whose sectors are in a platform's native layout isn't converted (a message says
// so) and is left out of the scene.

#include "types.h"

struct xJSPHeader;

void* zBspJsp_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize);
void zBspJsp_Unload(void* userdata, U32 assetid);

// The asset's JSP, or NULL (from what the read returned)
xJSPHeader* zBspJsp_Get(void* assetData);

#endif
