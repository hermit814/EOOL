#ifndef ZJSPBUILD_H
#define ZJSPBUILD_H

// What a JSP is made of, built from triangles: a clump of geometry (one atomic per material,
// as JSP clumps are laid out) and a bounding volume tree over the triangles for xClumpColl.
// zWgeoJsp turns Crash world geometry into JSPs with these.
//
// The clump comes out as a little-endian RenderWare stream stamped with the given library ID,
// in the generic (non-native) layout RpClumpStreamRead reads on any platform: positions,
// prelit colors and one set of texture coordinates, no normals (prelit, unlit, like the
// PS1's worlds), and materials without textures (the caller gives them theirs once the clump
// is read). No RenderWare calls are made here.

#include "types.h"

struct zJspTri
{
    F32 pos[3][3];
    F32 uv[3][2];
    U8 rgba[3][4];
};

// A material: its triangles become one geometry (more past 21845 triangles)
struct zJspMat
{
    const zJspTri* tris;
    U32 numTris;
    S16 sortOrder;  // JSP node sort order: 2 draws after the opaque ones (blended)
    U16 nodeFlags;  // JSP node flags (0x4: both sides)
};

struct zJspGeom
{
    U32 numVerts;
    U32 numTris;
    F32 firstVert[3]; // to find the geometry again once the clump is read
    U32 matIndex;     // its material, in the list given
    S16 sortOrder;
    U16 nodeFlags;
    U32 triStart;     // its first triangle in zJspMesh::triVerts
};

struct zJspMesh
{
    U8* clump; // the clump stream
    U32 clumpSize;
    S32 numGeoms;
    zJspGeom* geoms;
    S32 numTris;
    F32* triVerts; // 9 per triangle, by geometry, in each geometry's triangle order
};

struct zJspCollTree
{
    S32 numBranches;
    U32* branchInfo;  // per branch: left info, right info (RpCollision-style packing)
    F32* branchValue; // per branch: left value, right value
    S32* triOrder;    // the triangles in leaf order
    U8* triMore;      // 1: another triangle of the same leaf follows
};

// The allocator, supplied by the user of this module
void* zJspAlloc(U32 size);
void zJspFree(void* p);

// FALSE when there's nothing to build or no memory
S32 zJspBuildMesh(const zJspMat* mats, S32 numMats, U32 libraryID, zJspMesh* out);
void zJspMeshFree(zJspMesh* mesh);

// Leaves of a few triangles, at most 30 levels deep
S32 zJspBuildCollTree(const zJspMesh* mesh, zJspCollTree* out);
void zJspCollTreeFree(zJspCollTree* tree);

#endif
