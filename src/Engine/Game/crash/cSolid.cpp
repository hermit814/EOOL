#include "crash/cSolid.h"

#include "crash/cGool.h"
#include "crash/cMath.h"
#include "crash/cNS.h"
#include "crash/cPlatform.h"

// Port of c1 solid.c (TransSmoothStopAtSolid and below) and the zone octree queries of
// level.c and solid.c. Integer math and constants are the PS1's; bitfields became masks.
// Fixes over the original are marked "fix:".

#define NONE_Y (-999999999)

// c1 level IDs that change collision behavior
#define LID_CORTEXPOWER 0x3
#define LID_TOXICWASTE  0x7
#define LID_UPSTREAM    0xF
#define LID_HOGWILD     0x11
#define LID_RIPPERROO   0x17
#define LID_UPTHECREEK  0x18
#define LID_WHOLEHOG    0x1E

// zone header flags
#define ZONE_FLAG_NOT_SOLID_BOTTOM 0x2
#define ZONE_FLAG_WATER            0x4
#define ZONE_FLAG_SOLID_TOP        0x20000
#define ZONE_FLAG_NO_WALLS         0x100000

static const U32 sCircleBitmap[32] = {
    0x000FF000, 0x003FFC00, 0x00FFFF00, 0x01FFFF80, 0x03FFFFC0, 0x07FFFFE0, 0x0FFFFFF0, 0x1FFFFFF8,
    0x3FFFFFFC, 0x3FFFFFFC, 0x7FFFFFFE, 0x7FFFFFFE, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x7FFFFFFE, 0x7FFFFFFE, 0x3FFFFFFC, 0x3FFFFFFC,
    0x1FFFFFF8, 0x0FFFFFF0, 0x07FFFFE0, 0x03FFFFC0, 0x01FFFF80, 0x00FFFF00, 0x003FFC00, 0x000FF000,
};

// All integer points (x, y) of the upper right quadrant of a 32x32 square with x >= y,
// sorted by distance from the origin
static const S8 sSortedPoints[152][2] = {
    { 1, 0 },  { 1, 1 },  { 2, 0 },  { 2, 1 },  { 2, 2 },  { 3, 0 },  { 3, 1 },  { 3, 2 },
    { 4, 0 },  { 4, 1 },  { 3, 3 },  { 4, 2 },  { 5, 0 },  { 4, 3 },  { 5, 1 },  { 5, 2 },
    { 4, 4 },  { 5, 3 },  { 6, 0 },  { 6, 1 },  { 6, 2 },  { 5, 4 },  { 6, 3 },  { 7, 0 },
    { 7, 1 },  { 5, 5 },  { 6, 4 },  { 7, 2 },  { 7, 3 },  { 6, 5 },  { 8, 0 },  { 7, 4 },
    { 8, 1 },  { 8, 2 },  { 6, 6 },  { 8, 3 },  { 7, 5 },  { 8, 4 },  { 9, 0 },  { 9, 1 },
    { 7, 6 },  { 9, 2 },  { 8, 5 },  { 9, 3 },  { 9, 4 },  { 7, 7 },  { 8, 6 },  { 10, 0 },
    { 10, 1 }, { 10, 2 }, { 9, 5 },  { 10, 3 }, { 8, 7 },  { 10, 4 }, { 9, 6 },  { 11, 0 },
    { 11, 1 }, { 11, 2 }, { 10, 5 }, { 8, 8 },  { 9, 7 },  { 11, 3 }, { 10, 6 }, { 11, 4 },
    { 12, 0 }, { 9, 8 },  { 12, 1 }, { 11, 5 }, { 12, 2 }, { 10, 7 }, { 12, 3 }, { 11, 6 },
    { 12, 4 }, { 9, 9 },  { 10, 8 }, { 12, 5 }, { 13, 0 }, { 13, 1 }, { 11, 7 }, { 13, 2 },
    { 13, 3 }, { 12, 6 }, { 10, 9 }, { 11, 8 }, { 13, 4 }, { 12, 7 }, { 13, 5 }, { 14, 0 },
    { 14, 1 }, { 10, 10 }, { 14, 2 }, { 11, 9 }, { 14, 3 }, { 13, 6 }, { 12, 8 }, { 14, 4 },
    { 13, 7 }, { 14, 5 }, { 11, 10 }, { 12, 9 }, { 15, 0 }, { 15, 1 }, { 15, 2 }, { 14, 6 },
    { 13, 8 }, { 15, 3 }, { 15, 4 }, { 11, 11 }, { 12, 10 }, { 14, 7 }, { 13, 9 }, { 15, 5 },
    { 16, 0 }, { 16, 1 }, { 14, 8 }, { 16, 2 }, { 15, 6 }, { 16, 3 }, { 12, 11 }, { 13, 10 },
    { 16, 4 }, { 15, 7 }, { 14, 9 }, { 16, 5 }, { 12, 12 }, { 15, 8 }, { 13, 11 }, { 16, 6 },
    { 14, 10 }, { 16, 7 }, { 15, 9 }, { 13, 12 }, { 14, 11 }, { 16, 8 }, { 15, 10 }, { 16, 9 },
    { 13, 13 }, { 14, 12 }, { 15, 11 }, { 16, 10 }, { 14, 13 }, { 15, 12 }, { 16, 11 }, { 14, 14 },
    { 15, 13 }, { 16, 12 }, { 15, 14 }, { 16, 13 }, { 15, 15 }, { 16, 14 }, { 16, 15 }, { 16, 16 },
};

#define VEC_SHL8(x, y, z) { (S32)((x) * 256), (S32)((y) * 256), (S32)((z) * 256) }
static const cBound sTestBoundEvent   = { VEC_SHL8(-150, 0, -150), VEC_SHL8(150, 665, 150) };
static const cBound sTestBoundSurface = { VEC_SHL8(-6.25, 0, -6.25), VEC_SHL8(6.25, 665, 6.25) };
static const cBound sTestBoundObj     = { VEC_SHL8(-75, 0, -75), VEC_SHL8(75, 665, 75) };
static const cBound sTestBoundObjTop  = { VEC_SHL8(-75, 498.75, -75), VEC_SHL8(75, 665, 75) };
static const cBound sTestBoundCeil    = { VEC_SHL8(-37.5, 498.75, -37.5), VEC_SHL8(37.5, 665, 37.5) };

static S32 sLandOffset = 62500;
static S32 sBeingStopped;
static cVec sPrevVelocity;
static U32 sWallBitmap[32];
static U32 sWallCache[128];
static cZoneQuery sQuery;

#define ZONE_MAX 256
static cEntry* sZones[ZONE_MAX];
static S32 sZoneCount = -1; // -1: not built

S32 (*gSolidZoneFilter)(const cEntry* zone);

