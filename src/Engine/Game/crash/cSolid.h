#ifndef CSOLID_H
#define CSOLID_H

// Crash Bandicoot level collision (c1 solid.c and the zone queries of level.c).
//
// Each zone (ZDAT) has a rectangle and an octree over it. Leaf nodes are the solid (or
// otherwise special) cells of the level: floors, walls, scenery, pits and event volumes.
// A leaf node value is odd; its bits say what the cell is:
//   bits 1-3: type    (0 solid scenery/wall, 1 floor, 2 wall only, 3 pit, 4 pit (b), ...)
//   bits 4-9: subtype (1-38: event volumes such as water or fire, which aren't solid)
//
// This file has two parts:
//   - a port of c1's object movement (TransSmoothStopAtSolid and the functions under
//     it), installed as gGoolHost.moveStopAtSolid, so GOOL objects stand on floors,
//     stop at walls and ceilings and get the events of the cells they touch;
//   - box queries that report solid cells in GOOL units, which EvilEngine uses to
//     collide its own entities with Crash scenery (zGoolCollide).

#include "crash/cTypes.h"

struct gool_object;

// Leaf node fields
#define CRASH_NODE_TYPE(n)    (((n) & 0xE) >> 1)
#define CRASH_NODE_SUBTYPE(n) (((n) & 0x3F0) >> 4)

#define CRASH_NODE_TYPE_SCENERY 0 // solid; stands and blocks
#define CRASH_NODE_TYPE_FLOOR   1 // solid; blocks only above step height
#define CRASH_NODE_TYPE_WALL    2 // solid; blocks, can't be stood on
#define CRASH_NODE_TYPE_PIT     3
#define CRASH_NODE_TYPE_PIT_B   4

// Whether a leaf node is solid: pits and event volumes (subtypes 1-38) aren't
S32 cSolidNodeIsSolid(U32 node);

// One result of a zone octree query (c1 zone_query_result). A zone's results start with
// a two-slot header that holds the zone rect dimensions (value 0), and the whole list
// ends with value 0xFFFF.
struct cZoneQueryResult
{
    U16 value; // leaf node (bits 3-15 = node >> 1) and octree level (bits 0-2)
    S16 x, y, z; // node location relative to the query bound's p1, >> 4
};

#define CRASH_QUERY_MAX 0x200

struct cZoneQuery
{
    cZoneQueryResult results[CRASH_QUERY_MAX + 2]; // + terminator
    S32 once;
    S32 result_count;
    cBound nodes_bound;    // bound the nodes were queried with
    cBound collider_bound; // bound results are tested against
    S32 floor;
    S32 ceil;
    S32 solid_nodes_y;
    S32 floor_nodes_y;
    S32 solid_objs_y;
    S32 i;
};

// Query one zone's octree for the leaf nodes intersecting bound (GOOL units). Appends to
// results (at most max slots) and returns the number of slots used.
S32 cSolidQueryOctree(const cEntry* zone, const cBound* bound, cZoneQueryResult* results, S32 max);
// Query the neighbors of cur zone around point v (c1 ZoneQueryOctrees)
S32 cSolidQueryOctrees(const cVec* v, cZoneQuery* query);

// The neighbor of zone (or of the current zone) that contains v, or NULL (c1 ZoneFindNeighbor)
cEntry* cSolidZoneFindNeighbor(cEntry* zone, const cVec* v);
// The zone of the level that contains v, searching every zone (NULL if none)
cEntry* cSolidZoneFind(const cVec* v);
S32 cSolidPointInZone(const cEntry* zone, const cVec* v);

// c1 TransSmoothStopAtSolid: move obj by velocity (GOOL units), stopping at solid cells
// and objects. Needs gGoolCurZone.
void cSolidMoveStopAtSolid(gool_object* obj, cVec* velocity);
// Forget the "supported by a surface" state (level start)
void cSolidReset();

// Every solid leaf node in any zone of the level that intersects box (GOOL units).
// func gets the node's bound and value; return nonzero from it to stop. Returns the
// number of nodes reported.
typedef S32 (*cSolidNodeFunc)(const cBound* nodeBound, U32 node, void* context);
S32 cSolidForEachNode(const cBound* box, cSolidNodeFunc func, void* context);

// EvilEngine: which zones are solid, to cSolidForEachNode (entities) and the octree queries
// GOOL objects collide through. NULL: every zone. Zones it refuses are still zones (found by
// cSolidZoneFind, kept by GOOL); nothing collides with them. cGoolHostSetDefaults leaves it.
extern S32 (*gSolidZoneFilter)(const cEntry* zone);

// Rebuild the zone list cSolidZoneFind and cSolidForEachNode use (after a level loads)
void cSolidLevelInit();
void cSolidLevelKill();

#endif
