#ifndef CGFX_H
#define CGFX_H

// Crash Bandicoot graphics, decoded for a modern renderer (c1 gfx.c, pc/gfx/soft.c and
// pc/gfx/tex.c without the PS1 projection).
//
// This part is platform independent: it turns world geometry (WGEO), object models
// (SVTX/CVTX frames with TGEO geometry) and sprites into triangles in Crash world space,
// and texture regions of texture pages (TPAG) into RGBA pixels. zGoolRender feeds both
// to RenderWare.
//
// Crash world space: right-handed, Y up, in "world units" (GOOL fixed point >> 8;
// zGoolUnitsPerMeterScaled() / 256 units to the meter). Vertex colors are the PS1's: textured
// polygons show texel * color / 128, untextured ones the color itself.

#include "crash/cTypes.h"

struct gool_object;

// colinfo (first word of every texinfo): color and texture flags
#define CRASH_COLINFO_R(c)          ((c) & 0xFF)
#define CRASH_COLINFO_G(c)          (((c) >> 8) & 0xFF)
#define CRASH_COLINFO_B(c)          (((c) >> 16) & 0xFF)
#define CRASH_COLINFO_CLUT_X(c)     (((c) >> 24) & 0xF)
#define CRASH_COLINFO_NO_CULL(c)    (((c) >> 28) & 1)
#define CRASH_COLINFO_SEMI_TRANS(c) (((c) >> 29) & 3) // 0 average, 1 add, 2 subtract, 3 opaque
#define CRASH_COLINFO_TEXTURED(c)   (((c) >> 31) & 1)

// rgninfo: where a texture is in its page
#define CRASH_RGNINFO_OFFS_Y(r)     ((r) & 0x1F)
#define CRASH_RGNINFO_CLUT_Y(r)     (((r) >> 6) & 0x7F)
#define CRASH_RGNINFO_OFFS_X(r)     (((r) >> 13) & 0x1F)
#define CRASH_RGNINFO_SEGMENT(r)    (((r) >> 18) & 3)
#define CRASH_RGNINFO_COLOR_MODE(r) (((r) >> 20) & 3) // 0 4-bit CLUT, 1 8-bit CLUT, 2 15-bit direct
#define CRASH_RGNINFO_UV_IDX(r)     (((r) >> 22) & 0x3FF)

#define CRASH_BLEND_AVERAGE  0
#define CRASH_BLEND_ADD      1
#define CRASH_BLEND_SUBTRACT 2
#define CRASH_BLEND_OPAQUE   3

// A texture region: one texture (a block of a texture page with a palette)
struct cGfxRegion
{
    S32 x, y;     // in pixels of the page at its color mode
    S32 w, h;     // 4 to 64
    F32 uv[4][2]; // corner texture coordinates (0-1 over the region) for vertices a, b, c (d)
};

void cGfxRegionGet(U32 rgninfo, cGfxRegion* region);

// Decode a region of a texture page to w * h RGBA pixels (bytes R, G, B, A; rows of
// stride bytes). Alpha follows c1: 0 for transparent black, 0x7F for semi-transparent
// texels of blended polygons, 0xFF otherwise.
void cGfxRegionDecode(const U8* page, U32 colinfo, U32 rgninfo, U8* out, S32 stride);

struct cGfxVertex
{
    F32 x, y, z;
    U8 r, g, b, a;
    F32 u, v;
};

struct cGfxTri
{
    cGfxVertex v[3];
    const U8* page; // texture page, NULL for untextured polygons
    U32 colinfo;
    U32 rgninfo;
    S32 blend;      // CRASH_BLEND_*
    S32 backdrop;   // positions are relative to the camera (sky)
};

typedef void (*cGfxTriFunc)(const cGfxTri* tri, void* context);

// World geometry of a WGEO entry. animCounter animates textures (c1 frames elapsed).
S32 cGfxEmitWorld(cEntry* wgeo, U32 animCounter, cGfxTriFunc func, void* context);
// The same, for some of its polygons: CGFX_POLYS_ALL, or only those whose texture doesn't
// animate (CGFX_POLYS_STATIC: the same every frame), or only those whose does
#define CGFX_POLYS_ALL 0
#define CGFX_POLYS_STATIC 1
#define CGFX_POLYS_ANIMATED 2
S32 cGfxEmitWorldPolys(cEntry* wgeo, U32 animCounter, S32 which, cGfxTriFunc func, void* context);
// Whether a world is a backdrop (a sky, drawn around the camera)
S32 cGfxWorldIsBackdrop(cEntry* wgeo);

// Every texture a world (WGEO, every frame of its animated textures included) or a model
// (TGEO) can draw with: page, colinfo, rgninfo, as cGfxTri gives them. Returns the count.
typedef void (*cGfxTexFunc)(const U8* page, U32 colinfo, U32 rgninfo, void* context);
S32 cGfxForEachTexture(cEntry* en, cGfxTexFunc func, void* context);

// The worlds of a zone (its header's world list)
S32 cGfxEmitZone(cEntry* zone, U32 animCounter, cGfxTriFunc func, void* context);

// An object's current animation frame: vertex models, and sprites, which face the
// camera (right and up are the camera's axes in Crash world space). Returns the number
// of triangles; 0 for objects with nothing to draw in 3D (2D/HUD objects, text).
S32 cGfxEmitObject(gool_object* obj, const F32* camRight, const F32* camUp, cGfxTriFunc func, void* context);

#endif