static inline S32 ZoneSolid(const cEntry* zone)
{
    return !gSolidZoneFilter || gSolidZoneFilter(zone);
}

static inline S32 iabs(S32 v)
{
    return v < 0 ? -v : v;
}

static inline S32 imin(S32 a, S32 b)
{
    return a < b ? a : b;
}

static inline S32 imax(S32 a, S32 b)
{
    return a > b ? a : b;
}

static inline lid_t CurLid()
{
    return (gCrashNS.inited && gCrashNS.ldat) ? gCrashNS.ldat->lid : 0;
}

static inline void CalcBound(const cBound* b, const cVec* t, cBound* o)
{
    o->p1.x = b->p1.x + t->x;
    o->p1.y = b->p1.y + t->y;
    o->p1.z = b->p1.z + t->z;
    o->p2.x = b->p2.x + t->x;
    o->p2.y = b->p2.y + t->y;
    o->p2.z = b->p2.z + t->z;
}

static inline S32 TestBoundInBound(const cBound* ba, const cBound* bb)
{
    return ba->p1.x >= bb->p1.x && ba->p1.y >= bb->p1.y && ba->p1.z >= bb->p1.z
        && ba->p2.x < bb->p2.x && ba->p2.y < bb->p2.y && ba->p2.z < bb->p2.z;
}

static inline S32 TestRectIntersectsBound(const cBound* b, const cZoneRect* r)
{
    return (r->x << 8) < b->p2.x && (r->y << 8) < b->p2.y && (r->z << 8) < b->p2.z
        && ((r->x + (S32)r->w) << 8) >= b->p1.x
        && ((r->y + (S32)r->h) << 8) >= b->p1.y
        && ((r->z + (S32)r->d) << 8) >= b->p1.z;
}

static inline cZoneHeader* ZoneHeader(const cEntry* zone)
{
    return (cZoneHeader*)CRASH_ITEM(zone, 0);
}

static inline cZoneRect* ZoneRect(const cEntry* zone)
{
    return (cZoneRect*)CRASH_ITEM(zone, 1);
}

static inline S32 IsZone(const cEntry* zone)
{
    return zone && !CRASH_ISERRORCODE(zone) && zone->type == eCrashEntry_ZDAT && zone->item_count >= 2;
}

S32 cSolidNodeIsSolid(U32 node)
{
    U32 type = CRASH_NODE_TYPE(node);
    U32 subtype = CRASH_NODE_SUBTYPE(node);

    if (!(node & 1))
        return 0;
    if (type == CRASH_NODE_TYPE_PIT || type == CRASH_NODE_TYPE_PIT_B)
        return 0;
    if (subtype > 0 && subtype <= 38)
        return 0;
    return 1;
}

// ----------------------------------------------------------------------------
// Zones
// ----------------------------------------------------------------------------

S32 cSolidPointInZone(const cEntry* zone, const cVec* v)
{
    const cZoneRect* r;

    if (!IsZone(zone))
        return 0;
    r = ZoneRect(zone);
    return v->x >= r->x << 8 && v->y >= r->y << 8 && v->z >= r->z << 8
        && v->x <= (r->x + (S32)r->w) << 8
        && v->y <= (r->y + (S32)r->h) << 8
        && v->z <= (r->z + (S32)r->d) << 8;
}

cEntry* cSolidZoneFindNeighbor(cEntry* zone, const cVec* v)
{
    cZoneHeader* header;
    S32 i;

    if (!IsZone(zone))
        zone = gGoolCurZone;
    if (!IsZone(zone))
        return NULL;
    header = ZoneHeader(zone);
    for (i = (S32)CRASH_MIN(header->neighbor_count, 8) - 1; i >= 0; i--) {
        cEntry* n = NSLookup(&header->neighbors[i]);
        if (cSolidPointInZone(n, v))
            return n;
    }
    if (zone == gGoolCurZone || !IsZone(gGoolCurZone))
        return NULL;
    return cSolidZoneFindNeighbor(gGoolCurZone, v);
}

static void AddZone(cEntry* en, void*)
{
    if (sZoneCount < ZONE_MAX && IsZone(en))
        sZones[sZoneCount++] = en;
}

void cSolidLevelInit()
{
    sZoneCount = 0;
    NSForEachEntry(eCrashEntry_ZDAT, AddZone, NULL);
    sBeingStopped = 0;
}

void cSolidLevelKill()
{
    sZoneCount = -1;
    sBeingStopped = 0;
}

void cSolidReset()
{
    sBeingStopped = 0;
}

cEntry* cSolidZoneFind(const cVec* v)
{
    S32 i;

    if (sZoneCount < 0)
        cSolidLevelInit();
    for (i = 0; i < sZoneCount; i++) {
        if (cSolidPointInZone(sZones[i], v))
            return sZones[i];
    }
    return NULL;
}

// ----------------------------------------------------------------------------
// Octree queries (c1 ZoneQueryOctreeR, ZoneQueryOctree, ZoneQueryOctrees)
// ----------------------------------------------------------------------------

struct cQueryRect
{
    S32 x, y, z;
    U32 w, h, d;
};

struct cQueryState
{
    const U8* zone_rect;
    U32 rect_size;
    const cQueryRect* z_rect;
    S32 max_depth[3];
    cZoneQueryResult* results;
    S32 count;
    S32 max;
    // with leaf set, leaves go to it (with full precision) instead of results
    S32 (*leaf)(cQueryState* st, U32 node, const cQueryRect* rect);
    const cBound* box;
    cSolidNodeFunc func;
    void* context;
    S32 stop;
};

static void QueryOctreeR(cQueryState* st, U32 node, cQueryRect n_rect, S32 level)
{
    const U16* children;
    cQueryRect subrect;
    S32 fx, fy, fz, mx, my, mz, flags, i, j, k, idx, mask;

    if (!node || st->stop)
        return;
    if ((node & 1) && st->leaf) {
        st->stop = st->leaf(st, node, &n_rect);
        return;
    }
    if (node & 1) {
        cZoneQueryResult* r;
        if (st->count >= st->max)
            return;
        r = &st->results[st->count++];
        r->value = (U16)((((node >> 1) & 0x1FFF) << 3) | (level & 7));
        r->x = (S16)(n_rect.x >> 4);
        r->y = (S16)(n_rect.y >> 4);
        r->z = (S16)(n_rect.z >> 4);
        return;
    }
    if (node + 16 > st->rect_size || level > 15) // fix: stay inside the item
        return;
    children = (const U16*)(st->zone_rect + node);
    fx = level < st->max_depth[0];
    fy = level < st->max_depth[1];
    fz = level < st->max_depth[2];
    subrect.w = n_rect.w >> fx;
    subrect.h = n_rect.h >> fy;
    subrect.d = n_rect.d >> fz;
    mx = n_rect.x + (S32)subrect.w;
    my = n_rect.y + (S32)subrect.h;
    mz = n_rect.z + (S32)subrect.d;
    flags = ((fx ? (0 <= mx) | ((mx <= (S32)st->z_rect->w) << 1) : 3) << 0)
          | ((fy ? (0 <= my) | ((my <= (S32)st->z_rect->h) << 1) : 3) << 2)
          | ((fz ? (0 <= mz) | ((mz <= (S32)st->z_rect->d) << 1) : 3) << 4);
    idx = 0;
    for (i = 0; i < 1 + fx; i++) {
        for (j = 0; j < 1 + fy; j++) {
            for (k = 0; k < 1 + fz; k++) {
                mask = ((k + fz) << 4) + ((j + fy) << 2) + ((i + fx) << 0);
                if ((flags & mask) == mask) {
                    subrect.x = i ? mx : n_rect.x;
                    subrect.y = j ? my : n_rect.y;
                    subrect.z = k ? mz : n_rect.z;
                    QueryOctreeR(st, children[idx], subrect, level + 1);
                }
                idx++;
            }
        }
    }
}

