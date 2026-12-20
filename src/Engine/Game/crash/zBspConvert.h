#ifndef ZBSPCONVERT_H
#define ZBSPCONVERT_H

// RenderWare world (BSP) streams, turned into what a JSP is made of: a clump of world
// geometry (one atomic per material, as JSP clumps are laid out) and the triangles for a
// collision tree. zBspJsp loads BSP assets with these the way JSP assets are loaded.
//
// The world's sectors are read from the binary stream itself (World 0x0B, Plane Section
// 0x0A, Atomic Section 0x09, Material List 0x08), so a BSP from any RenderWare 3 version or
// platform that keeps its sectors in the generic (non-native) layout converts; sectors in a
// platform's native layout can't be. The clump comes out as a little-endian stream stamped
// with the given library ID, in the generic layout RpClumpStreamRead reads on any platform.
// No RenderWare calls are made here.

#include "types.h"

struct zBspGeom
{
    U32 numVerts;
    U32 numTris;
    F32 firstVert[3]; // to find the geometry again once the clump is read
    U32 matIndex;     // in the world's material list (what surfaces are looked up by)
    S16 sortOrder;    // 2 for translucent materials (drawn after the opaque ones)
    U32 triStart;     // its first triangle in zBspConv::triVerts
};

struct zBspConv
{
    U8* clump; // the clump stream
    U32 clumpSize;
    S32 numGeoms;
    zBspGeom* geoms;
    S32 numTris;
    F32* triVerts; // 9 per triangle, by geometry, in each geometry's triangle order
};

struct zBspCollTree
{
    S32 numBranches;
    U32* branchInfo;   // per branch: left info, right info (RpCollision-style packing)
    F32* branchValue;  // per branch: left value, right value
    S32* triOrder;     // the triangles in leaf order
    U8* triMore;       // 1: another triangle of the same leaf follows
};

// The allocator, supplied by the user of this module
void* zBspAlloc(U32 size);
void zBspFree(void* p);

// FALSE (with a reason in err) when the stream isn't a world this can convert
S32 zBspConvert(const void* data, U32 size, U32 libraryID, zBspConv* out, char* err, U32 errSize);
void zBspConvertFree(zBspConv* conv);

// A bounding volume tree over the triangles for xClumpColl (leaves of a few triangles,
// at most 30 levels deep)
S32 zBspBuildCollTree(const zBspConv* conv, zBspCollTree* out);
void zBspCollTreeFree(zBspCollTree* tree);

#endif
