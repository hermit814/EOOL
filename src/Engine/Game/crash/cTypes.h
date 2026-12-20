#ifndef CTYPES_H
#define CTYPES_H

// Crash Bandicoot (PS1) data and GOOL support for EvilEngine.
//
// Ported from the C1 decompilation (c1/src/common.h, geom.h, ns.h, formats/*.h).
// The original code assumed a little-endian host with 32-bit pointers. The GameCube is
// big-endian with 32-bit pointers, so every structure here keeps the original layout
// (GOOL bytecode addresses object fields by word index), and the loader (cNS.cpp)
// byte-swaps the PS1 data into host order when it pages it in.
//
// Only C++98 features that MWCC (GC/2.6, cpp_extensions on) accepts are used:
// no designated initializers, no flexible array members, no typedef-name struct
// embedding. Anonymous structs inside unions are used, as elsewhere in the tree
// (zAssetTypes.h).

#include "types.h"

// ----------------------------------------------------------------------------
// Host byte order
// ----------------------------------------------------------------------------

// CRASH_HOST_BIG_ENDIAN: 1 when the host must byte-swap PS1 (little-endian) data.
#ifndef CRASH_HOST_BIG_ENDIAN
#if defined(__MWERKS__) || defined(__BIG_ENDIAN__) || defined(__PPC__) || defined(__ppc__) || defined(_BIG_ENDIAN)
#define CRASH_HOST_BIG_ENDIAN 1
#else
#define CRASH_HOST_BIG_ENDIAN 0
#endif
#endif

inline U16 cSwap16(U16 v)
{
    return (U16)((v >> 8) | (v << 8));
}

inline U32 cSwap32(U32 v)
{
    return (v >> 24) | ((v >> 8) & 0xFF00) | ((v << 8) & 0xFF0000) | (v << 24);
}

// Little-endian (PS1 file order) to host order
#if CRASH_HOST_BIG_ENDIAN
#define cLE16(v) cSwap16((U16)(v))
#define cLE32(v) cSwap32((U32)(v))
#else
#define cLE16(v) ((U16)(v))
#define cLE32(v) ((U32)(v))
#endif

// ----------------------------------------------------------------------------
// Result codes (c1 common.h)
// ----------------------------------------------------------------------------

#define CRASH_SUCCESS                   -255
#define CRASH_ERROR_ALLOC_FAILED        -254
#define CRASH_ERROR_COLLISION_OVERRIDE  -28
#define CRASH_ERROR_INVALID_STATE       -27
#define CRASH_ERROR_INVALID_STATERETURN -26
#define CRASH_ERROR_INVALID_RETURN      -25
#define CRASH_ERROR_NO_NEIGHBORS_FOUND  -23
#define CRASH_ERROR_OBJECT_POOL_FULL    -22
#define CRASH_ERROR_INVALID_MAGIC       -18
#define CRASH_ERROR_READ_FAILED         -16
#define CRASH_ERROR_MALLOC_FAILED       -15
#define CRASH_ERROR                     -14
#define CRASH_ERROR_NO_FREE_PAGES       -12
#define CRASH_ERROR_INVALID_REF         -10

// A pointer or value that holds an error code: -254 .. -1
#define CRASH_ISERRORCODE(v)   ((S32)(v) < 0 && (S32)(v) > CRASH_SUCCESS)
#define CRASH_ISSUCCESSCODE(v) ((S32)(v) <= CRASH_SUCCESS)
#define CRASH_ISCODE(v)        ((S32)(v) < 0 && (S32)(v) >= -255)

#define CRASH_ABS(a)        ((a) < 0 ? -(a) : (a))
#define CRASH_MIN(a, b)     ((a) < (b) ? (a) : (b))
#define CRASH_MAX(a, b)     ((a) > (b) ? (a) : (b))
#define CRASH_LIMIT(v, a, b) CRASH_MAX(CRASH_MIN(v, b), a)
#define CRASH_ANGLE12(c)    ((c) & 0xFFF)

// ----------------------------------------------------------------------------
// Geometry (c1 geom.h). Fixed point throughout: positions are 24.8 (zone units << 8),
// angles are 12-bit (0x1000 = 360 degrees), scales are 20.12 (0x1000 = 1.0).
// ----------------------------------------------------------------------------

struct cVec
{
    S32 x, y, z;
};

// Note the component order: y, x, z (c1 ang). GOOL code depends on it.
struct cAng
{
    S32 y, x, z;
};

struct cAng2
{
    S32 x, y;
};

struct cAng16
{
    S16 y, x, z;
};

struct cBound
{
    cVec p1;
    cVec p2;
};

struct cRgb16
{
    U16 r, g, b;
};

struct cRgb8
{
    U8 r, g, b;
};