// Sets up a query of zone's octree with bound; returns 0 if the zone has no octree
static S32 QueryBegin(cQueryState* st, const cEntry* zone, const cBound* bound, cQueryRect* n_rect, cQueryRect* t_rect)
{
    const cZoneRect* zr;

    if (!IsZone(zone))
        return 0;
    zr = ZoneRect(zone);
    st->zone_rect = (const U8*)zr;
    st->rect_size = (U32)(CRASH_ITEM(zone, 2) - CRASH_ITEM(zone, 1));
    if (st->rect_size < sizeof(cZoneRect))
        return 0;
    st->max_depth[0] = zr->max_depth_x;
    st->max_depth[1] = zr->max_depth_y;
    st->max_depth[2] = zr->max_depth_z;
    n_rect->w = zr->w << 8;
    n_rect->h = zr->h << 8;
    n_rect->d = zr->d << 8;
    n_rect->x = (zr->x << 8) - bound->p1.x;
    n_rect->y = (zr->y << 8) - bound->p1.y;
    n_rect->z = (zr->z << 8) - bound->p1.z;
    t_rect->x = t_rect->y = t_rect->z = 0;
    t_rect->w = bound->p2.x - bound->p1.x;
    t_rect->h = bound->p2.y - bound->p1.y;
    t_rect->d = bound->p2.z - bound->p1.z;
    st->z_rect = t_rect;
    st->results = NULL;
    st->count = 0;
    st->max = 0;
    st->leaf = NULL;
    st->box = bound;
    st->func = NULL;
    st->context = NULL;
    st->stop = 0;
    return 1;
}

S32 cSolidQueryOctree(const cEntry* zone, const cBound* bound, cZoneQueryResult* results, S32 max)
{
    const cZoneRect* zr;
    cQueryState st;
    cQueryRect n_rect, t_rect;
    U16* header;

    if (max < 3 || !QueryBegin(&st, zone, bound, &n_rect, &t_rect))
        return 0;
    zr = ZoneRect(zone);

    // header: zero, w, h, d, unused, max depths
    header = (U16*)results;
    header[0] = 0;
    header[1] = (U16)zr->w;
    header[2] = (U16)zr->h;
    header[3] = (U16)zr->d;
    header[4] = 0;
    header[5] = (U16)st.max_depth[0];
    header[6] = (U16)st.max_depth[1];
    header[7] = (U16)st.max_depth[2];

    st.results = results + 2;
    st.max = max - 2;
    QueryOctreeR(&st, zr->root, n_rect, 0);
    return st.count + 2;
}

S32 cSolidQueryOctrees(const cVec* v, cZoneQuery* query)
{
    cZoneHeader* header;
    S32 i, count = 0;

    query->once = 1;
    query->result_count = 0;
    query->nodes_bound.p1.x = v->x - 76800;
    query->nodes_bound.p1.y = v->y - 68480;
    query->nodes_bound.p1.z = v->z - 76800;
    query->nodes_bound.p2.x = v->x + 76800;
    query->nodes_bound.p2.y = v->y + 238720;
    query->nodes_bound.p2.z = v->z + 76800;
    if (IsZone(gGoolCurZone)) {
        header = ZoneHeader(gGoolCurZone);
        for (i = 0; i < (S32)CRASH_MIN(header->neighbor_count, 8); i++) {
            cEntry* n = NSLookup(&header->neighbors[i]);
            if (!IsZone(n) || !ZoneSolid(n) || !TestRectIntersectsBound(&query->nodes_bound, ZoneRect(n)))
                continue;
            count += cSolidQueryOctree(n, &query->nodes_bound, &query->results[count], CRASH_QUERY_MAX - count);
        }
    }
    query->result_count = count;
    query->results[count].value = 0xFFFF;
    return count;
}

// Walks a query's results: calls back for each leaf with its bound
struct cResultWalk
{
    const cZoneQuery* query;
    const cZoneQueryResult* r;
    const cZoneQueryResult* end;
    U32 dim[3];
    S32 max_depth[3];
};

static void WalkBegin(cResultWalk* w, const cZoneQuery* query)
{
    w->query = query;
    w->r = query->results;
    w->end = query->results + query->result_count;
    w->dim[0] = w->dim[1] = w->dim[2] = 0;
    w->max_depth[0] = w->max_depth[1] = w->max_depth[2] = 0;
}

// Next leaf: node value, level and bound. Returns 0 at the end.
static S32 WalkNext(cResultWalk* w, U32* node, S32* level, cBound* nb)
{
    while (w->r < w->end && w->r->value != 0xFFFF) {
        const cZoneQueryResult* r = w->r;
        if (r->value == 0) { // zone header
            const U16* h = (const U16*)r;
            w->dim[0] = (U32)h[1] << 8;
            w->dim[1] = (U32)h[2] << 8;
            w->dim[2] = (U32)h[3] << 8;
            w->max_depth[0] = h[5];
            w->max_depth[1] = h[6];
            w->max_depth[2] = h[7];
            w->r += 2;
            continue;
        }
        *node = ((U32)(r->value >> 3) << 1) | 1;
        *level = r->value & 7;
        nb->p1.x = ((S32)r->x << 4) + w->query->nodes_bound.p1.x;
        nb->p1.y = ((S32)r->y << 4) + w->query->nodes_bound.p1.y;
        nb->p1.z = ((S32)r->z << 4) + w->query->nodes_bound.p1.z;
        nb->p2.x = nb->p1.x + (S32)(w->dim[0] >> imin(*level, w->max_depth[0]));
        nb->p2.y = nb->p1.y + (S32)(w->dim[1] >> imin(*level, w->max_depth[1]));
        nb->p2.z = nb->p1.z + (S32)(w->dim[2] >> imin(*level, w->max_depth[2]));
        w->r++;
        return 1;
    }
    return 0;
}

