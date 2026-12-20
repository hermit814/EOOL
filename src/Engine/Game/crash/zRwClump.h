#ifndef ZRWCLUMP_H
#define ZRWCLUMP_H

// RenderWare clump (DFF) streams from RenderWare 3.0 to 3.4, rewritten for the GameCube's
// RenderWare 3.7.0.2, which reads only 3.5.0.0 and newer: every chunk stamped with this
// library's version and laid out the way it lays it out. What changed across 3.x is
// converted: the clump and atomic structs, geometries inside atomics (before geometry
// lists), surface properties moving from the geometry to its materials, light cone angles,
// the older skin layout. Generic geometry is rewritten whole; the GameCube's native geometry
// is carried over as it is (another platform's native geometry can't be read here). Plugin
// data the engine doesn't know is carried over, restamped. Clumps already in range are left
// alone. The layouts follow librw (MIT: clump.cpp, geometry.cpp, skin.cpp, light.cpp).

#include "types.h"

// The allocator, supplied by its user (zRwCompat)
void* zRwAlloc(U32 size);
void zRwFree(void* p);

#define ZRWCLUMP_OLDEST_READ 0x35000 // the oldest version this RenderWare reads

#define ZRWCLUMP_UNCHANGED 0 // read it as it is
#define ZRWCLUMP_CONVERTED 1
#define ZRWCLUMP_FAILED -1

S32 zRwClump_Convert(const void* data, U32 size, U32 libraryID, U8** out, U32* outSize, char* err, U32 errSize);

// Any stream (a texture dictionary...) with only its chunk headers restamped: for chunks whose
// contents didn't change. Containers are walked; other chunks' contents are copied as they are.
S32 zRwClump_Restamp(const void* data, U32 size, U32 libraryID, U8** out, U32* outSize);

// Whether any chunk in the stream is stamped with a version this RenderWare can't read
S32 zRwClump_NeedsConversion(const void* data, U32 size, U32 libraryID);

// The library version of a chunk's library ID (e.g. 0x37002)
U32 zRwClump_LibraryVersion(U32 libraryID);

#endif