// 3x3 rotation matrix, 12-bit fraction. Stored as S32 (c1 used S16) so scales above
// 8.0 can't overflow on the GameCube.
struct cMat
{
    S32 m[3][3];
};

// ----------------------------------------------------------------------------
// NS: entries, pages and the NSD (c1 ns.h)
// ----------------------------------------------------------------------------

typedef U32 eid_t;
typedef U32 pgid_t;
typedef U32 lid_t;

#define CRASH_EID_NONE 0x6396347F

#define CRASH_MAGIC_ENTRY        0x100FFFF
#define CRASH_MAGIC_PAGE         0x1234
#define CRASH_MAGIC_COMPRESSED   0x1235
#define CRASH_PAGE_SIZE          0x10000
#define CRASH_SECTOR_SIZE        0x800
#define CRASH_NSD_EXEC_COUNT     64
#define CRASH_NSD_COMPRESSED_MAX 64
#define CRASH_NSD_PTB_COUNT      256

// Entry types
enum cEntryType
{
    eCrashEntry_None = 0,
    eCrashEntry_SVTX = 1,  // animated vertices (model frames)
    eCrashEntry_TGEO = 2,  // model geometry
    eCrashEntry_WGEO = 3,  // world geometry
    eCrashEntry_SLST = 4,  // sort lists
    eCrashEntry_TPAG = 5,  // texture page
    eCrashEntry_LDAT = 6,  // level data
    eCrashEntry_ZDAT = 7,  // zone data
    eCrashEntry_GOOL = 11, // GOOL executable
    eCrashEntry_ADIO = 12, // audio
    eCrashEntry_MIDI = 13, // music
    eCrashEntry_INST = 14, // instruments
    eCrashEntry_IMAG = 15, // images
    eCrashEntry_LINK = 16,
    eCrashEntry_MDAT = 17, // map data
    eCrashEntry_IPAL = 18,
    eCrashEntry_PBAK = 19, // demo playback
    eCrashEntry_CVTX = 20, // colored animated vertices
    eCrashEntry_Count = 21
};

struct cEntry
{
    U32 magic;
    eid_t eid;
    S32 type;
    S32 item_count;
    // item_count + 1 offsets, relative to the entry in the file, absolute pointers once paged in
    union
    {
        U32 item_offsets[1];
        U8* items[1];
    };
};

#define CRASH_ITEM(en, i) ((en)->items[(i)])

struct cPage
{
    U16 magic;
    U16 type; // 0 = entries, 1 = texture, 3/4 = audio
    pgid_t pgid;
    U32 entry_count;
    U32 checksum;
    union
    {
        U32 entry_offsets[1];
        cEntry* entries[1];
    };
};

struct cPageCompressed
{
    U16 magic;
    U16 pad;
    U32 length;
    U32 skip;
    // U8 data[]
};

struct cTPage
{
    U16 magic;
    U16 type;
    eid_t eid;
    U32 entry_type;
    U32 checksum;
};

// Page table entry. pgid/value is odd while the page is not loaded, and a pointer to the
// entry (or texture page) once it is.
struct cNSPte
{
    union
    {
        pgid_t pgid;
        cEntry* entry;
        U32 value;
    };
    eid_t eid;
};

#define CRASH_LDAT_MAGIC 1
#define CRASH_LDAT_IMAGE_SIZE 0xF5F8

struct cNSLdat
{
    U32 magic;
    lid_t lid;
    eid_t zone_spawn;
    S32 path_idx_spawn;
    U32 unk_10;
    eid_t exec_map[CRASH_NSD_EXEC_COUNT];
    U32 fov;
    // U8 image_data[CRASH_LDAT_IMAGE_SIZE];
};

struct cNSD
{
    union
    {
        U32 ptb_offsets[CRASH_NSD_PTB_COUNT];
        cNSPte* page_table_buckets[CRASH_NSD_PTB_COUNT];
    };
    S32 page_count;
    U32 page_table_size;
    eid_t ldat_eid;
    S32 has_loading_image;
    U32 loading_image_width;
    U32 loading_image_height;
    U32 pages_offset; // in sectors
    S32 compressed_page_count;
    U32 compressed_page_offsets[CRASH_NSD_COMPRESSED_MAX];
    // cNSPte page_table[page_table_size];
    // cNSLdat ldat;
};

#define CRASH_NSD_PAGE_TABLE(nsd) ((cNSPte*)((U8*)(nsd) + sizeof(cNSD)))
#define CRASH_NSD_LDAT(nsd) ((cNSLdat*)(CRASH_NSD_PAGE_TABLE(nsd) + (nsd)->page_table_size))