// ----------------------------------------------------------------------------
// Floor, ceiling and wall finding (c1 FindFloorY, FindCeilY, PlotQueryWalls)
// ----------------------------------------------------------------------------

static void FindFloorY(gool_object* obj, cZoneQuery* query, const cBound* collider, S32 max_y,
                       S32* solid_y, S32* floor_y, S32 default_y, S32 (*func)(gool_object*, U32))
{
    S32 sum_y2[2] = { 0, 0 }, count[2] = { 0, 0 };
    cResultWalk w;
    cBound nb;
    U32 node;
    S32 level;

    WalkBegin(&w, query);
    while (WalkNext(&w, &node, &level, &nb)) {
        S32 type = CRASH_NODE_TYPE(node);
        S32 subtype = CRASH_NODE_SUBTYPE(node);
        if (collider->p2.x < nb.p1.x || collider->p2.y < nb.p1.y || collider->p2.z < nb.p1.z)
            continue;
        if (nb.p2.x < collider->p1.x || nb.p2.y < collider->p1.y || nb.p2.z < collider->p1.z)
            continue;
        if (type == 3 || type == 4 || (subtype > 0 && subtype <= 38)) {
            if (func(obj, node))
                continue;
        }
        if (nb.p2.y > max_y)
            continue;
        if (type == 0) { // solid wall or scenery
            count[0]++;
            sum_y2[0] += nb.p2.y;
        } else { // solid floor, level bound or event
            count[1]++;
            sum_y2[1] += nb.p2.y;
        }
    }
    *solid_y = count[0] ? sum_y2[0] / count[0] : default_y;
    *floor_y = count[1] ? sum_y2[1] / count[1] : default_y;
}

static S32 FindCeilY(cZoneQuery* query, const cBound* collider, S32 type_a, S32 type_b, S32 default_y)
{
    S32 sum_y1 = 0, count = 0;
    cResultWalk w;
    cBound nb;
    U32 node;
    S32 level;

    WalkBegin(&w, query);
    while (WalkNext(&w, &node, &level, &nb)) {
        S32 type = CRASH_NODE_TYPE(node);
        if (type != type_a - 1 && type != type_b - 1)
            continue;
        if (collider->p2.x < nb.p1.x || collider->p2.y < nb.p1.y || collider->p2.z < nb.p1.z)
            continue;
        // the original compares nb.p2.z with collider p2.z here (a typo for p1.z)
        if (nb.p2.x < collider->p1.x || nb.p2.y < collider->p1.y || nb.p2.z < collider->p2.z)
            continue;
        count++;
        sum_y1 += nb.p1.y;
    }
    return count ? sum_y1 / count : default_y;
}

static void PlotWall(S32 x, S32 z)
{
    S32 i, idx, start, end;
    U32 bit;

    if (iabs(x) >= 32 || iabs(z) >= 32)
        return;
    if (x < 0) {
        idx = ((z + 32) * 2) + 0;
        bit = 1u << (x + 32);
    } else {
        idx = ((z + 32) * 2) + 1;
        bit = 1u << x;
    }
    if (sWallCache[idx] & bit)
        return;
    sWallCache[idx] |= bit;
    if (z < 0) {
        start = -z;
        end = 32;
        idx = 0;
    } else {
        start = 0;
        end = 32 - z;
        idx = z;
    }
    for (i = start; i < end; i++, idx++) {
        U32 bits = sCircleBitmap[i];
        sWallBitmap[idx] |= x < 0 ? bits << -x : bits >> x;
    }
}

static void PlotWallB(S32 x1, S32 z1, S32 x2, S32 z2, S32 op)
{
    U32 bits;
    S32 i;

    x1 += 15;
    z1 += 16;
    x2 += 16;
    z2 += 16;
    if (x2 <= 0 || x1 >= 32 || z1 >= 32)
        return;
    bits = 0xFFFFFFFF;
    if (x2 < 32)
        bits <<= (32 - x2);
    if (x1 >= 0)
        bits &= ~(U32)((S32)0x80000000 >> x1);
    if (!bits)
        return;
    if (z1 < 0)
        z1 = 0;
    if (z2 > 32)
        z2 = 32;
    for (i = z1; i < z2; i++) {
        if (op)
            sWallBitmap[i] |= bits;
        else
            sWallBitmap[i] &= ~bits;
    }
}

static inline S32 ToBit(S32 d)
{
    return (S32)((U32)d << 2) >> 13; // (d * 4) >> 13
}

static void PlotQueryWalls(cZoneQuery* query, S32 flag, S32 test_y1_t1, S32 test_y1, S32 test_y2,
                           S32 trans_x, S32 trans_z)
{
    cResultWalk w;
    cBound nb;
    U32 node;
    S32 level, ii;

    WalkBegin(&w, query);
    while (WalkNext(&w, &node, &level, &nb)) {
        S32 type = CRASH_NODE_TYPE(node);
        S32 subtype = CRASH_NODE_SUBTYPE(node);
        if (type == 3 || type == 4)
            continue;
        if (type == 1) {
            if (nb.p2.y <= test_y1_t1 || test_y2 <= nb.p1.y)
                continue;
        } else if (subtype == 0 || subtype > 38 || flag) {
            if (nb.p2.y <= test_y1 || test_y2 <= nb.p1.y)
                continue;
        } else {
            continue;
        }
        nb.p1.x = ToBit(nb.p1.x - trans_x);
        nb.p2.x = ToBit(nb.p2.x - trans_x);
        nb.p1.z = ToBit(nb.p1.z - trans_z);
        nb.p2.z = ToBit(nb.p2.z - trans_z);
        if (-32 < nb.p1.z && nb.p1.z < 32)
            for (ii = nb.p1.x; ii < nb.p2.x; ii += 8)
                PlotWall(ii, nb.p1.z);
        if (-32 < nb.p2.x && nb.p2.x < 32)
            for (ii = nb.p1.z; ii < nb.p2.z; ii += 8)
                PlotWall(nb.p2.x, ii);
        if (-32 < nb.p2.z && nb.p2.z < 32)
            for (ii = nb.p2.x; ii > nb.p1.x; ii -= 8)
                PlotWall(ii, nb.p2.z);
        if (-32 < nb.p1.x && nb.p1.x < 32)
            for (ii = nb.p2.z; ii > nb.p1.z; ii -= 8)
                PlotWall(nb.p1.x, ii);
    }
}

// ----------------------------------------------------------------------------
// Objects as walls, floors and ceilings
// ----------------------------------------------------------------------------

static inline gool_header* Header(gool_object* obj)
{
    return GoolObjectHeader(obj);
}

static inline S32 ObjCanStopFling(gool_object* obj, gool_object* other, gool_header* oh)
{
    return (!(obj->state_flags & GOOL_FLAG_FLING_STATE) && obj->invincibility_state != 5)
        || !oh || oh->category != 0x300
        || ((other->status_c & 0x1012) && !(other->state_flags & 0x10020));
}

static void PlotObjWalls(const cVec* next_trans, gool_object* obj, S32 flag)
{
    cBound obj_bound, test_bound, node_bound;
    S32 zone_has_walls, i, ii, x1, z1, x2, z2;

    if (!gGoolObjectBoundCount)
        return;
    // EvilEngine: objects placed outside every zone still meet each other
    zone_has_walls = !IsZone(gGoolCurZone) || !(ZoneHeader(gGoolCurZone)->flags & ZONE_FLAG_NO_WALLS);
    CalcBound(&obj->bound, next_trans, &obj_bound);
    test_bound = obj_bound;
    test_bound.p1.x -= 100 << 8;
    test_bound.p1.z -= 100 << 8;
    test_bound.p2.x += 100 << 8;
    test_bound.p2.z += 100 << 8;
    for (i = 0; i < gGoolObjectBoundCount && i < GOOL_BOUND_COUNT; i++) {
        gool_bound* b = &gGoolObjectBounds[i];
        gool_object* other = b->obj;
        gool_header* oh;
        if (!other || other == obj)
            continue;
        if (flag && other == obj->collider && test_bound.p1.y >= b->bound.p2.y)
            continue;
        if (!cMathTestBoundIntersection(&test_bound, &b->bound))
            continue;
        node_bound.p1.x = b->bound.p1.x + other->hotspot_size;
        node_bound.p1.y = b->bound.p1.y;
        node_bound.p1.z = b->bound.p1.z + other->hotspot_size;
        node_bound.p2.x = b->bound.p2.x - other->hotspot_size;
        node_bound.p2.y = b->bound.p2.y;
        node_bound.p2.z = b->bound.p2.z - other->hotspot_size;
        oh = Header(other);
        if (zone_has_walls && (other->status_b & GOOL_FLAG_SOLID_SIDES) && ObjCanStopFling(obj, other, oh)) {
            if (b->bound.p2.y < test_bound.p1.y || test_bound.p2.y <= b->bound.p1.y)
                continue;
            if (oh && oh->type == 11) { // PoPIC
                S32 dx = (next_trans->x - other->trans.x) >> 8;
                S32 dz = (next_trans->z - other->trans.z) >> 8;
                U32 dist = (U32)cMathSqrt(dx * dx + dz * dz) << 8;
                if (dist <= 0x19000)
                    continue;
            }
            x1 = ((node_bound.p1.x - next_trans->x) * 4) >> 13;
            z1 = ((node_bound.p1.z - next_trans->z) * 4) >> 13;
            x2 = ((node_bound.p2.x - next_trans->x) * 4) >> 13;
            z2 = ((node_bound.p2.z - next_trans->z) * 4) >> 13;
            PlotWallB(x1, z1, x2, z2, 1);
            if (flag) {
                for (ii = x1; ii < x2; ii += 8)
                    PlotWall(ii, z1);
                for (ii = z1; ii < z2; ii += 8)
                    PlotWall(x2, ii);
                for (ii = x2; ii >= x1; ii -= 8)
                    PlotWall(ii, z2);
                for (ii = z2; ii >= z1; ii -= 8)
                    PlotWall(x1, ii);
            }
        }
        if (flag && !GOOL_ISFOREIGN(other) && cMathTestBoundIntersection(&obj_bound, &b->bound))
            GoolCollide(obj, &obj_bound, other, &b->bound);
    }
}

static void PlotWalls(const cVec* next_trans, gool_object* obj, cZoneQuery* query)
{
    S32 flags;

    if (!IsZone(gGoolCurZone)) { // no Crash scenery (only the host's): no walls of its own
        cPlatformMemSet(sWallBitmap, 0, sizeof(sWallBitmap));
        cPlatformMemSet(sWallCache, 0, sizeof(sWallCache));
    } else if (!(ZoneHeader(gGoolCurZone)->flags & ZONE_FLAG_NO_WALLS)) {
        cPlatformMemSet(sWallBitmap, 0, sizeof(sWallBitmap));
        cPlatformMemSet(sWallCache, 0, sizeof(sWallCache));
        flags = 0;
        if ((obj->status_c & 2) || (obj->invincibility_state >= 2 && obj->invincibility_state <= 4))
            flags = 2;
        PlotQueryWalls(query, flags, obj->trans.y + sLandOffset, obj->trans.y + (50 << 8),
                       next_trans->y + (665 << 8), next_trans->x, next_trans->z);
    }
    PlotObjWalls(next_trans, obj, 1);
}

static inline S32 TestWall(S32 x, S32 z)
{
    if (x >= 0 && z >= 0 && x < 32 && z < 32)
        return !(sWallBitmap[z] & (0x80000000u >> x));
    return 0;
}

static S32 ReplotWalls(S32 flags, const cVec* next_trans)
{
    cResultWalk w;
    cBound nb;
    U32 node;
    S32 level, count = 0;

    WalkBegin(&w, &sQuery);
    while (WalkNext(&w, &node, &level, &nb)) {
        S32 type = CRASH_NODE_TYPE(node) + 1;
        S32 d1y, d2y, plot;
        if (type == 0 || type == 5 || (flags == 0 && type != 2) || (flags == 1 && type == 2))
            continue;
        d1y = nb.p1.y - next_trans->y;
        d2y = nb.p2.y - next_trans->y;
        plot = (flags == 0 && d1y <= (100 << 8) && d2y >= -(400 << 8))
            || (flags == 1 && d2y >= 0)
            || (flags != 0 && flags != 1);
        if (!plot)
            continue;
        PlotWallB(((nb.p1.x - next_trans->x) * 4) >> 13, ((nb.p1.z - next_trans->z) * 4) >> 13,
                  ((nb.p2.x - next_trans->x) * 4) >> 13, ((nb.p2.z - next_trans->z) * 4) >> 13, 1);
        count++;
    }
    return count;
}

static S32 ColliderIsBox(gool_object* obj)
{
    gool_header* h;
    if (!obj->collider)
        return 0;
    h = Header(obj->collider);
    return h && h->type == 0x22;
}