// References to entries (c1 entry_ref). A reference holds an EID (bit 0 set), a page table
// entry pointer, or a texture/audio value (bit 1 set). c1 tested these through bitfields,
// whose layout differs on big-endian compilers, so explicit masks are used instead.
#define CRASH_REF_IS_EID(v)   (((U32)(v)) & 1)
#define CRASH_REF_IS_VALUE(v) (((U32)(v)) & 2)

// ----------------------------------------------------------------------------
// Zone data (c1 formats/zdat.h, formats/svtx.h, formats/tgeo.h)
// ----------------------------------------------------------------------------

// EvilEngine: the magic of a zone the host made for one object (a Crash entity's own). It isn't
// in the level: no octree, no neighbors, never the current zone; an object in it keeps it.
#define CRASH_MAGIC_HOST_ZONE 0x43485A4E

#define CRASH_ZONE_FLAG_UP_DOWN      0x1
#define CRASH_ZONE_FLAG_HAS_WATER    0x4
#define CRASH_ZONE_FLAG_LOC_BASED_WAIT 0x8
#define CRASH_ZONE_FLAG_NO_SAVE      0x2000

// gool_colors: 24 halfwords (light matrix + color, color matrix + intensity)
struct gool_colors
{
    U16 light_mat[9];
    cRgb16 color;
    U16 color_mat[9];
    cRgb16 intensity;
};

struct cZoneWorld
{
    U32 eid; // or entry*
    cVec trans;
    U32 header;
    U32 polygons;
    U32 vertices;
    U32 texinfos;
    U32 tpages[8];
};

struct cNSLoadList
{
    S32 entry_count;
    S32 page_count;
    U32 eids[8];
    U32 pgids[32];
};

struct cZoneHeader
{
    U32 world_count;
    cZoneWorld worlds[8];
    U32 paths_idx;
    U32 path_count;
    U32 entity_count;
    U32 neighbor_count;
    eid_t neighbors[8];
    cNSLoadList loadlist;
    U32 display_flags;
    // zone_gfx
    U32 sky_color_fill_height;
    U32 unknown_a;
    U32 visibility_depth;
    U32 unknown_b;
    U32 max_depth_x;
    U32 max_depth_y;
    U32 max_depth_z;
    U32 flags;
    S32 water_y;
    eid_t midi;
    U32 unknown_g;
    cRgb8 sky_color;
    U8 unused_a;
    cRgb8 ground_color;
    U8 unused_b;
    cRgb8 far_color;
    U8 unused_c;
    gool_colors object_colors;
    gool_colors player_colors;
};

struct cZoneRect
{
    S32 x, y, z;
    U32 w, h, d;
    U32 unk;
    U16 root;
    U16 max_depth_x;
    U16 max_depth_y;
    U16 max_depth_z;
    // U16 nodes[];
};

struct cZoneNeighborPath
{
    U8 relation;
    U8 neighbor_zone_idx;
    U8 path_idx;
    U8 goal;
};

struct cZonePathPoint
{
    S16 x, y, z;
    S16 rot_y, rot_x, rot_z;
};

struct cZonePath
{
    eid_t slst;
    cEntry* parent_zone;
    U32 neighbor_path_count;
    cZoneNeighborPath neighbor_paths[4];
    U8 entrance_index;
    U8 exit_index;
    U16 length;
    U16 cam_mode;
    S16 avg_node_dist;
    S16 cam_zoom;
    U16 unknown_a;
    U16 unknown_b;
    U16 unknown_c;
    S16 direction_x;
    S16 direction_y;
    S16 direction_z;
    // cZonePathPoint points[length];
};

struct cZoneEntityPathPoint
{
    S16 x, y, z;
};

struct cZoneEntity
{
    cEntry* parent_zone;
    U16 spawn_flags;
    U16 group;
    U16 id;
    U16 path_length;
    union
    {
        struct
        {
            S16 init_flags_a;
            S16 init_flags_b;
            S16 init_flags_c;
        };
        cAng16 rot;
    };
    U8 type;
    U8 subtype;
    cZoneEntityPathPoint path_points[1]; // path_length points; [0] is the spawn location
};

struct cSvtxFrame
{
    U32 length;
    eid_t tgeo;
    S32 x, y, z;
    S32 bound_x1, bound_y1, bound_z1;
    S32 bound_x2, bound_y2, bound_z2;
    S32 col_x, col_y, col_z;
    // svtx_vertex vertices[]: 6 bytes each (x, y, z, nx, ny, nz)
};

#define CRASH_SVTX_FRAME_WORDS 14
#define CRASH_SVTX_VERTICES(f) ((U8*)(f) + sizeof(cSvtxFrame))

struct cTgeoHeader
{
    U32 poly_count;
    S32 scale_x;
    S32 scale_y;
    S32 scale_z;
    U32 texinfo_count;
};

#endif