static S32 StopAtWalls(const cVec* trans, S32 x, S32 z, S32* adj_x, S32* adj_z, gool_object* obj, S32 ret)
{
    S32 done = 0, i, tx, tz;
    S32 no_walls = IsZone(gGoolCurZone) && (ZoneHeader(gGoolCurZone)->flags & ZONE_FLAG_NO_WALLS);

    while (!done) {
        if (TestWall(x, z) || no_walls) {
            *adj_x = x;
            *adj_z = z;
            return ret + 2;
        }
        for (i = 0; i < 152; i++) {
            S32 ox = sSortedPoints[i][0], oz = sSortedPoints[i][1];
            if (TestWall(tx = x + ox, tz = z + oz) || TestWall(tx = x + ox, tz = z - oz)
                || TestWall(tx = x - ox, tz = z + oz) || TestWall(tx = x - ox, tz = z - oz)) {
                *adj_x = tx;
                *adj_z = tz;
                return ret + 2;
            }
            if (ox == oz)
                continue;
            if (TestWall(tx = x + oz, tz = z + ox) || TestWall(tx = x + oz, tz = z - ox)
                || TestWall(tx = x - oz, tz = z + ox) || TestWall(tx = x - oz, tz = z - ox)) {
                *adj_x = tx;
                *adj_z = tz;
                return ret + 2;
            }
        }
        done = 1;
        if (x == 16 || z == 16)
            break;
        if (!obj->collider || ColliderIsBox(obj))
            break;
        for (i = 0; i < 32; i++) {
            if (sWallBitmap[i] != 0xFFFFFFFF) {
                x += 16;
                z += 16;
                done = 0;
                break;
            }
        }
    }
    if (ret < 0x100 && !ColliderIsBox(obj)) {
        if (ReplotWalls(0, trans)) {
            ReplotWalls(1, trans);
            PlotObjWalls(trans, obj, 0);
        }
        return StopAtWalls(trans, x, z, adj_x, adj_z, obj, 0x100);
    }
    obj->status_a |= 0x100000;
    *adj_x = 16;
    *adj_z = 16;
    return 0;
}

// c1 ProcessNode: event cells set the object's event; returns 1 for cells that don't count as floor
static S32 ProcessNode(gool_object* obj, U32 node)
{
    S32 type = CRASH_NODE_TYPE(node) + 1;
    S32 subtype = CRASH_NODE_SUBTYPE(node);
    lid_t lid = CurLid();

    if (node == 0)
        type = 0;
    switch (subtype) {
    case 1: obj->event = 0x700; obj->status_a |= 0x400; break;
    case 2: obj->event = 0xC00; obj->status_a |= 0x400; break;
    case 3: obj->event = GOOL_EVENT_DROWN; obj->status_a |= 0x400; break;
    case 4: obj->event = GOOL_EVENT_BURN; obj->status_a |= 0x400; break;
    case 5: obj->event = GOOL_EVENT_EXPLODE; obj->status_a |= 0x400; break;
    case 6: obj->event = 0xD00; obj->status_a |= 0x400; break;
    case 7:
    case 8:
    case 9:
    case 10: obj->event = 0x1200; obj->status_a |= 0x2000; break;
    case 11: obj->event = GOOL_EVENT_FALL_KILL; obj->status_a |= 0x400; return 1;
    case 12: obj->event = GOOL_EVENT_SHOCK; obj->status_a |= 0x400; break;
    }
    if (type == 4) { // pit (a)
        if (lid == LID_CORTEXPOWER || lid == LID_TOXICWASTE) {
            obj->event = GOOL_EVENT_DROWN;
            obj->status_a |= 0x400;
            return 0;
        }
        obj->event = GOOL_EVENT_FALL_KILL;
        obj->status_a |= 0x400;
        return 1;
    }
    if (type == 3 || type == 5) // wall or pit (b)
        return 1;
    return 0;
}

static S32 StopAtHighestObjectBelow(gool_object* obj, const cVec* trans, const cVec* next_trans, cZoneQuery* query)
{
    gool_bound* found = NULL;
    S32 max_y = NONE_Y, test_y, delta_y, i;

    if (gGoolObjectBoundCount == 0)
        return max_y;
    delta_y = trans->y - next_trans->y;
    test_y = (delta_y > 0 ? trans->y : next_trans->y) + 62500;
    CalcBound(&sTestBoundObj, next_trans, &query->collider_bound);
    query->i += 16;
    for (i = 0; i < gGoolObjectBoundCount && i < GOOL_BOUND_COUNT; i++) {
        gool_bound* b = &gGoolObjectBounds[i];
        S32 colliding = 0;
        if (!b->obj || b->obj == obj)
            continue;
        if ((test_y >= b->bound.p2.y || (b->obj->status_b & 0x400000)) && max_y < b->bound.p2.y
            && cMathTestBoundIntersection(&query->collider_bound, &b->bound)) {
            found = b;
            query->i += 4096;
            colliding = 1;
        }
        if (colliding && (b->obj->status_b & GOOL_FLAG_SOLID_TOP)) {
            gool_header* oh = Header(b->obj);
            // the original tests state_flags & 10020 (decimal) here
            if ((!(obj->state_flags & GOOL_FLAG_FLING_STATE) && obj->invincibility_state != 5)
                || !oh || oh->category != 0x300
                || ((b->obj->status_c & 0x1012) && !(b->obj->state_flags & 10020)))
                max_y = b->bound.p2.y + 1;
        }
    }
    if (found && !GOOL_ISFOREIGN(found->obj)) // EvilEngine solids are stood on, not collided with
        GoolCollide(obj, &query->collider_bound, found->obj, &found->bound);
    return max_y;
}

static S32 StopAtFloor(gool_object* obj, const cVec* trans, cVec* next_trans, cZoneQuery* query, S32* out)
{
    S32 solid_nodes_y, floor_nodes_y, solid_objs_y;
    S32 floor, max_floor, floor_offset = 0, test_y, delta_y, flags;

    CalcBound(&sTestBoundEvent, next_trans, &query->collider_bound);
    if (!query->once || !TestBoundInBound(&query->collider_bound, &query->nodes_bound))
        cSolidQueryOctrees(next_trans, query);
    delta_y = trans->y - next_trans->y;
    test_y = (delta_y > 0 ? trans->y : next_trans->y) + sLandOffset;
    CalcBound(&sTestBoundSurface, next_trans, &query->collider_bound);
    FindFloorY(obj, query, &query->collider_bound, test_y, &solid_nodes_y, &floor_nodes_y, NONE_Y, ProcessNode);
    if (gGoolHost.solidFloorY) { // EvilEngine's floors (JSP scenery, platforms, simple objects)
        S32 host_y;
        S32 bottom = next_trans->y - 0x100; // only floors above Crash scenery's
        if (floor_nodes_y != NONE_Y && floor_nodes_y > bottom)
            bottom = floor_nodes_y;
        if (bottom < test_y && gGoolHost.solidFloorY(obj, next_trans, test_y, bottom, &host_y)
            && (floor_nodes_y == NONE_Y || host_y > floor_nodes_y))
            floor_nodes_y = host_y;
    }
    solid_objs_y = StopAtHighestObjectBelow(obj, trans, next_trans, query);
    query->floor_nodes_y = floor_nodes_y != NONE_Y ? floor_nodes_y : 0;
    query->solid_nodes_y = solid_nodes_y != NONE_Y ? solid_nodes_y : 0;
    query->solid_objs_y = solid_objs_y != NONE_Y ? solid_objs_y : 0;
    flags = 0x40001; // on the floor, hitting the floor
    if (solid_objs_y != NONE_Y) { // solid object below overrides the floor
        floor_nodes_y = solid_objs_y;
        flags = 0x200001;
        if (obj->collider) {
            if (obj->collider->status_b & 0x400000) // a box
                floor_offset = 0x19000;
            if ((obj->anim_stamp - obj->floor_impact_stamp) >= 4)
                flags |= 0x4000;
        }
    }
    if (obj->velocity.y > 0) // jumping
        obj->status_a &= ~0x244001;
    if ((floor_nodes_y == NONE_Y && solid_nodes_y == NONE_Y) || obj->velocity.y > 0) {
        query->floor = 0;
        return NONE_Y;
    }
    if (floor_nodes_y != NONE_Y) {
        floor = floor_nodes_y;
        max_floor = obj->trans.y + floor_offset + sLandOffset;
    } else {
        floor = solid_nodes_y;
        max_floor = obj->trans.y;
        flags = 1;
    }
    query->floor = floor;
    floor += 1;
    if (floor > max_floor)
        floor = obj->trans.y;
    *out = max_floor;
    next_trans->y = floor;
    query->collider_bound.p1.y = floor;
    query->collider_bound.p2.y = floor + 0x29900;
    if (!query->once || !TestBoundInBound(&query->collider_bound, &query->nodes_bound))
        cSolidQueryOctrees(next_trans, query);
    if (obj->velocity.y < 0 && (flags & 1)) { // landed
        obj->floor_impact_velocity = obj->velocity.y;
        obj->velocity.y = 0;
    }
    obj->status_a |= flags;
    obj->floor_impact_stamp = gGoolFramesElapsed;
    return floor;
}

static S32 StopAtCeil(gool_object* obj, const cVec* next_trans, cZoneQuery* query)
{
    gool_bound* found = NULL;
    S32 min_y = NONE_Y, ceil, i;
    U32 arg;

    CalcBound(&sTestBoundObjTop, next_trans, &query->collider_bound);
    for (i = 0; i < gGoolObjectBoundCount && i < GOOL_BOUND_COUNT; i++) {
        gool_bound* b = &gGoolObjectBounds[i];
        if (!b->obj || b->obj == obj || !(b->obj->status_b & GOOL_FLAG_SOLID_BOTTOM))
            continue;
        if (cMathTestBoundIntersection(&query->collider_bound, &b->bound)) {
            found = b;
            if (min_y == NONE_Y || b->bound.p1.y <= min_y)
                min_y = b->bound.p1.y;
        }
    }
    CalcBound(&sTestBoundCeil, next_trans, &query->collider_bound);
    ceil = FindCeilY(query, &query->collider_bound, 2, 1, NONE_Y);
    if (IsZone(obj->zone) && (ZoneHeader(obj->zone)->flags & ZONE_FLAG_SOLID_TOP)) {
        cVec above;
        above.x = next_trans->x;
        above.y = query->collider_bound.p2.y;
        above.z = next_trans->z;
        if (!cSolidZoneFindNeighbor(gGoolCurZone, &above)) { // no zone above: the top is a ceiling
            cZoneRect* r = ZoneRect(obj->zone);
            if ((r->y << 8) < above.y)
                ceil = r->y << 8;
        }
    }
    if (min_y != NONE_Y && (ceil == NONE_Y || min_y < ceil)) {
        found->obj->status_a |= GOOL_FLAG_HIT_AT_BOTTOM;
        arg = 0x6400;
        GoolSendEvent(obj, found->obj, 0x1700, 1, &arg);
        return min_y;
    }
    return ceil;
}

static S32 StopAtZone(gool_object* obj, cVec* next_trans)
{
    cEntry* neighbor = cSolidZoneFindNeighbor(gGoolCurZone, next_trans);
    cZoneHeader* header;
    U32 arg;
    lid_t lid = CurLid();

    if (!neighbor) { // outside the current zone and its neighbors
        if (IsZone(obj->zone)) {
            cZoneRect* r = ZoneRect(obj->zone);
            S32 host_y;
            if (next_trans->y + obj->bound.p1.y < (r->y << 8) // below the zone, and not over
                && !(gGoolHost.solidFloorY            // EvilEngine ground (within ~20 m)
                     && gGoolHost.solidFloorY(obj, next_trans, next_trans->y + 0x100, next_trans->y - 0x400000, &host_y))) {
                if (lid == LID_RIPPERROO) {
                    arg = 0;
                    GoolSendEvent(NULL, obj, GOOL_EVENT_DROWN, 1, &arg);
                }
                header = ZoneHeader(obj->zone);
                if ((header->flags & ZONE_FLAG_NOT_SOLID_BOTTOM) && obj->invincibility_state != 2) {
                    arg = 0x6400;
                    GoolSendEvent(NULL, obj, GOOL_EVENT_FALL_KILL, 1, &arg);
                } else { // solid bottom
                    next_trans->y = (r->y << 8) - obj->bound.p1.y;
                    obj->floor_impact_velocity = obj->velocity.y;
                    obj->velocity.y = 0;
                    obj->status_a |= GOOL_FLAG_GROUNDLAND;
                    obj->floor_impact_stamp = gGoolFramesElapsed;
                }
            }
        }
    } else if (!IsZone(obj->zone) || obj->zone->magic != CRASH_MAGIC_HOST_ZONE) { // a host zone stays
        obj->zone = neighbor;
    }
    if (!IsZone(obj->zone))
        return -255;
    header = ZoneHeader(obj->zone);
    if ((header->flags & ZONE_FLAG_WATER) && obj->trans.y < header->water_y
        && (lid == LID_UPSTREAM || lid == LID_UPTHECREEK)) {
        arg = 0x27100;
        GoolSendEvent(NULL, obj, GOOL_EVENT_DROWN, 1, &arg);
    }
    return CRASH_SUCCESS;
}

static void TransStopAtSolid(gool_object* obj, cZoneQuery* query, const cVec* trans, const cVec* delta, cVec* next_trans)
{
    cVec adj;
    S32 floor, ceil, found, bx, bz, ax, az;

    adj.x = trans->x + delta->x;
    adj.y = trans->y + delta->y;
    adj.z = trans->z + delta->z;
    StopAtFloor(obj, trans, &adj, query, &floor);
    PlotWalls(trans, obj, query);
    bx = (((adj.x - trans->x) << 2) / 8192) + 16;
    bz = (((adj.z - trans->z) << 2) / 8192) + 16;
    found = StopAtWalls(trans, bx, bz, &ax, &az, obj, 0);
    if (found) {
        adj.x = trans->x + (((ax - 16) * 8192) >> 2);
        adj.z = trans->z + (((az - 16) * 8192) >> 2);
        // At 60 Hz steps are small; keep the exact step when the target bit was free
        // (c1 CFLAGS_EXTENSIONS fps_mode)
        if (ax == bx)
            adj.x = trans->x + delta->x;
        if (az == bz)
            adj.z = trans->z + delta->z;
    } else {
        adj.x = trans->x;
        adj.z = trans->z;
    }
    query->i++;
    if ((bx != 16 || bz != 16) && ax == bx && az == bz)
        obj->status_a |= 0x100; // not stopped by a wall
    ceil = StopAtCeil(obj, &adj, query);
    query->ceil = ceil != NONE_Y ? ceil : 0;
    if (ceil != NONE_Y && ceil < adj.y + 0x29901) {
        if (trans->y < ceil - 0x29901)
            adj.y = ceil - 0x29901;
        if (obj->velocity.y > 0)
            obj->velocity.y = 0;
        obj->status_a |= 0x80; // hit the ceiling
    }
    StopAtZone(obj, &adj);
    *next_trans = adj;
}

static void TransPullStopAtSolid(gool_object* obj, cZoneQuery* query, cVec* trans, cVec* velocity)
{
    cVec delta, max_delta, next;
    U32 mx, my, mz, max_mag;
    S32 guard = 0;

    query->i = 0;
    mx = (U32)iabs(velocity->x) / 25600;
    my = (U32)iabs(velocity->y) / 153600;
    mz = (U32)iabs(velocity->z) / 25600;
    max_mag = (U32)imax(imax((S32)mx, (S32)my), (S32)mz) + 1;
    max_delta.x = velocity->x / (S32)max_mag;
    max_delta.y = velocity->y / (S32)max_mag;
    max_delta.z = velocity->z / (S32)max_mag;
    while ((velocity->x != 0 || velocity->y != 0 || velocity->z != 0) && guard++ < 64) {
        delta = *velocity;
        if (iabs(delta.x) >= iabs(max_delta.x))
            delta.x = max_delta.x;
        if (iabs(delta.y) >= iabs(max_delta.y))
            delta.y = max_delta.y;
        if (iabs(delta.z) >= iabs(max_delta.z))
            delta.z = max_delta.z;
        TransStopAtSolid(obj, query, trans, &delta, &next);
        if (gGoolHost.solidPushOut) // EvilEngine's walls and ceilings
            gGoolHost.solidPushOut(obj, &next, &obj->velocity);
        *trans = next;
        velocity->x -= delta.x;
        velocity->y -= delta.y;
        velocity->z -= delta.z;
    }
}

void cSolidMoveStopAtSolid(gool_object* obj, cVec* velocity)
{
    cVec cur_trans, cur_velocity, next_trans, next_velocity, delta;
    lid_t lid = CurLid();
    U32 arg;

    if (!obj) {
        sBeingStopped = 0;
        return;
    }
    if (!IsZone(gGoolCurZone) && !gGoolHost.solidFloorY && !gGoolHost.solidPushOut) { // nothing solid: move freely
        obj->trans.x += velocity->x;
        obj->trans.y += velocity->y;
        obj->trans.z += velocity->z;
        return;
    }
    if (!IsZone(obj->zone) && IsZone(gGoolCurZone))
        obj->zone = gGoolCurZone;
    sLandOffset = (lid == LID_HOGWILD || lid == LID_WHOLEHOG) ? 162500 : 62500;
    cur_velocity = *velocity;
    cur_trans = obj->trans;
    if (sBeingStopped) { // supported by a surface
        if (iabs(sPrevVelocity.x - cur_velocity.x) < 10 && iabs(sPrevVelocity.y - cur_velocity.y) < 10
            && iabs(sPrevVelocity.z - cur_velocity.z) < 10) {
            cur_velocity.x = 0;
            cur_velocity.z = 0;
        }
    }
    next_velocity = cur_velocity;
    next_trans = cur_trans;
    sQuery.once = 0; // fix: the PS1 kept the last query across objects; requery per move
    TransPullStopAtSolid(obj, &sQuery, &next_trans, &next_velocity);
    delta.x = next_trans.x - cur_trans.x;
    delta.y = next_trans.y - cur_trans.y;
    delta.z = next_trans.z - cur_trans.z;
    if (!sBeingStopped && (velocity->x != 0 || velocity->z != 0)
        && iabs(delta.x) < 2 && iabs(delta.y) < 2 && iabs(delta.z) < 2) {
        sPrevVelocity = *velocity;
        sBeingStopped = 1;
    } else {
        sBeingStopped = 0;
    }
    obj->trans = next_trans;
    if (obj->status_a & 0x400) {
        arg = 0x6400;
        if (!(obj->status_a & 1) || obj->event != GOOL_EVENT_BOX_STACK_BREAK)
            GoolSendEvent(NULL, obj, obj->event, 1, &arg);
    }
}

// ----------------------------------------------------------------------------
// Box queries for EvilEngine
// ----------------------------------------------------------------------------

static S32 ForEachLeaf(cQueryState* st, U32 node, const cQueryRect* r)
{
    cBound nb;
    const cBound* box = st->box;

    if (!cSolidNodeIsSolid(node))
        return 0;
    nb.p1.x = r->x + box->p1.x;
    nb.p1.y = r->y + box->p1.y;
    nb.p1.z = r->z + box->p1.z;
    nb.p2.x = nb.p1.x + (S32)r->w;
    nb.p2.y = nb.p1.y + (S32)r->h;
    nb.p2.z = nb.p1.z + (S32)r->d;
    if (nb.p2.x <= box->p1.x || nb.p1.x >= box->p2.x || nb.p2.y <= box->p1.y || nb.p1.y >= box->p2.y
        || nb.p2.z <= box->p1.z || nb.p1.z >= box->p2.z)
        return 0;
    st->count++;
    return st->func(&nb, node, st->context);
}

S32 cSolidForEachNode(const cBound* box, cSolidNodeFunc func, void* context)
{
    S32 z, reported = 0;

    if (sZoneCount < 0)
        cSolidLevelInit();
    for (z = 0; z < sZoneCount; z++) {
        cQueryState st;
        cQueryRect n_rect, t_rect;

        if (!TestRectIntersectsBound(box, ZoneRect(sZones[z])) || !ZoneSolid(sZones[z]))
            continue;
        if (!QueryBegin(&st, sZones[z], box, &n_rect, &t_rect))
            continue;
        st.leaf = ForEachLeaf;
        st.func = func;
        st.context = context;
        QueryOctreeR(&st, ZoneRect(sZones[z])->root, n_rect, 0);
        reported += st.count;
        if (st.stop)
            break;
    }
    return reported;
}
