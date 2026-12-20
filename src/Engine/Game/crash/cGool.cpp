#include "crash/cGool.h"

#include "crash/cMath.h"
#include "crash/cPlatform.h"

// Ported from c1/src/gool.c. Function names, structure and comments follow the
// decompilation so the two can be read side by side; the PS1/PC drawing, sound, zone
// collision, memory card and debugger code is replaced by calls through gGoolHost.

// ----------------------------------------------------------------------------
// State (c1 .sdata/.sbss/.bss)
// ----------------------------------------------------------------------------

gool_globals gGoolGlobals;
gool_pad gGoolPads[2];
gool_handle gGoolHandles[GOOL_HANDLE_COUNT];
gool_handle gGoolFreeObjects;
gool_object* gGoolObjects;
gool_object* gGoolPlayer;
gool_object* gGoolCrash;
gool_object* gGoolCurObj;
U32 gGoolFramesElapsed;
U32 gGoolDrawStamp;
U32 gGoolTicksPerFrame = GOOL_TICKS_PER_FRAME;
S32 gGoolDrawCount;
cEntry* gGoolCurZone;
cEntry* gGoolObjZone;
S32 gGoolCamRotXZ;
U32 gGoolSpawns[GOOL_SPAWN_COUNT];
U16 gGoolLevelSpawns[GOOL_LEVEL_SPAWN_COUNT];
S32 gGoolRequireMain;
gool_object* gGoolNoclipObj;

struct gool_const_buf
{
    U32* buf;
    S32 idx;
};

struct gool_event_query
{
    gool_object* sender;
    U32 event;
    S32 argc;
    S32 type;
    S32 count;
    U32* argv;
};

struct gool_nearest_query
{
    U32 categories;
    gool_object* obj;
    gool_object* nearest_obj;
    S32 dist;
    U32 event;
};

struct gool_move_state
{
    S32 dir;
    S32 angle;
    S32 speed_scale;
};

struct gool_accel_state
{
    S32 accel;
    S32 max_speed;
    U32 unk;
    S32 decel;
};

static U32 sConsts[2];
static gool_const_buf sInConsts = { sConsts, 0 };
static gool_const_buf sOutConsts = { sConsts, 0 };
gool_bound gGoolObjectBounds[GOOL_BOUND_COUNT];
S32 gGoolObjectBoundCount;
static const cVec sZero = { 0, 0, 0 };

// direction pad bits (held >> 12) to direction, angle and speed scale
static const gool_move_state sMoveStates[16] = {
    { 8, 0, 0x100 },
    { 0, 0x800, 0x100 },
    { 2, 0x400, 0x100 },
    { 1, 0x600, 0x147 },
    { 4, 0, 0x100 },
    { 8, 0, 0 },
    { 3, 0x200, 0x147 },
    { 8, 0, 0 },
    { 6, 0xC00, 0x100 },
    { 7, 0xA00, 0x147 },
    { 8, 0, 0 },
    { 8, 0, 0 },
    { 5, 0xE00, 0x147 },
    { 8, 0, 0 },
    { 8, 0, 0 },
    { 8, 0, 0 }
};

static const gool_accel_state sAccelStates[7] = {
    { 0, 0x7D000, 0, 0 },
    { 0x271000, 0x96000, 0x1E, 0x271000 },
    { 0x138800, 0x96000, 0x1E, 0x9C400 },
    { 0x190000, 0xAAE60, 0xF, 0x190000 },
    { 0x271000, 0xC8000, 0x1E, 0x271000 },
    { 0x1A0AAA, 0x64000, 0x1E, 0x271000 },
    { 0xD0555, 0x64000, 0x1E, 0x9C400 }
};

static S32 GoolObjectBound(gool_object* obj);
static S32 GoolObjectColors(gool_object* obj);
static S32 GoolObjectPhysics(gool_object* obj);
static S32 GoolObjectPushFrame(gool_object* obj, S32 argc, U32 flags);

// ----------------------------------------------------------------------------
// Small helpers
// ----------------------------------------------------------------------------

#define GOOL_HEADER(obj) ((gool_header*)CRASH_ITEM((obj)->global, GOOL_ITEM_HEADER))
#define GOOL_OBJ(h) ((gool_object*)(h))

static inline void GoolObjectPush(gool_object* obj, U32 value)
{
    *(obj->sp++) = value;
}

static inline U32 GoolObjectPop(gool_object* obj)
{
    return *(--obj->sp);
}

static inline gool_object* GoolObjectGetChildren(gool_object* obj)
{
    return GOOL_ISHANDLE(obj) ? obj->handle.children : obj->children;
}

static inline void GoolObjectSetChildren(gool_object* obj, gool_object* c)
{
    if (GOOL_ISHANDLE(obj))
        obj->handle.children = c;
    else
        obj->children = c;
}

static inline gool_object* GoolObjectPrevChild(gool_object* obj, gool_object* child)
{
    gool_object* cur = GoolObjectGetChildren(obj);
    while (cur && cur->sibling != child)
        cur = cur->sibling;
    return cur;
}

void GoolObjectRemoveChild(gool_object* obj, gool_object* child)
{
    gool_object *first, *prev;

    first = GoolObjectGetChildren(obj);
    if (!first)
        return;
    if (child == first)
        GoolObjectSetChildren(obj, child->sibling);
    else if ((prev = GoolObjectPrevChild(obj, child)) != NULL)
        prev->sibling = child->sibling;
}

void GoolObjectAddChild(gool_object* obj, gool_object* child)
{
    if (child->parent)
        GoolObjectRemoveChild(child->parent, child);
    child->parent = obj;
    child->sibling = GoolObjectGetChildren(obj);
    GoolObjectSetChildren(obj, child);
}

static inline void GoolCalcBound(const cBound* b, const cVec* t, cBound* o)
{
    o->p1.x = b->p1.x + t->x;
    o->p1.y = b->p1.y + t->y;
    o->p1.z = b->p1.z + t->z;
    o->p2.x = b->p2.x + t->x;
    o->p2.y = b->p2.y + t->y;
    o->p2.z = b->p2.z + t->z;
}

static inline S32 GoolSignShift(U32 value, S32 bitlen)
{
    return (S32)(value << (32 - bitlen)) >> (32 - bitlen);
}

// Read through an operand reference. c1 (with CFLAGS_BUGFIXES) treats a null reference
// as 0; the special references (1 = invalid, 0xBF0 = double pop) are treated the same.
static inline U32 GoolDeref(const U32* p)
{
    return ((U32)p < 0x1000) ? 0 : *p;
}

static inline S32 GoolScaleTicks()
{
    return (S32)CRASH_MIN(gGoolTicksPerFrame, 102);
}

static inline U32 GoolCurLid()
{
    return gCrashNS.inited ? gCrashNS.ldat->lid : (gGoolGlobals.cur_lid_ro >> 8);
}

gool_header* GoolObjectHeader(gool_object* obj)
{
    if (!obj || obj->handle.type != GOOL_HANDLE_OBJECT || !obj->global)
        return NULL;
    return GOOL_HEADER(obj);
}

S32 GoolObjectIsAlive(gool_object* obj)
{
    return obj && obj->handle.type == GOOL_HANDLE_OBJECT;
}

// c1 OutOfRange (math.c)
static S32 GoolOutOfRange(gool_object* obj, const cVec* v1, const cVec* v2, S32 x, S32 y, S32 z)
{
    S32 dx = v1->x - v2->x;
    S32 dy = v1->y - v2->y;
    S32 dz = v1->z - v2->z;

    if (x < dx || dx < -x || y < dy || dy < -y || z < dz || dz < -z) {
        if (obj)
            obj->status_a |= GOOL_FLAG_LBOUND_INVALID;
        return 1;
    }
    return 0;
}

// Zone colors for an object; neutral colors when there is no zone (objects created
// directly by EvilEngine)
static void GoolObjectZoneColors(gool_object* obj, cEntry* zone)
{
    cZoneHeader* header;

    if (!zone)
        zone = gGoolCurZone;
    if (!zone || CRASH_ISERRORCODE(zone) || zone->type != eCrashEntry_ZDAT) {
        cPlatformMemSet(&obj->colors, 0, sizeof(obj->colors));
        obj->colors.light_mat[0] = 0x1000;
        obj->colors.light_mat[4] = 0x1000;
        obj->colors.light_mat[8] = 0x1000;
        obj->colors.color_mat[0] = 0x1000;
        obj->colors.color_mat[4] = 0x1000;
        obj->colors.color_mat[8] = 0x1000;
        obj->colors.intensity.r = 0x1000;
        obj->colors.intensity.g = 0x1000;
        obj->colors.intensity.b = 0x1000;
        return;
    }
    header = (cZoneHeader*)CRASH_ITEM(zone, 0);
    obj->colors = obj == gGoolCrash ? header->player_colors : header->object_colors;
}

// ----------------------------------------------------------------------------
// Allocation (c1 GoolInitAllocTable, GoolKillAllocTable)
// ----------------------------------------------------------------------------

S32 GoolInitAllocTable()
{
    gool_object* obj;
    S32 i;

    gGoolCrash = NULL;
    if (!gGoolPlayer)
        gGoolPlayer = (gool_object*)cPlatformAlloc(sizeof(gool_object) + 0x100, 8);
    if (!gGoolObjects)
        gGoolObjects = (gool_object*)cPlatformAlloc(sizeof(gool_object) * GOOL_OBJECT_COUNT, 8);
    if (!gGoolObjects || !gGoolPlayer)
        return CRASH_ERROR_MALLOC_FAILED;
    cPlatformMemSet(gGoolObjects, 0, sizeof(gool_object) * GOOL_OBJECT_COUNT);
    cPlatformMemSet(gGoolPlayer, 0, sizeof(gool_object));

    gGoolCurObj = NULL;
    gGoolFramesElapsed = 0;
    gGoolDrawStamp = 0;
    gGoolFreeObjects.type = GOOL_HANDLE_LIST;
    gGoolFreeObjects.children = gGoolObjects;
    for (i = 0; i < GOOL_OBJECT_COUNT; i++) {
        obj = &gGoolObjects[i];
        obj->handle.type = GOOL_HANDLE_FREE;
        obj->parent = GOOL_OBJ(&gGoolFreeObjects);
        obj->children = NULL;
        obj->sibling = i < GOOL_OBJECT_COUNT - 1 ? &gGoolObjects[i + 1] : NULL;
    }
    for (i = 0; i < GOOL_HANDLE_COUNT; i++) {
        gGoolHandles[i].type = GOOL_HANDLE_LIST;
        gGoolHandles[i].children = NULL;
    }
    gGoolPlayer->handle.type = GOOL_HANDLE_FREE;
    gGoolPlayer->parent = NULL;
    gGoolPlayer->sibling = NULL;
    gGoolPlayer->children = NULL;
    return CRASH_SUCCESS;
}

S32 GoolKillAllocTable()
{
    S32 i;

    for (i = 0; i < GOOL_HANDLE_COUNT; i++) {
        gGoolHandles[i].type = GOOL_HANDLE_LIST;
        gGoolHandles[i].children = NULL;
    }
    cPlatformFree(gGoolObjects);
    cPlatformFree(gGoolPlayer);
    gGoolObjects = NULL;
    gGoolPlayer = NULL;
    gGoolCrash = NULL;
    return CRASH_SUCCESS;
}

S32 GoolInitLid()
{
    if (!gCrashNS.inited)
        return CRASH_ERROR;
    gGoolGlobals.cur_lid_ro = gCrashNS.ldat->lid << 8;
    return gCrashNS.ldat->magic ? CRASH_SUCCESS : CRASH_ERROR;
}

// c1 LevelInitGlobals
void GoolInitGlobals()
{
    cPlatformMemSet(&gGoolGlobals, 0, sizeof(gGoolGlobals));
    gGoolGlobals.cur_map_level = 99;
    gGoolGlobals.saved_title_state = -1;
    gGoolGlobals.title_state = 7;
    gGoolGlobals.sfx_vol = 255;
    gGoolGlobals.mus_vol = 255;
    gGoolGlobals.init_life_count = 4 << 8;
    gGoolGlobals.level_count = 1;
    gGoolGlobals.saved_level_count = 1;
    gGoolGlobals.game_state = GOOL_GAME_STATE_PLAYING;
    gGoolGlobals.cur_display_flags = GOOL_FLAG_DISPLAY_WORLDS | GOOL_FLAG_DISPANIM_OBJECTS | GOOL_FLAG_CAM_UPDATE;
    gGoolGlobals.next_display_flags = gGoolGlobals.cur_display_flags;
    GoolResetGlobals(1);
}

// c1 LevelResetGlobals
void GoolResetGlobals(S32 flag)
{
    if (!flag)
        return;
    gGoolGlobals.checkpoint_id = -1;
    gGoolGlobals.death_count = 0;
    gGoolGlobals.respawn_count = 0;
    gGoolGlobals.health = 0;
    gGoolGlobals.fruit_count = 0;
    gGoolGlobals.cortex_count = 0;
    gGoolGlobals.brio_count = 0;
    gGoolGlobals.tawna_count = 0;
    gGoolGlobals.levels_unlocked = 1;
    gGoolGlobals.item_pool1 = 0;
    gGoolGlobals.item_pool2 = 0;
    gGoolGlobals.is_first_zone = 1;
    gGoolGlobals.cur_map_level = 99;
    gGoolGlobals.level_count = 1;
    gGoolGlobals.saved_item_pool1 = 0;
    gGoolGlobals.saved_item_pool2 = 0;
    gGoolGlobals.saved_level_count = 1;
    gGoolGlobals.life_count = gGoolGlobals.init_life_count;
    cPlatformMemSet(gGoolLevelSpawns, 0, sizeof(gGoolLevelSpawns));
    if (gGoolHost.levelResetGlobals)
        gGoolHost.levelResetGlobals();
}

void GoolInitLevelSpawns(lid_t lid)
{
    U16* level_spawn;

    for (level_spawn = gGoolLevelSpawns; *level_spawn; level_spawn++) {
        if (lid == (U32)(*level_spawn >> 9))
            gGoolSpawns[*level_spawn & 0x1FF] |= 8;
    }
}

S32 GoolExecIndex(eid_t eid)
{
    S32 i;

    if (!gCrashNS.inited)
        return -1;
    for (i = 0; i < CRASH_NSD_EXEC_COUNT; i++) {
        U32 v = gCrashNS.ldat->exec_map[i];
        if (v == eid)
            return i;
        if (v != CRASH_EID_NONE && !CRASH_REF_IS_EID(v) && ((cNSPte*)v)->eid == eid)
            return i;
    }
    return -1;
}

// ----------------------------------------------------------------------------
// Paths (c1 GoolObjectOrientOnPath)
// ----------------------------------------------------------------------------

S32 GoolObjectOrientOnPath(gool_object* obj, S32 progress, cVec* loc)
{
    cZoneEntity* entity;
    const cVec* zone_loc;
    cVec host_loc, loc_next, dir;
    cZoneEntityPathPoint *path_pt, *next_pt;
    S32 type, idx, path_length, scale, fractional, idx_next;
    U32 status_a, status_b;
    S32 x, z, dist_xz, proj, proj_part;
    cVec* trans;
    cVec dist_obj, dot;

    if (!obj || !obj->entity)
        return CRASH_ERROR;
    entity = obj->entity;
    type = entity->parent_zone ? entity->parent_zone->type : 0;
    if (type == eCrashEntry_ZDAT) {
        cZoneRect* rect = (cZoneRect*)CRASH_ITEM(entity->parent_zone, 1);
        zone_loc = (const cVec*)&rect->x;
        scale = 2;
    } else if (!entity->parent_zone && gGoolHost.entityPathBase) { // EvilEngine: the host's own
        gGoolHost.entityPathBase(entity, &host_loc, &scale);
        zone_loc = &host_loc;
    } else { // mdat entity
        zone_loc = &sZero;
        scale = 0;
    }

    path_length = entity->path_length;
    idx = CRASH_ABS(progress) >> 8;
    fractional = progress & 0xFF;
    path_pt = &entity->path_points[idx];
    if (idx == path_length - 1 && idx) { // at the last point, and more than 1 point?
        fractional = (progress & 0xFF) + 0x100;
        path_pt = &entity->path_points[path_length - 2];
    }
    loc->x = ((path_pt->x << scale) + zone_loc->x) << 8;
    loc->y = ((path_pt->y << scale) + zone_loc->y) << 8;
    loc->z = ((path_pt->z << scale) + zone_loc->z) << 8;
    next_pt = path_pt + 1;
    if (path_length == 1)
        return 1;
    loc_next.x = ((next_pt->x << scale) + zone_loc->x) << 8;
    loc_next.y = ((next_pt->y << scale) + zone_loc->y) << 8;
    loc_next.z = ((next_pt->z << scale) + zone_loc->z) << 8;
    dir.x = loc_next.x - loc->x;
    dir.y = loc_next.y - loc->y;
    dir.z = loc_next.z - loc->z;
    trans = &obj->trans;

    if (obj->status_b & GOOL_FLAG_ORIENT_ON_PATH) {
        // project the vector from the path point to the object onto the path direction
        dist_xz = cMathSqrt((dir.x >> 8) * (dir.x >> 8) + (dir.z >> 8) * (dir.z >> 8));
        if (dist_xz == 0)
            return CRASH_ERROR;
        dist_obj.x = trans->x - loc->x;
        dist_obj.z = trans->z - loc->z;
        dot.x = (dist_obj.x >> 4) * (dir.x >> 4);
        dot.z = (dist_obj.z >> 4) * (dir.z >> 4);
        proj = (dot.x + dot.z) / (dist_xz * dist_xz);
        if (proj >= 0x100) { // past the next point?
            idx_next = idx + 1;
            if (idx < path_length - 1)
                return GoolObjectOrientOnPath(obj, idx_next << 8, loc);
        }
        proj_part = (dot.x + dot.z) / dist_xz;
        x = CRASH_ABS((((proj_part >> 4) * (dir.x >> 4)) / dist_xz) - dist_obj.x);
        z = CRASH_ABS((((proj_part >> 4) * (dir.z >> 4)) / dist_xz) - dist_obj.z);
        obj->misc_c.y = z < x ? x + z / 2 : z + x / 2;
        if (obj->misc_c.y > obj->_154 || proj >= 0x100 || (proj < 0 && idx == 0))
            obj->status_a |= GOOL_FLAG_INVALID_PATH;
        if (dir.z * (trans->x >> 8) - dir.x * (trans->z >> 8)
            - (loc->x >> 8) * loc_next.z + (loc->z >> 8) * loc_next.x < 0)
            obj->misc_c.y = -obj->misc_c.y;
    }

    status_a = obj->status_a;
    if (obj->path_progress >= 0 && idx < entity->path_length - 1)
        obj->status_a &= ~GOOL_FLAG_TOWARD_GOAL;
    else
        obj->status_a |= GOOL_FLAG_TOWARD_GOAL;
    if ((status_a & GOOL_FLAG_TOWARD_GOAL) == (obj->status_a & GOOL_FLAG_TOWARD_GOAL)
        || (obj->status_a & GOOL_FLAG_CHANGE_PATH_DIR))
        obj->status_a &= ~GOOL_FLAG_CHANGE_PATH_DIR;
    else
        obj->status_a |= GOOL_FLAG_CHANGE_PATH_DIR;

    status_a = obj->status_a;
    status_b = obj->status_b;
    if (status_b & GOOL_FLAG_TRACK_PATH_SIGN) {
        if ((status_b & GOOL_FLAG_TRACK_PATH_ROT) && (status_a & GOOL_FLAG_TOWARD_GOAL))
            obj->target_rot.x = cMathAtan2(-dir.x, -dir.z);
        else
            obj->target_rot.x = cMathAtan2(dir.x, dir.z);
    }
    if (status_b & 0x800) {
        if (CRASH_ABS(dir.z) < CRASH_ABS(dir.x))
            z = CRASH_ABS(dir.x) + CRASH_ABS(dir.z) / 2;
        else
            z = CRASH_ABS(dir.z) + CRASH_ABS(dir.x) / 2;
        if (status_b & GOOL_FLAG_TRACK_PATH_SIGN) {
            obj->rot.z = cMathAtan2(dir.x, dir.z);
            obj->target_rot.y = -cMathAtan2(dir.y, z);
        } else {
            obj->rot.z = cMathAtan2(-dir.x, -dir.z);
            obj->target_rot.y = cMathAtan2(dir.y, z);
        }
    }

    // interpolate between this point and the next by the fractional progress
    loc->x += (dir.x * fractional) >> 8;
    loc->y += (dir.y * fractional) >> 8;
    loc->z += (dir.z * fractional) >> 8;
    return path_length;
}

// ----------------------------------------------------------------------------
// Trees
// ----------------------------------------------------------------------------

S32 GoolObjectTraverseTreePreorder(gool_object* obj, gool_ifnptr_t func, S32 arg)
{
    gool_object *child, *sibling;
    S32 res;

    res = func(obj, arg);
    if (res == CRASH_ERROR_INVALID_RETURN) {
        GoolObjectKill(obj, 0);
        return CRASH_ERROR_INVALID_RETURN;
    }
    child = obj->children;
    while (child) {
        if (GOOL_ISFREEOBJECT(child))
            break;
        sibling = child->sibling;
        GoolObjectTraverseTreePreorder(child, func, arg);
        child = sibling;
    }
    return res;
}

S32 GoolObjectTraverseTreePostorder(gool_object* obj, gool_ifnptr_t func, S32 arg)
{
    gool_object *child, *sibling;
    S32 res;

    child = obj->children;
    while (child) {
        sibling = child->sibling;
        res = GoolObjectTraverseTreePostorder(child, func, arg);
        child = sibling;
        if (res == CRASH_ERROR_INVALID_RETURN)
            GoolObjectKill(obj, 0);
    }
    return func(obj, arg);
}

S32 GoolObjectSearchTree(gool_object* obj, gool_ifnptr_t func, S32 arg)
{
    gool_object *child, *sibling;
    S32 res;

    if (!obj)
        return 0;
    if (!GOOL_ISHANDLE(obj)) {
        res = func(obj, arg);
        if (res)
            return res;
    }
    child = GoolObjectGetChildren(obj);
    res = 0;
    while (!res && child) {
        sibling = child->sibling;
        res = GoolObjectSearchTree(child, func, arg);
        child = sibling;
    }
    return res;
}

S32 GoolObjectHandleTraverseTreePreorder(gool_object* obj, gool_ifnptr_t func, S32 arg)
{
    gool_object *child, *sibling, *grandchild, *next_grandchild;
    S32 res;

    child = GoolObjectGetChildren(obj);
    while (child) {
        sibling = child->sibling;
        res = func(child, arg);
        if (res == CRASH_ERROR_INVALID_RETURN) {
            GoolObjectKill(child, 0);
        } else {
            grandchild = child->children;
            while (grandchild) {
                if (GOOL_ISFREEOBJECT(grandchild))
                    break;
                next_grandchild = grandchild->sibling;
                GoolObjectTraverseTreePreorder(grandchild, func, arg);
                grandchild = next_grandchild;
            }
        }
        child = sibling;
    }
    return CRASH_SUCCESS;
}

S32 GoolObjectHandleTraverseTreePostorder(gool_object* obj, gool_ifnptr_t func, S32 arg)
{
    gool_object *child, *sibling, *grandchild, *next_grandchild;
    S32 res;

    child = GoolObjectGetChildren(obj);
    while (child) {
        grandchild = child->children;
        sibling = child->sibling;
        while (grandchild) {
            next_grandchild = grandchild->sibling;
            res = GoolObjectTraverseTreePostorder(grandchild, func, arg);
            if (res == CRASH_ERROR_INVALID_RETURN)
                GoolObjectKill(child, 0);
            grandchild = next_grandchild;
        }
        res = func(child, arg);
        if (res == CRASH_ERROR_INVALID_RETURN)
            GoolObjectKill(obj, 0);
        child = sibling;
    }
    return CRASH_SUCCESS;
}

static S32 GoolObjectHasPidFlags(gool_object* obj, S32 pid_flags)
{
    return obj->pid_flags == (U32)pid_flags ? (S32)obj : 0;
}

static S32 GoolObjectTestStateFlags(gool_object* obj, S32 flags)
{
    return (obj->state_flags & flags) ? (S32)obj : 0;
}

gool_object* GoolFindObjectBySpawnId(U32 id)
{
    gool_object *child, *found = NULL;
    S32 i;

    if (!id || (id >> 8) >= GOOL_SPAWN_COUNT || !(gGoolSpawns[id >> 8] & 1))
        return NULL;
    for (i = GOOL_LIST_SPAWNED; i <= GOOL_LIST_ENEMIES; i++) {
        child = GoolObjectGetChildren(GOOL_OBJ(&gGoolHandles[i]));
        while (child && !found) {
            found = (gool_object*)GoolObjectSearchTree(child, GoolObjectHasPidFlags, id);
            child = child->sibling;
        }
    }
    return found;
}

static S32 GoolObjectInterruptAt(gool_object* obj, U32 addr, S32 argc, U32* argv);

// c1 GoolFindNearestObject
static S32 GoolFindNearestObject(gool_object* obj, S32 arg)
{
    gool_nearest_query* query = (gool_nearest_query*)arg;
    gool_header* header;
    gool_state *states, *state;
    U16* maps;
    S32 category, state_idx, flag;
    U32 dist, iarg;

    if (obj == query->obj || obj->handle.type != GOOL_HANDLE_OBJECT)
        return 0;
    header = GOOL_HEADER(obj);
    category = header->category >> 8;
    if (!((1 << category) & query->categories))
        return 0;
    dist = cMathApxDist(&obj->trans, &query->obj->trans);
    if ((S32)dist >= query->dist)
        return 0; // farther than the nearest so far
    if (query->event == GOOL_EVENT_NONE) {
        query->nearest_obj = obj;
        query->dist = dist;
        return 0;
    }
    maps = (U16*)CRASH_ITEM(obj->global, GOOL_ITEM_MAPS);
    state_idx = maps[query->event >> 8];
    if (state_idx == 0xFF) { // no state for this event
        if ((query->event == GOOL_EVENT_HIT
             && obj->invincibility_state != 2
             && obj->invincibility_state != 3
             && obj->invincibility_state != 4
             && !(obj->status_c & 2))
            || (query->event == GOOL_EVENT_HIT_INVINCIBLE && !(obj->state_flags & 0x800))
            || query->event == GOOL_EVENT_WIN_BOSS) {
            query->nearest_obj = obj;
            query->dist = dist;
        }
        return 0;
    }
    if (state_idx & 0x8000) { // an interrupt rather than a state
        if (query->event == GOOL_EVENT_STATUS) {
            iarg = 0x100;
            obj->interrupter = query->obj;
            GoolObjectInterruptAt(obj, state_idx, 1, &iarg);
            if (obj->ack) { // request acknowledged?
                query->nearest_obj = obj;
                query->dist = dist;
            }
        } else {
            query->nearest_obj = obj;
            query->dist = dist;
        }
        return 0;
    }
    states = (gool_state*)CRASH_ITEM(obj->global, GOOL_ITEM_STATES);
    state = &states[state_idx];
    if (obj->invincibility_state == 2 || obj->invincibility_state == 3 || obj->invincibility_state == 4)
        flag = (obj->status_c | 0x1002) & state->flags;
    else
        flag = obj->status_c & state->flags;
    if (!flag) {
        query->nearest_obj = obj;
        query->dist = dist;
    }
    return 0;
}

// ----------------------------------------------------------------------------
// Creation and destruction
// ----------------------------------------------------------------------------

static gool_object* GoolObjectAlloc(S32 flag)
{
    gool_object *free_obj, *target, *found, *cur;
    gool_handle* handle;

    for (;;) {
        free_obj = GoolObjectGetChildren(GOOL_OBJ(&gGoolFreeObjects));
        if (free_obj)
            return free_obj;
        if (!flag)
            return (gool_object*)CRASH_ERROR_OBJECT_POOL_FULL;

        // the pool is full: terminate an expendable spawned object
        handle = &gGoolHandles[GOOL_LIST_SPAWNED];
        target = handle->children;
        found = NULL;
        for (cur = target; cur && !found; cur = cur->sibling)
            found = (gool_object*)GoolObjectSearchTree(cur, GoolObjectTestStateFlags, GOOL_FLAG_EXPENDABLE_STATE);
        if (!found)
            return (gool_object*)CRASH_ERROR_OBJECT_POOL_FULL;
        GoolObjectTerminate(found, 0);
    }
}

gool_object* GoolObjectSpawn(cEntry* zone, S32 entity_idx)
{
    gool_object *obj, *near_box = NULL;
    gool_handle* handle;
    cZoneHeader* header = NULL;
    cZoneEntity* entity;
    gool_header* g_header;
    U32 id, spawn;
    S32 is_main, count, idx, res;

    if (!zone || CRASH_ISERRORCODE(zone))
        return (gool_object*)CRASH_ERROR;
    if (zone->type == eCrashEntry_ZDAT) {
        header = (cZoneHeader*)CRASH_ITEM(zone, 0);
        idx = header->paths_idx + header->path_count + entity_idx;
    } else if (zone->type == eCrashEntry_MDAT) {
        idx = 2 + entity_idx;
    } else {
        idx = entity_idx;
    }
    if (idx >= zone->item_count)
        return (gool_object*)CRASH_ERROR;
    entity = (cZoneEntity*)CRASH_ITEM(zone, idx);

    is_main = entity->group == 3
           && (entity->type == 0
               || (entity->id > 0 && entity->id < 5)
               || (entity->type == 0x2C && entity->subtype == 0)
               || entity->type == 0x30);
    if (is_main && gGoolCrash) // the main object (Crash) exists already
        return (gool_object*)CRASH_ERROR;

    if (entity->type == 0x22) { // box: find a box directly below to stack on
        cZoneEntity* prev = gGoolGlobals.prev_box_entity;
        if (prev
            && cMathAbsDiff(entity->path_points[0].x, prev->path_points[0].x) < 10
            && cMathAbsDiff(entity->path_points[0].z, prev->path_points[0].z) < 10
            && cMathAbsDiff(entity->path_points[0].y, prev->path_points[0].y + 100) < 10) {
            near_box = gGoolGlobals.prev_box;
        } else {
            gGoolGlobals.boxes_y = 0x19000;
            gGoolGlobals.prev_box = NULL;
            near_box = NULL;
        }
        gGoolGlobals.prev_box_entity = entity;
    }

    id = entity->id;
    if (id >= GOOL_SPAWN_COUNT)
        return (gool_object*)CRASH_ERROR;
    spawn = gGoolSpawns[id];
    if ((spawn & 1) || (spawn & 2)) { // spawned already, or destroyed for good
        if (entity->type == 0x22)
            gGoolGlobals.boxes_y += 0x19000;
        return (gool_object*)CRASH_ERROR;
    }

    if (is_main) {
        gGoolCrash = gGoolPlayer;
        obj = gGoolCrash;
        handle = &gGoolHandles[GOOL_LIST_MAIN];
    } else {
        obj = GoolObjectAlloc(1);
        if (CRASH_ISERRORCODE(obj))
            return obj;
        handle = &gGoolHandles[GOOL_LIST_SPAWNED];
    }
    GoolObjectAddChild(GOOL_OBJ(handle), obj);
    obj->handle.subtype = entity->group;
    res = GoolObjectInit(obj, entity->type, entity->subtype, 0, NULL);
    if (CRASH_ISERRORCODE(res)) {
        GoolObjectAddChild(GOOL_OBJ(&gGoolFreeObjects), obj);
        obj->handle.type = GOOL_HANDLE_FREE;
        if (obj == gGoolCrash)
            gGoolCrash = NULL;
        return (gool_object*)res;
    }
    gGoolSpawns[id] |= 1;
    obj->pid_flags = id << 8;
    if (zone->type == eCrashEntry_MDAT)
        zone = gGoolCurZone;
    obj->zone = zone;
    GoolObjectZoneColors(obj, zone);
    obj->entity = entity;
    obj->path_length = entity->path_length << 8;
    if (!(entity->spawn_flags & 1)) { // rotation initializer?
        obj->rot.y = entity->rot.y;
        obj->rot.x = entity->rot.x;
        obj->rot.z = entity->rot.z;
    }
    obj->mode_flags_a = ((S32)entity->init_flags_a) << 8;
    obj->mode_flags_b = ((S32)entity->init_flags_b) << 8;
    obj->mode_flags_c = ((S32)entity->init_flags_c) << 8;
    GoolObjectOrientOnPath(obj, 0, &obj->trans);
    if (obj == gGoolCrash && gGoolHost.levelSaveState)
        gGoolHost.levelSaveState(obj, 1); // save state when spawning crash

    g_header = GOOL_HEADER(obj);
    if (g_header->category == 0x300) // enemy
        GoolObjectAddChild(GOOL_OBJ(&gGoolHandles[GOOL_LIST_ENEMIES]), obj);
    if (g_header->type == 0x22) { // box
        if (near_box) {
            obj->box_link.prev = near_box;
            obj->box_link.next = NULL;
            near_box->box_link.next = obj;
        } else {
            obj->box_link.prev = NULL;
            obj->box_link.next = NULL;
        }
        obj->trans.y += 0x19000 - gGoolGlobals.boxes_y;
        gGoolGlobals.prev_box = obj;
        if (header && !(header->flags & CRASH_ZONE_FLAG_HAS_WATER)) { // location based counter
            count = ((obj->trans.z >> 4) ^ obj->trans.x) & 7;
            obj->anim_counter = count;
            if (count)
                obj->status_b |= GOOL_FLAG_STALL;
        }
    }
    return obj;
}

void GoolSpawnZoneObjects(cEntry* zone)
{
    cZoneHeader* header;
    S32 i, idx;

    if (!zone || CRASH_ISERRORCODE(zone) || zone->type != eCrashEntry_ZDAT)
        return;
    header = (cZoneHeader*)CRASH_ITEM(zone, 0);
    for (i = 0; i < (S32)header->entity_count; i++) {
        idx = header->paths_idx + header->path_count + i;
        if (idx >= zone->item_count)
            break;
        if (((cZoneEntity*)CRASH_ITEM(zone, idx))->group == 3)
            GoolObjectSpawn(zone, i);
    }
}

gool_object* GoolObjectCreate(void* parent, S32 exec, S32 subtype, S32 argc, U32* argv, S32 flag)
{
    gool_object* child;
    S32 res;

    if (!exec && !subtype) { // exec 0, subtype 0: the main object
        if (!gGoolPlayer)
            return (gool_object*)CRASH_ERROR;
        gGoolCrash = gGoolPlayer;
        child = gGoolCrash;
    } else {
        child = GoolObjectAlloc(flag);
        if (CRASH_ISERRORCODE(child))
            return child;
    }
    GoolObjectAddChild((gool_object*)parent, child);
    child->handle.subtype = 3;
    res = GoolObjectInit(child, exec, subtype, argc, argv);
    if (CRASH_ISERRORCODE(res)) {
        // c1 returned the half-initialized object; EvilEngine callers need to know
        GoolObjectAddChild(GOOL_OBJ(&gGoolFreeObjects), child);
        child->handle.type = GOOL_HANDLE_FREE;
        if (child == gGoolCrash)
            gGoolCrash = NULL;
        return (gool_object*)res;
    }
    GoolObjectZoneColors(child, child->zone);
    return child;
}

S32 GoolObjectInit(gool_object* obj, S32 exec, S32 subtype, S32 argc, U32* argv)
{
    gool_object* parent;
    gool_header* header;
    U16* maps;
    cEntry* global;
    U32* p_eid;
    S32 state, res;

    parent = obj->parent;
    obj->node = 0xFFFF;
    obj->pid_flags = 0;
    obj->entity = NULL;
    obj->path_progress = 0;
    obj->path_length = 0;
    obj->handle.type = GOOL_HANDLE_OBJECT;
    obj->misc_a.x = 0;
    obj->misc_a.y = 0;
    obj->misc_a.z = 0;
    obj->misc_b.y = 0;
    obj->misc_b.x = 0;
    obj->misc_b.z = 0;
    obj->misc_c.x = 0;
    obj->misc_c.y = 0;
    obj->misc_c.z = 0;
    obj->speed = 0;
    obj->anim_frame = 0;
    obj->ack = 0;
    obj->status_a = 0;
    obj->status_c = 0;
    obj->status_b = 0;
    obj->invincibility_state = 0;
    obj->size = 0;
    obj->floor_impact_stamp = 0;
    obj->hotspot_size = 0;
    obj->voice_id = (U32)-2;
    if (parent && parent->handle.type == GOOL_HANDLE_OBJECT) {
        obj->zone = parent->zone;
        obj->trans = parent->trans;
        obj->rot = parent->rot;
        obj->scale = parent->scale;
    } else {
        obj->zone = NULL;
        obj->rot.y = 0;
        obj->rot.x = 0;
        obj->rot.z = 0;
        obj->scale.x = 0x1000;
        obj->scale.y = 0x1000;
        obj->scale.z = 0x1000;
    }
    if (!gCrashNS.inited || exec < 0 || exec >= CRASH_NSD_EXEC_COUNT)
        return CRASH_ERROR;
    p_eid = &gCrashNS.ldat->exec_map[exec];
    if (exec == 4 || exec == 5 || exec == 29)
        obj->zone = NULL;
    if (exec == 0)
        obj->cam_zoom = 0;
    if (obj->handle.subtype != 3 || *p_eid == CRASH_EID_NONE)
        return CRASH_ERROR;
    global = NSOpen(p_eid, 1, 0);
    obj->global = global;
    if (CRASH_ISERRORCODE(global) || !global || global->type != eCrashEntry_GOOL)
        return CRASH_ERROR;
    obj->self = obj;
    obj->collider = NULL;
    obj->creator = NULL;
    obj->interrupter = NULL;
    obj->subtype = subtype;
    obj->anim_seq = NULL;
    obj->once_p = NULL;
    obj->player = gGoolPlayer;
    header = GOOL_HEADER(obj);
    maps = (U16*)CRASH_ITEM(global, GOOL_ITEM_MAPS);
    state = maps[header->subtype_map_idx + subtype];
    if (state == 0xFF)
        return CRASH_ERROR_INVALID_STATE;
    res = GoolObjectChangeState(obj, state, argc, argv);
    if (CRASH_ISERRORCODE(res))
        return CRASH_ERROR;
    return CRASH_SUCCESS;
}

S32 GoolObjectKill(gool_object* obj, S32 sig)
{
    gool_object *child, *next, *children;
    U32 idx;

    // Crash himself is only ever killed on the title screen, where the main object is
    // reused for each title card
    if (!obj || (obj == gGoolCrash && gCrashNS.inited && gCrashNS.ldat->lid != 0x19))
        return CRASH_SUCCESS;
    if (obj->handle.type != GOOL_HANDLE_OBJECT)
        return CRASH_SUCCESS;
    if (sig)
        GoolSendEvent(NULL, obj, GOOL_EVENT_TERMINATE, 0, NULL);
    child = GoolObjectGetChildren(obj);
    while (child) { // terminate descendants
        next = child->sibling;
        GoolObjectKill(child, sig);
        child = next;
    }
    if (gGoolHost.voiceFree)
        gGoolHost.voiceFree(obj);
    idx = obj->pid_flags >> 8;
    if (idx < GOOL_SPAWN_COUNT)
        gGoolSpawns[idx] &= ~1;
    if (gGoolHost.objectKilled)
        gGoolHost.objectKilled(obj);
    obj->handle.type = GOOL_HANDLE_FREE;
    if (obj == gGoolCrash) {
        children = GoolObjectGetChildren(GOOL_OBJ(&gGoolFreeObjects));
        GoolObjectAddChild(GOOL_OBJ(&gGoolFreeObjects), obj);
        GoolObjectSetChildren(GOOL_OBJ(&gGoolFreeObjects), children);
        gGoolPlayer->parent = NULL;
        gGoolPlayer->children = NULL;
        gGoolPlayer->sibling = NULL;
        gGoolCrash = NULL;
    } else {
        GoolObjectAddChild(GOOL_OBJ(&gGoolFreeObjects), obj); // back to the free list
    }
    return CRASH_SUCCESS;
}

static S32 GoolZoneObjectTerminate(gool_object* obj, S32 arg)
{
    cEntry* zone = (cEntry*)arg;
    cEntry* old_zone;

    if (obj->handle.type == GOOL_HANDLE_FREE || obj->zone != zone
        || (obj->status_b & 0x1000000) || (obj->state_flags & GOOL_FLAG_NOTERM_STATE))
        return CRASH_SUCCESS;
    if (gGoolHost.zoneKeep && gGoolHost.zoneKeep(obj)) // EvilEngine: placed by the scene, not a zone
        return CRASH_SUCCESS;
    old_zone = obj->zone;
    GoolSendEvent(NULL, obj, GOOL_EVENT_TERMINATE, 0, NULL);
    if (obj->zone == old_zone || (S32)gGoolObjZone == -1)
        return GoolObjectKill(obj, 0);
    return CRASH_SUCCESS;
}

S32 GoolObjectTerminate(gool_object* obj, S32)
{
    return GoolObjectKill(obj, 1);
}

void GoolZoneObjectsTerminate(cEntry* zone)
{
    S32 i;
    for (i = 0; i < GOOL_HANDLE_COUNT; i++)
        GoolObjectHandleTraverseTreePostorder(GOOL_OBJ(&gGoolHandles[i]), GoolZoneObjectTerminate, (S32)zone);
}

// ----------------------------------------------------------------------------
// Bounds
// ----------------------------------------------------------------------------

static void GoolObjectLocalBound(gool_object* obj, cVec* scale)
{
    gool_anim* anim;
    cVec scale_abs;

    if (!obj->anim_seq)
        return;
    anim = obj->anim_seq;
    scale_abs = *scale;
    scale_abs.x = CRASH_ABS(scale_abs.x); // don't flip in x for negative scales
    if (anim->type == GOOL_ANIM_TYPE_VTX) {
        cEntry* svtx = NSLookup(&anim->eid);
        cSvtxFrame* frame;
        cBound bnd;
        S32 frame_idx = obj->anim_frame >> 8;

        if (CRASH_ISERRORCODE(svtx) || frame_idx >= svtx->item_count)
            return;
        frame = (cSvtxFrame*)CRASH_ITEM(svtx, frame_idx);
        bnd = *(cBound*)&frame->bound_x1;
        if (obj == gGoolCrash) { // recenter Crash's box for collision
            bnd.p1.x += frame->col_x;
            bnd.p1.y += frame->col_y;
            bnd.p1.z += frame->col_z;
            bnd.p2.x += frame->col_x;
            bnd.p2.y += frame->col_y;
            bnd.p2.z += frame->col_z;
        }
        obj->bound.p1.x = ((bnd.p1.x >> 8) * scale_abs.x) >> 4;
        obj->bound.p1.y = ((bnd.p1.y >> 8) * scale_abs.y) >> 4;
        obj->bound.p1.z = ((bnd.p1.z >> 8) * scale_abs.z) >> 4;
        obj->bound.p2.x = ((bnd.p2.x >> 8) * scale_abs.x) >> 4;
        obj->bound.p2.y = ((bnd.p2.y >> 8) * scale_abs.y) >> 4;
        obj->bound.p2.z = ((bnd.p2.z >> 8) * scale_abs.z) >> 4;
    } else { // a 25x25x25 box
        obj->bound.p1.x = -((scale_abs.x * 200) >> 4);
        obj->bound.p1.y = -((scale_abs.y * 200) >> 4);
        obj->bound.p1.z = -((scale_abs.z * 200) >> 4);
        obj->bound.p2.x = (scale_abs.x * 200) >> 4;
        obj->bound.p2.y = (scale_abs.y * 200) >> 4;
        obj->bound.p2.z = (scale_abs.z * 200) >> 4;
    }
    obj->scale = *scale;
}

static void GoolObjectGetBound(gool_object* obj, gool_bound* bound)
{
    gool_anim* anim = obj->anim_seq;
    S32 frame_idx = obj->anim_frame >> 8;

    bound->obj = obj;
    if (obj->status_a & GOOL_FLAG_LBOUND_INVALID) { // local bound needs recalculating
        GoolObjectLocalBound(obj, &obj->scale);
        obj->status_a &= ~GOOL_FLAG_LBOUND_INVALID;
    }
    if (anim && anim->type == GOOL_ANIM_TYPE_VTX) {
        cEntry* en = NSLookup(&anim->eid);
        if (!CRASH_ISERRORCODE(en) && frame_idx < en->item_count) {
            cSvtxFrame* frame = (cSvtxFrame*)CRASH_ITEM(en, frame_idx);
            cVec trans;
            S32 rot_x = CRASH_ANGLE12(obj->rot.x);

            if (rot_x == 0 && obj->scale.x == 0x1000) { // facing forward at 1:1
                trans.x = obj->trans.x + frame->col_x;
                trans.y = obj->trans.y + frame->col_y;
                trans.z = obj->trans.z + frame->col_z;
            } else {
                cMathGoolTransform((cVec*)&frame->col_x, &obj->trans, &obj->rot, &obj->scale, &trans);
            }
            if ((U32)(rot_x - 0x200) > 0xC00) { // 315 to 45 degrees
                bound->bound.p1.x = trans.x + obj->bound.p1.x;
                bound->bound.p1.y = trans.y + obj->bound.p1.y;
                bound->bound.p1.z = trans.z + obj->bound.p1.z;
                bound->bound.p2.x = trans.x + obj->bound.p2.x;
                bound->bound.p2.y = trans.y + obj->bound.p2.y;
                bound->bound.p2.z = trans.z + obj->bound.p2.z;
            } else if (rot_x < 0x600) { // 45 to 135
                bound->bound.p1.x = trans.x + obj->bound.p1.z;
                bound->bound.p1.y = trans.y + obj->bound.p1.y;
                bound->bound.p1.z = trans.z - obj->bound.p2.x;
                bound->bound.p2.x = trans.x + obj->bound.p2.z;
                bound->bound.p2.y = trans.y + obj->bound.p2.y;
                bound->bound.p2.z = trans.z - obj->bound.p1.x;
            } else if (rot_x < 0xA00) { // 135 to 225
                bound->bound.p1.x = trans.x + obj->bound.p1.x;
                bound->bound.p1.y = trans.y + obj->bound.p1.y;
                bound->bound.p1.z = trans.z - obj->bound.p2.z;
                bound->bound.p2.x = trans.x + obj->bound.p2.x;
                bound->bound.p2.y = trans.y + obj->bound.p2.y;
                bound->bound.p2.z = trans.z - obj->bound.p1.z;
            } else { // 225 to 315
                bound->bound.p1.x = trans.x - obj->bound.p2.z;
                bound->bound.p1.y = trans.y + obj->bound.p1.y;
                bound->bound.p1.z = trans.z + obj->bound.p1.x;
                bound->bound.p2.x = trans.x - obj->bound.p1.z;
                bound->bound.p2.y = trans.y + obj->bound.p2.y;
                bound->bound.p2.z = trans.z + obj->bound.p2.x;
            }
            return;
        }
    }
    GoolCalcBound(&obj->bound, &obj->trans, &bound->bound);
}

static inline S32 GoolObjectBoundCanUpdate(gool_object* obj)
{
    if (!gGoolCrash)
        return 1;
    return obj->anim_stamp == gGoolCrash->anim_stamp;
}

// EvilEngine: obj's bound in the world as it stands now (zGoolCollide's per-frame list, which runs
// while positions are smoothed: the local bound is left for the object's own update to redo)
void GoolObjectWorldBound(gool_object* obj, cBound* out)
{
    gool_bound b;
    U32 invalid = obj->status_a & GOOL_FLAG_LBOUND_INVALID;

    obj->status_a &= ~GOOL_FLAG_LBOUND_INVALID;
    GoolObjectGetBound(obj, &b);
    obj->status_a |= invalid;
    *out = b.bound;
}

static S32 GoolObjectBound(gool_object* obj)
{
    static gool_bound overflow;
    gool_bound* bound;
    cBound crash_bound;

    bound = gGoolObjectBoundCount < GOOL_BOUND_COUNT ? &gGoolObjectBounds[gGoolObjectBoundCount++] : &overflow;
    GoolObjectGetBound(obj, bound);
    if (gGoolCrash && obj != gGoolCrash && GoolObjectBoundCanUpdate(obj)) { // same frame as crash?
        GoolCalcBound(&gGoolCrash->bound, &gGoolCrash->trans, &crash_bound);
        if (cMathTestBoundIntersection(&crash_bound, &bound->bound))
            GoolCollide(obj, &bound->bound, gGoolCrash, &crash_bound);
        else
            obj->collider = NULL;
    }
    return 0;
}

// ----------------------------------------------------------------------------
// Per-frame update
// ----------------------------------------------------------------------------

static void GoolPadUpdate()
{
    S32 i;

    for (i = 0; i < 2; i++) {
        gool_pad* pad = &gGoolPads[i];
        pad->held_prev2 = pad->held_prev;
        pad->tapped_prev = pad->tapped;
        pad->held_prev = pad->held;
        pad->held = gGoolHost.padRead ? (gGoolHost.padRead(i) & 0xFFFF) : 0;
        if (pad->held & GOOL_PAD_UP) // up held: ignore down
            pad->held &= 0xBFFF;
        if (pad->held & GOOL_PAD_LEFT) // left held: ignore right
            pad->held &= 0xDFFF;
        pad->tapped = (~pad->held_prev & pad->held) & 0xF9FF; // not held last frame (not L3/R3)
    }
}

void GoolFrame(S32 animate)
{
    gGoolGlobals.cur_display_flags = gGoolGlobals.next_display_flags;
    gGoolDrawStamp += gGoolTicksPerFrame;
    gGoolDrawCount++;
    if (!gGoolCrash)
        GoolPadUpdate(); // c1 reads the pads when it updates Crash
    GoolUpdateObjects(animate);
}

void GoolUpdateObjects(S32 flag)
{
    S32 i;

    gGoolObjectBoundCount = 0;
    if (gGoolHost.stepBegin)
        gGoolHost.stepBegin(); // EvilEngine: what's solid this frame
    gGoolGlobals.draw_count_ro = gGoolDrawCount;
    gGoolGlobals.ticks_cur_frame = gGoolTicksPerFrame;
    gGoolFramesElapsed = gGoolDrawStamp / GOOL_TICKS_PER_FRAME;
    if (!gGoolCrash && gGoolRequireMain)
        return;
    for (i = 0; i < GOOL_HANDLE_COUNT; i++)
        GoolObjectHandleTraverseTreePreorder(GOOL_OBJ(&gGoolHandles[i]), GoolObjectUpdate, flag);
}

static S32 GoolCategoryFlag(gool_object* obj, U32 c1, U32 c2, U32 c356, U32 c4)
{
    gool_header* header = GOOL_HEADER(obj);
    U32 f = gGoolGlobals.cur_display_flags;

    switch (header->category) {
    case 0x100: return f & c1;
    case 0x200: return f & c2;
    case 0x300:
    case 0x500:
    case 0x600: return f & c356;
    case 0x400: return f & c4;
    default: return 0;
    }
}

S32 GoolObjectUpdate(gool_object* obj, S32 flag)
{
    gool_state_ref response;
    U32 status_b, top, timestamp, wait, elapsed_since;
    S32 animate, display, res;
    U32 f = gGoolGlobals.cur_display_flags;

    if (obj->handle.subtype != 3 || obj->handle.type != GOOL_HANDLE_OBJECT)
        return CRASH_SUCCESS;
    if (obj == gGoolCrash)
        GoolPadUpdate();
    gGoolCurObj = obj;
    status_b = obj->status_b;

    if (!(f & GOOL_FLAG_ANIMATE)) {
        animate = 0;
    } else if (((status_b & GOOL_FLAG_FORCE_UPDATE) || (obj->state_flags & GOOL_FLAG_MENUTEXT_STATE))
               && (f & GOOL_FLAG_FORCE_ANIM_MENUS)) {
        animate = 1;
    } else {
        gool_header* header = GOOL_HEADER(obj);
        animate = GoolCategoryFlag(obj, GOOL_FLAG_ANIMATE_C1, GOOL_FLAG_ANIMATE_C2, GOOL_FLAG_ANIMATE_C356, GOOL_FLAG_ANIMATE_C4);
        if (header->category == 0x200 && header->type == 4 && (obj->subtype == 4 || obj->subtype == 7))
            flag = 1;
    }

    if (obj == gGoolNoclipObj)
        animate = 0; // flying free: the host moves it, its code waits (it's still drawn)

    if (animate && flag) {
        if ((status_b & GOOL_FLAG_STALL) && obj->anim_counter != 0) {
            obj->anim_counter--; // count down while stalled
            if (obj->anim_counter == 0)
                obj->status_b &= ~GOOL_FLAG_STALL;
        } else {
            obj->anim_stamp = gGoolFramesElapsed;
            if ((status_b & GOOL_FLAG_COLLIDABLE) && GoolObjectBoundCanUpdate(obj))
                GoolObjectBound(obj);
            if (obj->tp) { // trans block
                GoolObjectPushFrame(obj, 0, 0xFFFF);
                obj->pc = obj->tp;
                res = GoolObjectInterpret(obj, GOOL_FLAG_SUSPEND_ON_RET | GOOL_FLAG_SUSPEND_ON_RETLNK, &response);
                if (CRASH_ISERRORCODE(res))
                    return res;
            }
            if (obj->handle.type != GOOL_HANDLE_OBJECT)
                return CRASH_SUCCESS; // killed itself
            top = *(obj->sp - 1); // the wait tag
            timestamp = top & 0x00FFFFFF;
            wait = (top & 0xFF000000) >> 24;
            elapsed_since = (gGoolFramesElapsed - timestamp) & 0x00FFFFFF;
            if (elapsed_since >= wait) { // waited long enough
                obj->sp--;
                res = GoolObjectInterpret(obj, GOOL_FLAG_SUSPEND_ON_ANIM, &response);
                if (CRASH_ISERRORCODE(res))
                    return res;
            }
            if (obj->handle.type != GOOL_HANDLE_OBJECT)
                return CRASH_SUCCESS;
            GoolObjectColors(obj);
            GoolObjectPhysics(obj);
            obj->status_a &= ~GOOL_FLAG_FIRST_FRAME;
        }
    }

    if (!obj->anim_seq || (status_b & GOOL_FLAG_INVISIBLE) || !(f & GOOL_FLAG_DISPLAY)) {
        gGoolCurObj = NULL;
        return CRASH_SUCCESS;
    }
    if (((status_b & GOOL_FLAG_FORCE_UPDATE) || (obj->state_flags & GOOL_FLAG_MENUTEXT_STATE))
        && (f & GOOL_FLAG_FORCE_DISP_MENUS))
        display = 1;
    else
        display = GoolCategoryFlag(obj, GOOL_FLAG_DISPLAY_C1, GOOL_FLAG_DISPLAY_C2, GOOL_FLAG_DISPLAY_C356, GOOL_FLAG_DISPLAY_C4);
    if (display && gGoolHost.draw)
        gGoolHost.draw(obj);
    gGoolCurObj = NULL;
    return CRASH_SUCCESS;
}

S32 GoolObjectChangeState(gool_object* obj, U32 state, S32 argc, U32* argv)
{
    cEntry *exec, *external;
    gool_header* header;
    gool_state* state_desc;
    gool_state_ref transition;
    U32 *code, *data, *once_p;
    S32 i, res;

    once_p = obj->once_p;
    if (state == 0xFF || (obj->status_b & GOOL_FLAG_STALL))
        return CRASH_ERROR_INVALID_STATE;
    obj->state = state;
    exec = obj->global;
    state_desc = &((gool_state*)CRASH_ITEM(exec, GOOL_ITEM_STATES))[state];
    obj->status_c = state_desc->status_c;
    data = (U32*)CRASH_ITEM(exec, GOOL_ITEM_DATA);
    external = NSLookup(&data[state_desc->extern_idx]);
    if (CRASH_ISERRORCODE(external) || !external)
        return CRASH_ERROR_INVALID_REF;
    obj->external = external;
    code = (U32*)CRASH_ITEM(external, GOOL_ITEM_CODE);
    obj->pc = state_desc->pc_code != 0x3FFF ? &code[state_desc->pc_code] : NULL;
    obj->ep = state_desc->pc_event != 0x3FFF ? &code[state_desc->pc_event] : NULL;
    obj->tp = state_desc->pc_trans != 0x3FFF ? &code[state_desc->pc_trans] : NULL;
    header = GOOL_HEADER(obj);
    obj->once_p = NULL;
    obj->fp = GOOL_REGS(obj);
    obj->sp = GOOL_REGS(obj) + header->init_sp;
    obj->status_a |= GOOL_FLAG_FIRST_FRAME | GOOL_FLAG_KEEP_EVENT_STACK;
    obj->state_flags = state_desc->flags;
    for (i = 0; i < argc; i++)
        GoolObjectPush(obj, argv[i]);
    GoolObjectPushFrame(obj, argc, 0xFFFF);
    if (once_p) { // a block to run once on leaving the previous state
        GoolObjectPushFrame(obj, 0, 0xFFFF);
        obj->pc = once_p;
        res = GoolObjectInterpret(obj, GOOL_FLAG_SUSPEND_ON_RET | GOOL_FLAG_SUSPEND_ON_RETLNK | GOOL_FLAG_STATUS_PRESERVE, &transition);
        if (CRASH_ISERRORCODE(res))
            return res;
    } else {
        GoolObjectPush(obj, 0);
    }
    obj->state_stamp = gGoolFramesElapsed;
    if (obj->tp && obj == gGoolCurObj) {
        GoolObjectPushFrame(obj, 0, 0xFFFF);
        obj->pc = obj->tp;
        res = GoolObjectInterpret(obj, GOOL_FLAG_SUSPEND_ON_RET | GOOL_FLAG_SUSPEND_ON_RETLNK, &transition);
        if (CRASH_ISERRORCODE(res))
            return res;
    }
    return CRASH_SUCCESS;
}

// Frames: [flags][pc][(rfp << 16) | rsp], offsets in bytes from register 0
static S32 GoolObjectPushFrame(gool_object* obj, S32 argc, U32 flags)
{
    U16 rsp, rfp;

    rsp = (U16)(obj->sp ? (U32)((U8*)obj->sp - (U8*)GOOL_REGS(obj)) - argc * 4 : 0);
    rfp = (U16)(obj->fp ? (U32)((U8*)obj->fp - (U8*)GOOL_REGS(obj)) : 0);
    obj->fp = obj->sp;
    GoolObjectPush(obj, flags);
    GoolObjectPush(obj, (U32)obj->pc);
    GoolObjectPush(obj, ((U32)rfp << 16) | rsp);
    return CRASH_SUCCESS;
}

static S32 GoolObjectPopFrame(gool_object* obj, U32* flags)
{
    U32 range;
    U16 rsp, rfp, flags_prev;

    obj->sp = obj->fp + 2;
    range = *obj->sp;
    rsp = range & 0xFFFF;
    rfp = range >> 16;
    if (!rfp) // the initial frame
        return CRASH_ERROR_INVALID_RETURN;
    obj->pc = (U32*)GoolObjectPop(obj);
    if (flags) {
        flags_prev = (U16)GoolObjectPop(obj);
        *flags = (*flags & 0xFFFF0000) | flags_prev;
    }
    obj->sp = (U32*)((U8*)GOOL_REGS(obj) + rsp);
    obj->fp = (U32*)((U8*)GOOL_REGS(obj) + rfp);
    return CRASH_SUCCESS;
}

static void GoolObjectColorByZone(gool_object* obj)
{
    cEntry* zone;

    obj->invincibility_state = 0;
    zone = obj->zone ? obj->zone : gGoolCurZone;
    if (zone && !CRASH_ISERRORCODE(zone) && zone->type == eCrashEntry_ZDAT) {
        cZoneHeader* header = (cZoneHeader*)CRASH_ITEM(zone, 0);
        obj->colors.intensity = obj == gGoolCrash ? header->player_colors.intensity : header->object_colors.intensity;
    }
}

static S32 GoolObjectColors(gool_object* obj)
{
    S32 invincibility_state = obj->invincibility_state;
    S32 elapsed_since = gGoolFramesElapsed - obj->invincibility_stamp;
    S32 mod, val;

    switch (invincibility_state) { // 3, 4 and 5 fall through to 2
    case 4:
        if (elapsed_since > 60)
            GoolObjectColorByZone(obj);
        if (obj->collider && obj->collider->handle.type == GOOL_HANDLE_OBJECT) {
            gool_header* g_header = GOOL_HEADER(obj->collider);
            if (g_header->category == 0x300) {
                U32 zero = 0;
                GoolSendEvent(obj, obj->collider, GOOL_EVENT_HIT_INVINCIBLE, 1, &zero);
            }
        }
        // fall through
    case 3:
        if (invincibility_state == 3 && elapsed_since > 451)
            GoolObjectColorByZone(obj);
        // fall through
    case 5:
        if (invincibility_state == 5 && elapsed_since > 602)
            GoolObjectColorByZone(obj);
        // fall through
    case 2:
        mod = (gGoolDrawCount % 4) << 8;
        val = mod < 0x100 ? mod + 0x7F : 0x47F - mod; // flashing: 0.5, 3.5, 2.5, 1.5
        obj->colors.intensity.r = (U16)val;
        obj->colors.intensity.g = (U16)val;
        obj->colors.intensity.b = (U16)val;
        break;
    case 6:
        if (elapsed_since > 15) {
            obj->invincibility_state = 0;
            obj->status_b |= GOOL_FLAG_DPAD_CONTROL;
        }
        break;
    case 7:
        if (elapsed_since > 15 || (obj->status_a & 1)) {
            obj->invincibility_state = 0;
            obj->status_b |= GOOL_FLAG_DPAD_CONTROL;
        }
        break;
    default:
        if (obj == gGoolCrash && (obj->status_b & 0x4000000))
            GoolObjectColorByZone(obj);
        break;
    }
    return CRASH_SUCCESS;
}

static S32 GoolObjectControlDir(gool_object* obj, S32 scale)
{
    const gool_accel_state* accel_state;
    const gool_move_state* move_state;
    U32 status_a = obj->status_a;
    U32 state_flags = obj->state_flags;
    U32 dir;
    S32 accel, decel, delta, cur_ang_xz, tgt_ang_xz;

    accel_state = &sAccelStates[0];
    if (state_flags & GOOL_FLAG_GROUND_STATE) {
        accel_state = &sAccelStates[1];
        if (status_a & 0x2000)
            accel_state = &sAccelStates[5];
    }
    if (obj->invincibility_state == 5)
        accel_state = &sAccelStates[4];
    if (state_flags & GOOL_FLAG_AIR_STATE) {
        accel_state = &sAccelStates[2];
        if (status_a & 0x2000)
            accel_state = &sAccelStates[6];
    }
    if (state_flags & GOOL_FLAG_FLING_STATE)
        accel_state = &sAccelStates[3];

    dir = (gGoolPads[0].held >> 12) & 0xF;
    move_state = &sMoveStates[dir];
    if (move_state->dir == 8) { // nothing (or nothing valid) pressed
        decel = (accel_state->decel * scale) / 1024;
        obj->speed -= decel;
        if (obj->speed < 0)
            obj->speed = 0;
        return move_state->speed_scale;
    }

    cur_ang_xz = obj->target_rot.x;
    tgt_ang_xz = CRASH_ANGLE12(move_state->angle + gGoolCamRotXZ);
    delta = CRASH_ABS(tgt_ang_xz - cur_ang_xz);
    if (delta > 0x800)
        delta = 0x1000 - delta;
    if (state_flags & GOOL_FLAG_AIR_STATE) {
        accel = ((cMathCos(delta) >> 6) * (S32)((accel_state->accel * scale) / 1024)) >> 6;
        obj->speed += accel;
        if (obj->speed <= 0x100) {
            obj->target_rot.x = tgt_ang_xz;
        } else if (delta < 0x7C8) {
            obj->target_rot.x = GoolObjectRotate((S16)cur_ang_xz, (S16)tgt_ang_xz, 0xF00, NULL);
        } else { // turning around too fast
            decel = (accel_state->decel * scale) / 1024;
            obj->speed -= decel;
            if (obj->speed < 0)
                obj->speed = 0;
        }
    } else {
        if (obj->speed <= 0x100 || delta <= 0x400) {
            obj->target_rot.x = tgt_ang_xz;
            obj->speed += (accel_state->accel * scale) / 1024;
        } else {
            obj->speed = 0;
        }
    }
    if (obj->speed > accel_state->max_speed)
        obj->speed = accel_state->max_speed;
    return move_state->speed_scale;
}

static S32 GoolObjectPhysics(gool_object* obj)
{
    cVec trans, velocity;
    U32 status_a = obj->status_a;
    U32 status_b = obj->status_b;
    S32 speed, speed_scale, tgt_ang_xz, lim;
    S32 scale = GoolScaleTicks();

    if ((status_b & GOOL_FLAG_DPAD_CONTROL) && gGoolGlobals.game_state == GOOL_GAME_STATE_PLAYING) {
        speed_scale = GoolObjectControlDir(obj, scale);
        tgt_ang_xz = obj->target_rot.x;
        speed = (obj->speed * speed_scale) >> 8;
        obj->velocity.x = ((cMathSin(tgt_ang_xz) >> 4) * speed) >> 8;
        obj->velocity.z = ((cMathCos(tgt_ang_xz) >> 4) * speed) >> 8;
    }
    if ((status_a & 1) && obj->event != 0x1200)
        obj->status_a &= 0xFFFFDFFF;
    obj->status_a &= 0xFFCAA07E;
    if (status_b & GOOL_FLAG_ROT_Y)
        obj->rot.x = GoolObjectRotate((S16)obj->rot.x, (S16)obj->target_rot.x, obj->ang_velocity_x, obj);
    if (status_b & GOOL_FLAG_ROT_Y2)
        obj->rot.x = GoolObjectRotate2((S16)obj->rot.x, (S16)obj->target_rot.x, obj->ang_velocity_x, obj);
    if (status_b & GOOL_FLAG_ROT_X)
        obj->rot.y = GoolObjectRotate((S16)obj->rot.y, (S16)obj->target_rot.y, obj->ang_velocity_y, NULL);
    if (GOOL_HEADER(obj)->type != 5) // not DoctC
        obj->collider = NULL;
    if (status_b & GOOL_FLAG_TRANS_MOTION) {
        velocity.x = (obj->velocity.x * scale) / 1024;
        velocity.y = (obj->velocity.y * scale) / 1024;
        velocity.z = (obj->velocity.z * scale) / 1024;
        if ((status_b & GOOL_FLAG_STOPPED_BY_SOLID) && gGoolHost.moveStopAtSolid) {
            obj->event = GOOL_EVENT_NONE;
            gGoolHost.moveStopAtSolid(obj, &velocity);
        } else {
            obj->trans.x += velocity.x;
            obj->trans.y += velocity.y;
            obj->trans.z += velocity.z;
        }
        status_a = obj->status_a;
        status_b = obj->status_b;
        if (status_b & GOOL_FLAG_ORIENT_ON_PATH) { // movement restricted to the path
            if (GoolObjectOrientOnPath(obj, 0, &trans) > 0) {
                obj->floor_y = trans.y;
                if (status_a & GOOL_FLAG_INVALID_PATH)
                    obj->trans = trans;
            }
        }
    }
    if (obj->status_b & 0x1000) { // limit misc_a to +/- misc_b.z
        lim = obj->misc_b.z;
        obj->misc_a.x = CRASH_LIMIT(obj->misc_a.x, -lim, lim);
        obj->misc_a.y = CRASH_LIMIT(obj->misc_a.y, -lim, lim);
        obj->misc_a.z = CRASH_LIMIT(obj->misc_a.z, -lim, lim);
    }
    if ((status_b & GOOL_FLAG_SOLID_GROUND) && obj->trans.y <= obj->floor_y) { // floor_y is solid
        obj->trans.y = obj->floor_y;
        obj->status_a |= 1;
        obj->floor_impact_stamp = gGoolFramesElapsed;
        if (obj->velocity.y < 0) {
            obj->floor_impact_velocity = obj->velocity.y;
            obj->velocity.y = 0;
        }
    }
    if (status_b & GOOL_FLAG_GRAVITY) {
        obj->velocity.y -= 4000 * scale;
        if (obj->velocity.y < -0x2EE000) // terminal velocity
            obj->velocity.y = -0x2EE000;
    }
    if ((status_b & GOOL_FLAG_COLLIDABLE) && gGoolCrash) {
        if (!GoolObjectBoundCanUpdate(obj)
            && !GoolOutOfRange(obj, &obj->trans, &gGoolCrash->trans, 0x7D000, 0xAF000, 0x7D000))
            GoolObjectBound(obj);
    }
    return 0;
}

// ----------------------------------------------------------------------------
// Operands
// ----------------------------------------------------------------------------

static inline U32* GoolTranslateGop(gool_object* obj, U32 gop, gool_const_buf* consts)
{
    gool_object* link;
    S32 val, idx;

    if (!(gop & 0x800)) { // constant pool or external register reference
        idx = gop & 0x3FF;
        if (!(gop & 0x400))
            return &((U32*)CRASH_ITEM(obj->global, GOOL_ITEM_DATA))[idx];
        return &((U32*)CRASH_ITEM(obj->external, GOOL_ITEM_DATA))[idx];
    } else if (!(gop & 0x400)) {
        if (!(gop & 0x200)) { // integer literal
            val = GoolSignShift(gop & 0x1FF, 9) << 8;
        } else if (!(gop & 0x100)) { // fraction literal
            val = GoolSignShift(gop & 0xFF, 8) << 4;
        } else if (!(gop & 0x80)) { // frame variable
            idx = GoolSignShift(gop & 0x3F, 6);
            return &obj->fp[idx];
        } else if (gop == 0xBE0) { // null
            return NULL;
        } else if (gop == 0xBF0) { // double stack pop (handled by the instruction)
            return (U32*)0xBF0;
        } else { // invalid
            return (U32*)1;
        }
        consts->idx = !consts->idx;
        consts->buf[consts->idx] = val;
        return &consts->buf[consts->idx];
    } else { // register of a linked object
        link = GOOL_LINKS(obj)[(gop >> 6) & 7];
        return link ? &GOOL_REGS(link)[gop & 0x3F] : NULL;
    }
}

static U32* GoolTranslateInGop(gool_object* obj, U32 gop)
{
    if ((gop & 0xFFF) == 0xE1F) // pop
        return --obj->sp;
    else if ((gop & 0xE00) == 0xE00) // own register
        return &GOOL_REGS(obj)[gop & 0x1FF];
    return GoolTranslateGop(obj, gop, &sInConsts);
}

static U32* GoolTranslateOutGop(gool_object* obj, U32 gop)
{
    if ((gop & 0xFFF) == 0xE1F) // push
        return obj->sp++;
    else if ((gop & 0xE00) == 0xE00)
        return &GOOL_REGS(obj)[gop & 0x1FF];
    return GoolTranslateGop(obj, gop, &sOutConsts);
}

static inline U32 GoolRegRef(gool_object* obj, U32 r)
{
    return r == 0x1F ? GoolObjectPop(obj) : GOOL_REGS(obj)[r];
}

static inline U32 GoolInA(gool_object* obj, U32 ins) { return GoolDeref(GoolTranslateInGop(obj, (ins >> 12) & 0xFFF)); }
static inline U32 GoolInB(gool_object* obj, U32 ins) { return GoolDeref(GoolTranslateInGop(obj, ins & 0xFFF)); }

#define G_OPCODE(ins) ((ins) >> 24)
#define G_OPA(ins) (((ins) >> 12) & 0xFFF)
#define G_OPB(ins) ((ins) & 0xFFF)

// c1 GoolTestControls
static S32 GoolTestControls(U32 instruction, S32 port)
{
    gool_pad* pad = &gGoolPads[port];
    U32 button_mask = instruction & 0xFFF;
    U32 test_type = (instruction >> 12) & 3;
    U32 dir_test_type = (instruction >> 14) & 3;
    U32 dir_test = (instruction >> 16) & 0xF;
    S32 inv = (instruction >> 20) & 1;
    S32 cond = 0;
    U32 dir, dir_prev;

    if (test_type == 0) {
        cond = 1;
    } else if (test_type == 1) { // tapped
        cond = (pad->tapped & 0xFFF) & button_mask;
        if (!cond) return inv;
    } else if (test_type == 2) { // held
        cond = (pad->held & 0xFFF) & button_mask;
        if (!cond) return inv;
    } else { // tapped this frame or last
        cond = button_mask & (pad->tapped | pad->tapped_prev);
        if (!cond) return inv;
    }
    cond = cond ? 1 : 0;

    if (dir_test_type == 0)
        return cond ^ inv;
    if (dir_test_type == 1) {
        U32 buttons = pad->tapped;
        if (dir_test == 9) cond = (buttons & 0x1000) != 0;
        else if (dir_test == 10) cond = (buttons & 0x2000) != 0;
        else if (dir_test == 11) cond = (buttons & 0x4000) != 0;
        else if (dir_test == 12) cond = (buttons & 0x8000) != 0;
        else {
            dir = sMoveStates[(pad->held & 0xF000) >> 12].dir;
            dir_prev = sMoveStates[(pad->held_prev & 0xF000) >> 12].dir;
            cond = dir == dir_test && dir != dir_prev;
        }
    } else if (dir_test_type == 2) {
        U32 buttons = pad->held;
        if (dir_test == 9) cond = (buttons & 0x1000) != 0;
        else if (dir_test == 10) cond = (buttons & 0x2000) != 0;
        else if (dir_test == 11) cond = (buttons & 0x4000) != 0;
        else if (dir_test == 12) cond = (buttons & 0x8000) != 0;
        else {
            dir = sMoveStates[(pad->held & 0xF000) >> 12].dir;
            cond = dir == dir_test;
        }
    } else {
        dir = sMoveStates[(pad->held & 0xF000) >> 12].dir;
        dir_prev = sMoveStates[(pad->held_prev & 0xF000) >> 12].dir;
        cond = dir == dir_test || dir_prev == dir_test;
    }
    return cond ^ inv;
}

// ----------------------------------------------------------------------------
// Instructions
// ----------------------------------------------------------------------------

static void GoolOpTriangleWave(gool_object* obj, U32 instruction)
{
    S32 *inout, step, limit, phase, next, res;

    if (G_OPA(instruction) == 0xBF0) {
        step = GoolObjectPop(obj);
        limit = GoolObjectPop(obj);
    } else {
        step = 0x100;
        limit = GoolDeref(GoolTranslateInGop(obj, G_OPA(instruction)));
    }
    inout = (S32*)GoolTranslateInGop(obj, G_OPB(instruction));
    if ((U32)inout < 0x1000)
        return;
    phase = *inout;
    if (limit >= 0) {
        next = (phase + step) < limit ? phase + step : (step * 2) - limit;
        res = CRASH_ABS(next);
    } else {
        next = limit >= (phase - step) ? -limit - (step * 2) : phase - step;
        res = -CRASH_ABS(next);
    }
    inout = (S32*)GoolTranslateOutGop(obj, G_OPB(instruction));
    if ((U32)inout >= 0x1000)
        *inout = next;
    GoolObjectPush(obj, res);
}

static void GoolOpSeekRotate(gool_object* obj, U32 instruction)
{
    S32 ang1, ang2, speed, angout;
    S32* p_ang1;

    if (G_OPA(instruction) == 0xBF0) {
        speed = GoolObjectPop(obj);
        ang2 = GoolObjectPop(obj);
    } else {
        speed = 0x100;
        ang2 = GoolDeref(GoolTranslateInGop(obj, G_OPA(instruction)));
    }
    p_ang1 = (S32*)GoolTranslateInGop(obj, G_OPB(instruction));
    if ((U32)p_ang1 >= 0x1000) {
        ang1 = *p_ang1;
        if (G_OPCODE(instruction) == 0x22)
            angout = GoolSeek(ang1, ang2, CRASH_ABS(speed));
        else
            angout = GoolObjectRotate((S16)ang1, (S16)ang2, speed, NULL);
        GoolObjectPush(obj, angout);
    } else {
        GoolObjectPush(obj, 0);
    }
}

static S32 GoolSendIfColliding(gool_object* recipient, S32 arg);

static void GoolOpMisc(gool_object* obj, U32 instruction)
{
    U32 *ptr, sop1;
    S32 sop2, link_idx;
    gool_object* link;
    cVec *src_trans, *dst_trans;

    ptr = GoolTranslateInGop(obj, G_OPB(instruction));
    if ((U32)ptr < 0x1000)
        ptr = NULL;
    sop1 = (instruction >> 20) & 0xF;
    sop2 = (S32)(instruction << 12) >> 27;
    link_idx = (instruction >> 12) & 7;
    link = GOOL_LINKS(obj)[link_idx];

    switch (sop1) {
    case 0: { // read an event argument
        U32* args;
        if (!ptr) break;
        args = (U32*)*ptr;
        GoolObjectPush(obj, args ? args[sop2] : 0);
        break;
    }
    case 1:   // distance from obj to link
    case 6: { // distance from vector to link
        cVec tmp[2];
        if (!link) { GoolObjectPush(obj, 0); break; }
        src_trans = sop1 == 6 ? (cVec*)ptr : &obj->trans;
        if (!src_trans) { GoolObjectPush(obj, 0); break; }
        dst_trans = &link->trans;
        if (sop2 & 2) { // in the XZ plane
            tmp[0] = *src_trans;
            tmp[1] = *dst_trans;
            tmp[0].y = 0;
            tmp[1].y = 0;
            src_trans = &tmp[0];
            dst_trans = &tmp[1];
        }
        GoolObjectPush(obj, (sop2 & 1) ? cMathEucDist(src_trans, dst_trans) : cMathApxDist(src_trans, dst_trans));
        break;
    }
    case 5: { // angle in XZ between the object's facing and link
        S32 lang_xz;
        if (!link) { GoolObjectPush(obj, 0); break; }
        lang_xz = cMathAngDistXZ(&obj->trans, &link->trans) - CRASH_ANGLE12(obj->rot.x);
        if (CRASH_ABS(lang_xz) >= 0x800)
            lang_xz = CRASH_ANGLE12(-lang_xz);
        GoolObjectPush(obj, lang_xz);
        break;
    }
    case 2: // angle from link to vector
        if (!link || !ptr) { GoolObjectPush(obj, 0); break; }
        if (obj->status_b & 0x200200)
            GoolObjectPush(obj, cMathAngDistXY(&link->trans, (cVec*)ptr));
        else
            GoolObjectPush(obj, cMathAngDistXZ(&link->trans, (cVec*)ptr));
        break;
    case 3: // read a link register
        if (!link || !ptr) { GoolObjectPush(obj, 0); break; }
        GoolObjectPush(obj, GOOL_REGS(link)[(*ptr >> 8) % GOOL_PROCESS_WORDS]);
        break;
    case 4: { // write a link register
        U32 data = GoolObjectPop(obj);
        if (!link || !ptr) break;
        GOOL_REGS(link)[(*ptr >> 8) % GOOL_PROCESS_WORDS] = data;
        break;
    }
    case 7: // find a spawned object by id
        if (!ptr) break;
        GoolObjectPush(obj, (U32)GoolFindObjectBySpawnId(*ptr));
        break;
    case 8: { // set/clear spawn bit 2 (destroyed for good)
        U32 id;
        if (!ptr) break;
        id = (*ptr >> 8) % GOOL_SPAWN_COUNT;
        if (sop2)
            gGoolSpawns[id] &= ~2;
        else
            gGoolSpawns[id] |= 2;
        break;
    }
    case 9: { // set link zone
        cEntry* zone = gGoolCurZone;
        if (ptr && gGoolHost.zoneFindNeighbor) {
            cEntry* found = gGoolHost.zoneFindNeighbor(gGoolCurZone, (cVec*)ptr);
            if (found)
                zone = found;
        }
        if (link && zone && !CRASH_ISERRORCODE(zone))
            link->zone = zone;
        break;
    }
    case 10: { // write spawn bits
        U32 id;
        if (!ptr) break;
        id = (*ptr >> 8) % GOOL_SPAWN_COUNT;
        switch (sop2) {
        case 0: gGoolSpawns[id] &= ~4; break;
        case 1: gGoolSpawns[id] |= 4; break;
        case 4: { // free the level spawn record
            U32 tag = (U16)((GoolCurLid() << 9) | id);
            S32 i;
            for (i = 0; gGoolLevelSpawns[i] && i < GOOL_LEVEL_SPAWN_COUNT - 1; i++) {
                if (gGoolLevelSpawns[i] != tag)
                    continue;
                gGoolLevelSpawns[i] = gGoolLevelSpawns[i + 1] ? 1 : 0;
                break;
            }
        } // fall through
        case 2: gGoolSpawns[id] &= ~8; break;
        case 5: { // record the spawn for the level
            cZoneHeader* header = gGoolCurZone ? (cZoneHeader*)CRASH_ITEM(gGoolCurZone, 0) : NULL;
            if (!header || !(header->flags & CRASH_ZONE_FLAG_NO_SAVE)) {
                U32 tag = (U16)((GoolCurLid() << 9) | id);
                U16* free_tag = NULL;
                S32 i, found = 0;
                for (i = 0; gGoolLevelSpawns[i] && i < GOOL_LEVEL_SPAWN_COUNT - 1; i++) {
                    if (gGoolLevelSpawns[i] == tag) { found = 1; break; }
                    if (gGoolLevelSpawns[i] == 1) free_tag = &gGoolLevelSpawns[i];
                }
                if (!found) {
                    if (!free_tag) free_tag = &gGoolLevelSpawns[i];
                    *free_tag = (U16)tag;
                }
            }
        } // fall through
        case 3: gGoolSpawns[id] |= 8; break;
        case 8: gGoolSpawns[id] &= ~1; break;
        case 9: gGoolSpawns[id] |= 1; break;
        }
        break;
    }
    case 11: { // read spawn bits
        U32 id;
        if (sop2 < 1 || sop2 > 3) break;
        if (!ptr) { GoolObjectPush(obj, 0); break; }
        id = (*ptr >> 8) % GOOL_SPAWN_COUNT;
        if (sop2 == 1) GoolObjectPush(obj, !(gGoolSpawns[id] & 2));
        else if (sop2 == 2) GoolObjectPush(obj, gGoolSpawns[id] & 4);
        else GoolObjectPush(obj, gGoolSpawns[id] & 8);
        break;
    }
    case 12:
        switch (sop2) {
        case 0: // save level state
            if (gGoolHost.levelSaveState) gGoolHost.levelSaveState(obj, 0);
            break;
        case 1: // restore level state
            if (gGoolHost.levelRestart) gGoolHost.levelRestart();
            break;
        case 2: // move to an object list
            if (ptr) GoolObjectAddChild(GOOL_OBJ(&gGoolHandles[(*ptr >> 8) & 7]), obj);
            break;
        case 4: // set an object's zone
            if (ptr && *ptr) ((gool_object*)*ptr)->zone = gGoolObjZone;
            break;
        case 5:
            if (gGoolHost.midiControl) gGoolHost.midiControl(0, 0);
            break;
        case 6:
            if (gGoolHost.midiControl && ptr) gGoolHost.midiControl(1, *ptr);
            break;
        case 7: { // terminate the objects in the current zone's neighbors
            cZoneHeader* header;
            S32 i, ii;
            if (!gGoolCurZone) break;
            header = (cZoneHeader*)CRASH_ITEM(gGoolCurZone, 0);
            for (i = 0; i < (S32)header->neighbor_count; i++) {
                cEntry* neighbor = NSLookup(&header->neighbors[i]);
                if (CRASH_ISERRORCODE(neighbor)) continue;
                for (ii = 0; ii < GOOL_HANDLE_COUNT; ii++)
                    GoolObjectHandleTraverseTreePostorder(GOOL_OBJ(&gGoolHandles[ii]), GoolZoneObjectTerminate, (S32)neighbor);
            }
            break;
        }
        case 8: { // elevation angle from vector to link
            S32 disty, distxz;
            if (!link || !ptr) { GoolObjectPush(obj, 0); break; }
            src_trans = (cVec*)ptr;
            dst_trans = &link->trans;
            disty = dst_trans->y - src_trans->y;
            distxz = cMathEucDistXZ(dst_trans, src_trans);
            GoolObjectPush(obj, cMathAtan2(disty, distxz));
            break;
        }
        case 9: // change level
            if (ptr && gGoolHost.levelChange) gGoolHost.levelChange(*ptr >> 8);
            break;
        case 11:
            GoolResetGlobals(1);
            break;
        }
        break;
    case 13: { // find the nearest object of the given categories
        gool_nearest_query query;
        gool_object* child;
        S32 res = 0;
        query.categories = (instruction >> 15) & 0x1F;
        query.obj = link;
        query.nearest_obj = NULL;
        query.dist = 0x7FFFFFFF;
        query.event = ptr ? *ptr : GOOL_EVENT_NONE;
        if (link) {
            child = GoolObjectGetChildren(GOOL_OBJ(&gGoolHandles[GOOL_LIST_ENEMIES]));
            while (child && !res) {
                res = GoolObjectSearchTree(child, GoolFindNearestObject, (S32)&query);
                child = child->sibling;
            }
        }
        GoolObjectPush(obj, (U32)query.nearest_obj);
        break;
    }
    case 14: { // point in link's bound
        cBound bound;
        if (!link || !ptr) { GoolObjectPush(obj, 0); break; }
        GoolCalcBound(&link->bound, &link->trans, &bound);
        GoolObjectPush(obj, cMathTestPointInBound((cVec*)ptr, &bound));
        break;
    }
    case 15: // memory card
        obj->misc_memcard = gGoolHost.cardControl ? gGoolHost.cardControl(sop2, ptr ? *ptr : 0) : 1;
        break;
    }
}

static S32 GoolOpControlFlow(gool_object* obj, U32 instruction, U32* flags, gool_state_ref* transition)
{
    static S32 cond;
    static U32 flagspair;
    U32 op_type, cond_type;
    S32 offset, argc, state_idx, test, res;
    gool_state* state;

    cond_type = (instruction >> 20) & 3;
    if (cond_type == 0)
        cond = 1;
    else if (cond_type == 1)
        cond = GoolRegRef(obj, (instruction >> 14) & 0x3F) != 0;
    else if (cond_type == 2)
        cond = !GoolRegRef(obj, (instruction >> 14) & 0x3F);
    // cond_type 3: reuse the previous condition
    op_type = (instruction >> 22) & 3;
    if (!cond || op_type == 3)
        return 0;

    if (op_type == 0) { // branch
        offset = (S32)((instruction & 0x3FF) << 22) >> 22;
        argc = (instruction >> 10) & 0xF;
        obj->pc += offset;
        obj->sp -= argc;
    } else if (op_type == 1) { // change state
        state_idx = instruction & 0x3FFF;
        state = (gool_state*)CRASH_ITEM(obj->global, GOOL_ITEM_STATES) + state_idx;
        if (obj->invincibility_state >= 2 && obj->invincibility_state <= 4)
            test = (obj->status_c | 0x1002) & state->flags;
        else
            test = obj->status_c & state->flags;
        if (!test) {
            res = GoolObjectChangeState(obj, state_idx, 0, NULL);
            if (CRASH_ISERRORCODE(res) || !(*flags & GOOL_FLAG_SUSPEND_ON_RETLNK))
                GoolObjectPop(obj);
            else
                return res;
        }
    } else if (op_type == 2) { // return
        flagspair = *flags;
        res = GoolObjectPopFrame(obj, &flagspair);
        if (*flags & GOOL_FLAG_EVENT_SERVICE) {
            if (*flags & GOOL_FLAG_RETURN_EVENT) {
                if (transition)
                    transition->state = 0xFF;
                return CRASH_SUCCESS;
            }
            return CRASH_ERROR_INVALID_STATERETURN;
        }
        if ((*flags & GOOL_FLAG_SUSPEND_ON_RET) || CRASH_ISERRORCODE(res)) {
            if ((*flags & GOOL_FLAG_STATUS_PRESERVE) && CRASH_ISSUCCESSCODE(res))
                GoolObjectPush(obj, 0); // initial wait value
            return res;
        } else if ((flagspair & 0xFFFF) != 0xFFFF) {
            *flags = flagspair;
        }
    }
    return 0;
}

static void GoolApplyFlip(gool_object* obj, U32 flip)
{
    if (flip == 0)
        obj->scale.x = CRASH_ABS(obj->scale.x);
    else if (flip == 1)
        obj->scale.x = -CRASH_ABS(obj->scale.x);
    else if (flip == 2)
        obj->scale.x = -obj->scale.x;
}

static S32 GoolOpChangeAnim(gool_object* obj, U32 instruction, U32* flags)
{
    U32 frame_idx = instruction & 0x7F;
    U32 anim_offs = (instruction >> 7) & 0x1FF;
    U32 wait = (instruction >> 16) & 0x3F;
    U32 flip = (instruction >> 22) & 3;

    obj->anim_seq = (gool_anim*)((U32*)CRASH_ITEM(obj->global, GOOL_ITEM_ANIMS) + anim_offs);
    obj->anim_frame = frame_idx << 8;
    GoolObjectPush(obj, (wait << 24) | gGoolFramesElapsed);
    GoolApplyFlip(obj, flip);
    if (obj->status_b & 0x18) { // solid and stopped by solid matter
        S32 out_of_range = gGoolCrash
            ? GoolOutOfRange(obj, &obj->trans, &gGoolCrash->trans, 0x7D000, 0xAF000, 0x7D000)
            : 0;
        if (!out_of_range || (obj->status_b & 0x80000000))
            GoolObjectLocalBound(obj, &obj->scale);
    }
    return (*flags & GOOL_FLAG_SUSPEND_ON_ANIM) ? CRASH_SUCCESS : 0;
}

static S32 GoolOpChangeAnimFrame(gool_object* obj, U32 instruction, U32* flags)
{
    U32 frame_idx = GoolInB(obj, instruction);
    U32 wait = (instruction >> 16) & 0x3F;
    U32 flip = (instruction >> 22) & 3;

    obj->anim_frame = frame_idx;
    GoolObjectPush(obj, (wait << 24) | gGoolFramesElapsed);
    GoolApplyFlip(obj, flip);
    GoolObjectLocalBound(obj, &obj->scale);
    return (*flags & GOOL_FLAG_SUSPEND_ON_ANIM) ? CRASH_SUCCESS : 0;
}

static void GoolOpTransformVectors(gool_object* obj, U32 instruction)
{
    U32 sop = (instruction >> 18) & 7;
    U32* ptr = GoolTranslateInGop(obj, G_OPB(instruction));
    cVec* vectors = GOOL_VECTORS(obj);

    if ((U32)ptr < 0x1000)
        ptr = NULL;

    switch (sop) {
    case 0: // point on the object's path at progress *ptr
        if (ptr && obj->entity) {
            cVec* trans = &vectors[(instruction >> 12) & 7];
            cVec trans_new = *trans;
            GoolObjectOrientOnPath(obj, (S32)*ptr, &trans_new);
            *trans = trans_new;
            obj->floor_y = trans->y;
        }
        break;
    case 1: { // to screen coordinates
        cVec* persp = &vectors[(instruction >> 12) & 7];
        cVec* ortho = &vectors[(instruction >> 15) & 7];
        cVec* inout = (cVec*)ptr;
        S32 z;
        if (gGoolHost.project)
            gGoolHost.project(persp, ortho);
        else
            *ortho = *persp;
        if (inout && inout->x && (z = ortho->z >> 8) != 0) {
            inout->x = (inout->x * 280) / z;
            inout->y = (inout->y * 280) / z;
            inout->z = (inout->z * 280) / z;
        }
        break;
    }
    case 2: { // velocity toward target_rot at speed *ptr
        S32 speed = ptr ? (S32)*ptr : 0;
        cVec* velocity = &vectors[(instruction >> 12) & 7];
        S32 target_rotx = obj->target_rot.x & 0xFFF;
        velocity->x = ((cMathSin(target_rotx) / 16) * speed) >> 8;
        if (obj->status_b & 0x200200)
            velocity->y = ((cMathCos(target_rotx) / 16) * speed) >> 8;
        else
            velocity->z = ((cMathCos(target_rotx) / 16) * speed) >> 8;
        obj->speed = speed;
        break;
    }
    case 4:   // transform by trans, rot and scale
    case 5: { // transform by trans and misc_b
        cVec* trans = &vectors[(instruction >> 12) & 7];
        cVec* out = &vectors[(instruction >> 15) & 7];
        cVec in;
        in.z = ptr ? (S32)*ptr : 0;
        in.y = GoolObjectPop(obj);
        in.x = GoolObjectPop(obj);
        if (sop == 4)
            cMathGoolTransform(&in, trans, &obj->rot, &obj->scale, out);
        else
            cMathGoolTransform(&in, trans, &obj->misc_b, NULL, out);
        break;
    }
    case 6: { // a model vertex of link, in world space
        gool_object* link = GOOL_LINKS(obj)[(instruction >> 21) & 7];
        gool_anim* anim;
        cEntry *svtx, *tgeo;
        cSvtxFrame* frame;
        cTgeoHeader* header;
        cVec in, scale;
        U8* vert;
        S32 frame_idx;

        if (!link || !ptr) break;
        anim = link->anim_seq;
        if (!anim || anim->type != GOOL_ANIM_TYPE_VTX) break;
        svtx = NSLookup(&anim->eid);
        frame_idx = link->anim_frame >> 8;
        if (CRASH_ISERRORCODE(svtx) || frame_idx >= svtx->item_count) break;
        frame = (cSvtxFrame*)CRASH_ITEM(svtx, frame_idx);
        tgeo = NSLookup(&frame->tgeo);
        if (CRASH_ISERRORCODE(tgeo)) break;
        header = (cTgeoHeader*)CRASH_ITEM(tgeo, 0);
        vert = CRASH_SVTX_VERTICES(frame) + (*ptr >> 8) * 6;
        in.x = (frame->x + (S8)(vert[0] - 0x80)) << 10;
        in.y = (frame->y + (S8)(vert[1] - 0x80)) << 10;
        in.z = (frame->z + (S8)(vert[2] - 0x80)) << 10;
        scale.x = (header->scale_x * link->scale.x) >> 12;
        scale.y = (header->scale_y * link->scale.y) >> 12;
        scale.z = (header->scale_z * link->scale.z) >> 12;
        cMathGoolTransform(&in, &link->trans, &link->rot, &scale, &vectors[(instruction >> 12) & 7]);
        break;
    }
    case 7: { // to camera space (used for sound panning)
        cVec* a = &vectors[(instruction >> 12) & 7];
        cVec* b = &vectors[(instruction >> 15) & 7];
        if (gGoolHost.toCamera)
            gGoolHost.toCamera(a, b, 0);
        else
            *b = *a;
        break;
    }
    }
}

static void GoolOpJumpAndLink(gool_object* obj, U32 instruction, U32* flags)
{
    U32 instr_idx = instruction & 0x3FFF;
    S32 argc = (instruction >> 20) & 0xF;

    GoolObjectPushFrame(obj, argc, *flags);
    obj->pc = instr_idx != 0x3FFF ? &((U32*)CRASH_ITEM(obj->global, GOOL_ITEM_CODE))[instr_idx] : NULL;
    *flags &= ~(GOOL_FLAG_SUSPEND_ON_RET | GOOL_FLAG_EVENT_SERVICE);
}

static S32 GoolOpSendEvent(gool_object* obj, U32 instruction, U32* flags, gool_object* recipient, U32 opcode)
{
    U32 argv[8];
    U32 event, cond, argc, mode, *p_event;
    S32 i;

    p_event = GoolTranslateInGop(obj, G_OPB(instruction));
    obj->status_a &= ~GOOL_FLAG_KEEP_EVENT_STACK;
    cond = GoolRegRef(obj, (instruction >> 12) & 0x3F);
    argc = (instruction >> 18) & 7;
    mode = (instruction >> 21) & 7;
    if ((U32)p_event >= 0x1000 && cond && (recipient || opcode == 0x8F)) {
        for (i = 0; i < (S32)argc; i++)
            argv[i] = obj->sp[-(S32)argc + i];
        event = *p_event;
        if (opcode == 0x8F)
            GoolSendToColliders(obj, event, mode, argc, argv);
        else if (opcode == 0x87)
            GoolSendEvent(obj, recipient, event, argc, argv);
        else if (opcode == 0x90)
            GoolSendToColliders2(obj, recipient, event, mode, argc, argv);
    } else {
        obj->misc_flag = 0;
    }
    if (obj->status_a & GOOL_FLAG_KEEP_EVENT_STACK) { // changed state because of the event
        if (*flags & GOOL_FLAG_SUSPEND_ON_RETLNK)
            return CRASH_SUCCESS;
        GoolObjectPop(obj);
    } else {
        obj->sp -= argc;
    }
    return 0;
}

static S32 GoolOpReturnStateTransition(gool_object* obj, U32 instruction, U32* flags, gool_state_ref* transition, U32 opcode)
{
    static U32 cond;
    U32 cond_type, ret_type;
    S32 offset, argc, res;

    if (!(*flags & GOOL_FLAG_EVENT_SERVICE))
        return CRASH_ERROR;
    cond_type = (instruction >> 20) & 3;
    if (cond_type == 0)
        cond = 1;
    else if (cond_type == 1)
        cond = GoolRegRef(obj, (instruction >> 14) & 0x3F);
    else if (cond_type == 2)
        cond = !GoolRegRef(obj, (instruction >> 14) & 0x3F);
    ret_type = (instruction >> 22) & 3;
    if (cond) {
        *flags |= GOOL_FLAG_RETURN_EVENT;
        if (transition)
            transition->guard = opcode == 0x89;
        if (ret_type == 1) { // return with a state
            res = GoolObjectPopFrame(obj, flags);
            if (CRASH_ISSUCCESSCODE(res) && transition)
                transition->state = instruction & 0x3FFF;
            return res;
        } else if (ret_type == 2) { // return with no state
            res = GoolObjectPopFrame(obj, flags);
            if (CRASH_ISSUCCESSCODE(res) && transition)
                transition->state = 0xFF;
            return res;
        }
    } else if (ret_type == 0) { // branch
        offset = (S32)((instruction & 0x3FF) << 22) >> 22;
        argc = (instruction >> 10) & 0xF;
        obj->pc += offset;
        obj->sp -= argc;
    }
    return 0;
}

static void GoolOpSpawnChildren(gool_object* obj, U32 instruction, U32 opcode)
{
    S32 i, spawn_count, argc, flag;
    U32 type, subtype;
    gool_object* child;

    argc = (instruction >> 20) & 0xF;
    type = (instruction >> 12) & 0xFF;
    subtype = (instruction >> 6) & 0x3F;
    spawn_count = instruction & 0x3F;
    if (!spawn_count)
        spawn_count = (S32)obj->sp[--argc];
    if (spawn_count > 0) {
        flag = opcode == 0x91;
        for (i = 0; i < spawn_count; i++) {
            child = GoolObjectCreate(obj, type, subtype, argc, &obj->sp[-argc], flag);
            if (CRASH_ISERRORCODE(child)) {
                obj->misc_child = NULL;
            } else {
                child->creator = obj;
                obj->misc_child = child;
            }
        }
    }
    obj->sp -= argc;
}

static void GoolOpPaging(gool_object* obj, U32 instruction)
{
    S32 sop = GoolDeref(GoolTranslateInGop(obj, G_OPA(instruction)));
    U32* arg = GoolTranslateInGop(obj, G_OPB(instruction));
    S32 count;

    switch (sop) {
    case 1:
    case 6:
        obj->misc_entry = NSOpen(arg, sop == 6, 1);
        break;
    case 2:
        obj->misc_flag = NSClose(arg, 1);
        break;
    case 3:
        GoolObjectPush(obj, NSClose(arg, 0));
        // fall through
    case 4:
        GoolObjectPush(obj, NSCountAvailablePages());
        break;
    case 5: // pages needed for the count references on the stack
        count = GoolDeref(arg);
        obj->sp -= count;
        GoolObjectPush(obj, NSCountAvailablePages2(obj->sp, count));
        break;
    }
}

static void GoolOpAudioVoiceCreate(gool_object* obj, U32 instruction)
{
    S32 vol = GoolDeref(GoolTranslateInGop(obj, G_OPA(instruction)));
    U32* adio = GoolTranslateInGop(obj, G_OPB(instruction));

    obj->voice_id = gGoolHost.voiceCreate ? (U32)gGoolHost.voiceCreate(obj, adio, vol) : (U32)-2;
}

static void GoolOpAudioControl(gool_object* obj, U32 instruction)
{
    U32* arg = GoolTranslateInGop(obj, G_OPB(instruction));
    S32 sop = (instruction >> 20) & 0xF;
    U32 flags = (instruction >> 18) & 3;
    S32 reg_idx = (instruction >> 12) & 0x3F;
    S32 voice_id = reg_idx == 0 ? 0 : (S32)GoolRegRef(obj, reg_idx);

    if (sop == 15)
        sop = (S32)0x80000000;
    if (flags & 1)
        sop |= 0x40000000;
    if (flags & 2)
        sop |= 0x20000000;
    if (gGoolHost.audioControl)
        gGoolHost.audioControl(voice_id, sop, arg, obj);
}

static void GoolOpReactSolidSurfaces(gool_object* obj, U32 instruction)
{
    static cVec trans3, trans4; // kept between instructions
    cVec* vectors = GOOL_VECTORS(obj);
    S32 idx1 = (instruction >> 12) & 7;
    S32 idx2 = (instruction >> 15) & 7;
    S32 sop = (instruction >> 18) & 7;
    cVec *v_in, *v_out1, *v_out2, trans, cv_in;
    S32 flag1, flag2, zflags;

    GoolTranslateInGop(obj, G_OPB(instruction)); // the in/out operand isn't consumed
    v_in = &vectors[idx1];
    v_out1 = (cVec*)GoolTranslateOutGop(obj, G_OPB(instruction));
    v_out2 = &vectors[idx2];
    cv_in = *v_in;
    trans = obj->trans;
    switch (sop) {
    case 0:
        trans.y += obj->bound.p2.y / 2;
        obj->misc_flag = gGoolHost.zoneRebound ? gGoolHost.zoneRebound(obj, &trans, &cv_in) : 0;
        if (G_OPB(instruction) != 0xBE0 && (U32)v_out1 >= 0x1000)
            *v_out1 = cv_in;
        *v_out2 = trans;
        break;
    case 1:
        if (gGoolHost.zoneFindNode) {
            cVec trans2 = obj->trans;
            if (obj == gGoolCrash || obj->parent == gGoolCrash)
                gGoolHost.zoneFindNode(obj, &trans2, 2, 0, 0);
            obj->misc_node = gGoolHost.zoneFindNode(obj, &trans, 1, 0, 0);
        } else {
            obj->misc_node = 0;
        }
        if (G_OPB(instruction) != 0xBE0 && (U32)v_out1 >= 0x1000)
            *v_out1 = trans3;
        *v_out2 = trans;
        break;
    case 2:
    case 3:
    case 4:
    case 5: {
        cEntry* zone = obj->zone ? obj->zone : gGoolCurZone;
        cZoneHeader* header = zone ? (cZoneHeader*)CRASH_ITEM(zone, 0) : NULL;
        flag1 = sop == 4 || sop == 5;
        flag2 = sop == 3 || sop == 5;
        trans3 = obj->trans;
        if (header && (header->flags & CRASH_ZONE_FLAG_UP_DOWN))
            zflags = flag2 ? 6 : 2; // the quadrant to test
        else
            zflags = flag2 ? 5 : 1;
        if (gGoolHost.zoneFindNode)
            gGoolHost.zoneFindNode(obj, &trans3, 3, zflags, !flag1);
        if (G_OPB(instruction) != 0xBE0 && (U32)v_out1 >= 0x1000)
            *v_out1 = trans4;
        *v_out2 = trans3;
        break;
    }
    case 6:
        if (gGoolHost.zoneColorsSeek)
            gGoolHost.zoneColorsSeek(obj);
        break;
    }
}

// ----------------------------------------------------------------------------
// Interpreter (c1 GoolObjectInterpret)
// ----------------------------------------------------------------------------

S32 GoolObjectInterpret(gool_object* obj, U32 flags, gool_state_ref* transition)
{
    U32 instruction, opcode, a, b;
    S32 sa, sb, res;
    U32 *src, *dst;
    gool_object* recipient = NULL;

    for (;;) {
        if (!obj->pc)
            return CRASH_ERROR_INVALID_RETURN;
        res = 0;
        instruction = *(obj->pc++);
        opcode = G_OPCODE(instruction);
        switch (opcode) {
        case 0x00: a = GoolInA(obj, instruction); b = GoolInB(obj, instruction); GoolObjectPush(obj, b + a); break;
        case 0x01: a = GoolInA(obj, instruction); b = GoolInB(obj, instruction); GoolObjectPush(obj, b - a); break;
        case 0x02: sa = GoolInA(obj, instruction); sb = GoolInB(obj, instruction); GoolObjectPush(obj, sb * sa); break;
        case 0x03: sa = GoolInA(obj, instruction); sb = GoolInB(obj, instruction); GoolObjectPush(obj, sa ? sb / sa : 0); break;
        case 0x04: a = GoolInA(obj, instruction); b = GoolInB(obj, instruction); GoolObjectPush(obj, !(a ^ b)); break;
        case 0x05: a = GoolInA(obj, instruction); b = GoolInB(obj, instruction); GoolObjectPush(obj, b ? a != 0 : 0); break;
        case 0x06: a = GoolInA(obj, instruction); b = GoolInB(obj, instruction); GoolObjectPush(obj, a || b); break;
        case 0x07: a = GoolInA(obj, instruction); b = GoolInB(obj, instruction); GoolObjectPush(obj, a & b); break;
        case 0x08: a = GoolInA(obj, instruction); b = GoolInB(obj, instruction); GoolObjectPush(obj, a | b); break;
        case 0x09: sa = GoolInA(obj, instruction); sb = GoolInB(obj, instruction); GoolObjectPush(obj, sa > sb); break;
        case 0x0A: sa = GoolInA(obj, instruction); sb = GoolInB(obj, instruction); GoolObjectPush(obj, sa >= sb); break;
        case 0x0B: sa = GoolInA(obj, instruction); sb = GoolInB(obj, instruction); GoolObjectPush(obj, sa < sb); break;
        case 0x0C: sa = GoolInA(obj, instruction); sb = GoolInB(obj, instruction); GoolObjectPush(obj, sa <= sb); break;
        case 0x0D: sa = GoolInA(obj, instruction); sb = GoolInB(obj, instruction); GoolObjectPush(obj, sa ? sb % sa : 0); break;
        case 0x0E: a = GoolInA(obj, instruction); b = GoolInB(obj, instruction); GoolObjectPush(obj, a ^ b); break;
        case 0x0F: a = GoolInA(obj, instruction); b = GoolInB(obj, instruction); GoolObjectPush(obj, (a & b) == a); break;
        case 0x10: // random in [b, a)
            a = GoolInA(obj, instruction);
            b = GoolInB(obj, instruction);
            GoolObjectPush(obj, a == b ? b : b + cMathRandA(a - b));
            break;
        case 0x11: // move
            a = GoolInA(obj, instruction);
            dst = GoolTranslateOutGop(obj, G_OPB(instruction));
            if ((U32)dst >= 0x1000) *dst = a;
            break;
        case 0x12: // not
            a = GoolInA(obj, instruction);
            dst = GoolTranslateOutGop(obj, G_OPB(instruction));
            if ((U32)dst >= 0x1000) *dst = !a;
            break;
        case 0x13:
            GoolOpTriangleWave(obj, instruction);
            break;
        case 0x14: // load effective address
            src = GoolTranslateInGop(obj, G_OPA(instruction));
            dst = GoolTranslateOutGop(obj, G_OPB(instruction));
            if ((U32)dst >= 0x1000) *dst = (U32)src;
            break;
        case 0x15: // arithmetic shift
            sa = GoolInA(obj, instruction);
            sb = GoolInB(obj, instruction);
            GoolObjectPush(obj, sa < 0 ? sb >> -sa : sb << sa);
            break;
        case 0x16:
        case 0x26: // push a pair (values, or with 0x26 the references)
            src = GoolTranslateInGop(obj, G_OPA(instruction));
            dst = GoolTranslateInGop(obj, G_OPB(instruction));
            if ((U32)dst < 0x1000)
                break;
            if (opcode == 0x26) {
                GoolObjectPush(obj, (U32)dst);
                if ((U32)src >= 0x1000) GoolObjectPush(obj, (U32)src);
            } else {
                U32 arg = (U32)src >= 0x1000 ? *src : 0;
                GoolObjectPush(obj, *dst);
                if ((U32)src >= 0x1000) GoolObjectPush(obj, arg);
            }
            break;
        case 0x17: // complement
            src = GoolTranslateInGop(obj, G_OPA(instruction));
            dst = GoolTranslateOutGop(obj, G_OPB(instruction));
            if ((U32)dst >= 0x1000) *dst = ~GoolDeref(src);
            break;
        case 0x18: { // code address
            U32* code = (U32*)CRASH_ITEM(obj->global, GOOL_ITEM_CODE);
            U32 offset = instruction & 0x3FFF;
            U32 reg = (instruction >> 14) & 0x3F;
            if (reg == 0x1F)
                GoolObjectPush(obj, (U32)&code[offset]);
            else
                GOOL_REGS(obj)[reg] = (U32)&code[offset];
            break;
        }
        case 0x19: // absolute value
            sa = GoolInA(obj, instruction);
            dst = GoolTranslateOutGop(obj, G_OPB(instruction));
            if ((U32)dst >= 0x1000) *dst = sa < 0 ? -sa : sa;
            break;
        case 0x1A: // test controller
            GoolObjectPush(obj, GoolTestControls(instruction & 0x1FFFFF, 0));
            break;
        case 0x1B: // velocity scaled by frame time
            sa = GoolInA(obj, instruction);
            sb = GoolInB(obj, instruction);
            GoolObjectPush(obj, sb + (sa * GoolScaleTicks()) / 1024);
            break;
        case 0x1C:
            GoolOpMisc(obj, instruction);
            break;
        case 0x1D: { // sine-shaped curve
            S32 angle, sin_adj;
            sa = GoolInA(obj, instruction);
            sb = GoolInB(obj, instruction);
            if (!sa) { GoolObjectPush(obj, 0); break; }
            angle = ((sb << 11) / sa) - 0x400;
            sin_adj = cMathSin(angle) + 0x1000;
            // c1 shr_mul(sin_adj, sa, 0xFFFF, 13, 2)
            if (sa > 0xFFFF)
                GoolObjectPush(obj, ((sin_adj >> 2) * sa) >> 11);
            else
                GoolObjectPush(obj, (sin_adj * sa) >> 13);
            break;
        }
        case 0x1E: // cycle with the frame counter
            a = GoolInA(obj, instruction);
            b = GoolInB(obj, instruction);
            if (b == 0) b = 1;
            GoolObjectPush(obj, (a + gGoolDrawCount) % b);
            break;
        case 0x1F: { // read a global
            U32 idx;
            b = GoolInB(obj, instruction);
            idx = b >> 8;
            GoolObjectPush(obj, idx < sizeof(gGoolGlobals) / 4 ? ((U32*)&gGoolGlobals)[idx] : 0);
            break;
        }
        case 0x20: { // write a global
            U32 idx;
            a = GoolInA(obj, instruction);
            b = GoolInB(obj, instruction);
            idx = b >> 8;
            if (idx < sizeof(gGoolGlobals) / 4)
                ((U32*)&gGoolGlobals)[idx] = a;
            break;
        }
        case 0x21: // angle difference
            a = GoolInA(obj, instruction);
            b = GoolInB(obj, instruction);
            GoolObjectPush(obj, GoolAngDiff((S16)b, (S16)a));
            break;
        case 0x22:
        case 0x25:
            GoolOpSeekRotate(obj, instruction);
            break;
        case 0x23: { // read a color component
            gool_object* link = GOOL_LINKS(obj)[(instruction >> 12) & 7];
            U32 color_idx = (instruction >> 15) & 0x3F;
            GoolObjectPush(obj, link && color_idx < 24 ? GOOL_COLORS_I(link)[color_idx] : 0);
            break;
        }
        case 0x24: { // write a color component
            gool_object* link = GOOL_LINKS(obj)[(instruction >> 12) & 7];
            U32 color_idx = (instruction >> 15) & 0x3F;
            b = GoolInB(obj, instruction);
            if (link && color_idx < 24)
                GOOL_COLORS_I(link)[color_idx] = (U16)b;
            break;
        }
        case 0x27: { // animation address
            U8* anim_data = CRASH_ITEM(obj->global, GOOL_ITEM_ANIMS);
            a = GoolInA(obj, instruction);
            dst = GoolTranslateOutGop(obj, G_OPB(instruction));
            if ((U32)dst >= 0x1000) *dst = (U32)&anim_data[a >> 6];
            break;
        }
        case 0x82:
            res = GoolOpControlFlow(obj, instruction, &flags, transition);
            break;
        case 0x83:
            res = GoolOpChangeAnim(obj, instruction, &flags);
            break;
        case 0x84:
            res = GoolOpChangeAnimFrame(obj, instruction, &flags);
            break;
        case 0x85:
            GoolOpTransformVectors(obj, instruction);
            break;
        case 0x86:
            GoolOpJumpAndLink(obj, instruction, &flags);
            break;
        case 0x87:
        case 0x90:
            recipient = GOOL_LINKS(obj)[(instruction >> 21) & 7];
            // fall through
        case 0x8F:
            res = GoolOpSendEvent(obj, instruction, &flags, recipient, opcode);
            break;
        case 0x88:
        case 0x89:
            res = GoolOpReturnStateTransition(obj, instruction, &flags, transition, opcode);
            break;
        case 0x8A:
        case 0x91:
            GoolOpSpawnChildren(obj, instruction, opcode);
            break;
        case 0x8B:
            GoolOpPaging(obj, instruction);
            break;
        case 0x8C:
            GoolOpAudioVoiceCreate(obj, instruction);
            break;
        case 0x8D:
            GoolOpAudioControl(obj, instruction);
            break;
        case 0x8E:
            GoolOpReactSolidSurfaces(obj, instruction);
            break;
        default:
            break; // c1 ignores unknown opcodes too
        }
        if (CRASH_ISCODE(res))
            return res;
        if (obj->handle.type != GOOL_HANDLE_OBJECT)
            return CRASH_SUCCESS; // killed while running
    }
}

// ----------------------------------------------------------------------------
// Events
// ----------------------------------------------------------------------------

S32 GoolSendEvent(gool_object* sender, gool_object* recipient, U32 event, S32 argc, U32* argv)
{
    cEntry* exec;
    gool_header* header;
    gool_state* desc;
    gool_state_ref transition;
    U32 state = 0xFF, state_idx, status_c, *code;
    S32 res, i, accepted = 0;

    if (sender)
        sender->misc_flag = recipient != NULL;
    if (!recipient)
        return CRASH_SUCCESS;
    if (recipient == gGoolNoclipObj)
        return CRASH_SUCCESS; // nothing reaches it (no hits, no deaths) while it flies free
    if (gGoolHost.eventFilter && gGoolHost.eventFilter(sender, recipient, event, argc, argv))
        return CRASH_SUCCESS;
    if (recipient->handle.type != GOOL_HANDLE_OBJECT)
        return CRASH_SUCCESS;

    recipient->interrupter = sender;
    transition.state = 0xFF;
    transition.guard = 0;
    res = CRASH_ERROR_INVALID_STATERETURN; // no event service routine
    if (recipient->ep) { // run the event service routine
        GoolObjectPush(recipient, event);
        GoolObjectPush(recipient, (U32)argv);
        GoolObjectPushFrame(recipient, 2, 0xFFFF);
        recipient->pc = recipient->ep;
        res = GoolObjectInterpret(recipient, GOOL_FLAG_EVENT_SERVICE, &transition);
        if (res != CRASH_ERROR_INVALID_STATERETURN) {
            if (CRASH_ISERRORCODE(res))
                return res;
            state = transition.state;
            accepted = 1;
        }
        if (sender)
            sender->misc_flag = transition.guard;
    }
    if (!CRASH_ISSUCCESSCODE(res)) { // no routine, or it didn't decide: use the event map
        exec = recipient->global;
        header = (gool_header*)CRASH_ITEM(exec, GOOL_ITEM_HEADER);
        state_idx = event >> 8;
        if (state_idx < header->subtype_map_idx)
            state = ((U16*)CRASH_ITEM(exec, GOOL_ITEM_MAPS))[state_idx];
        else
            state = 0xFF;
        if (sender)
            sender->misc_flag = state != 0xFF;
        if (state & 0x8000) { // an interrupt
            recipient->event = event;
            for (i = 0; i < argc; i++)
                GoolObjectPush(recipient, argv[i]);
            GoolObjectPushFrame(recipient, argc, 0xFFFF);
            code = (U32*)CRASH_ITEM(exec, GOOL_ITEM_CODE);
            recipient->pc = &code[state & 0x7FFF];
            res = GoolObjectInterpret(recipient, GOOL_FLAG_SUSPEND_ON_RET | GOOL_FLAG_SUSPEND_ON_RETLNK, NULL);
            if (gGoolHost.eventDelivered)
                gGoolHost.eventDelivered(sender, recipient, event, argc, argv, 1);
            return res;
        }
    }
    if (state != 0xFF && recipient->handle.type == GOOL_HANDLE_OBJECT) {
        status_c = recipient->status_c;
        if (event == GOOL_EVENT_STOMP || event == GOOL_EVENT_SQUASH || event == GOOL_EVENT_BOULDER_SQUASH)
            status_c &= ~2;
        exec = recipient->global;
        desc = &((gool_state*)CRASH_ITEM(exec, GOOL_ITEM_STATES))[state];
        if (recipient == gGoolCrash && recipient->invincibility_state >= 2 && recipient->invincibility_state <= 4)
            status_c |= 0x1002;
        if (!(status_c & desc->flags)) {
            recipient->event = event;
            if (event == GOOL_EVENT_STOMP || event == GOOL_EVENT_SQUASH)
                recipient->status_a |= 0x10000;
            GoolObjectChangeState(recipient, state, argc, argv);
            accepted = 1;
        } else if (sender) {
            sender->misc_flag = 0;
        }
    }
    if (gGoolHost.eventDelivered)
        gGoolHost.eventDelivered(sender, recipient, event, argc, argv, accepted);
    return CRASH_SUCCESS;
}

static S32 GoolObjectInterruptAt(gool_object* obj, U32 addr, S32 argc, U32* argv)
{
    S32 i;

    for (i = 0; i < argc; i++)
        *(obj->sp++) = argv[i];
    GoolObjectPushFrame(obj, 0, 0xFFFF);
    obj->pc = &((U32*)CRASH_ITEM(obj->global, GOOL_ITEM_CODE))[addr & 0x7FFF];
    return GoolObjectInterpret(obj, GOOL_FLAG_SUSPEND_ON_RET | GOOL_FLAG_SUSPEND_ON_RETLNK, NULL);
}

S32 GoolObjectInterrupt(gool_object* obj, U32 addr, S32 argc, U32* argv)
{
    if (!GoolObjectIsAlive(obj))
        return CRASH_ERROR;
    return GoolObjectInterruptAt(obj, addr, argc, argv);
}

S16 GoolObjectRotate(S16 anga, S16 angb, S32 speed, gool_object* obj)
{
    S32 velocity = (speed * GoolScaleTicks()) / 1024;
    S32 delta, abs_delta;

    anga = (S16)CRASH_ANGLE12(anga);
    angb = (S16)CRASH_ANGLE12(angb);
    delta = angb - anga;
    if (CRASH_ABS(delta) > 0x800) // wrap to -180 .. 180
        delta += delta > 0 ? -0x1000 : 0x1000;
    abs_delta = CRASH_ABS(delta);
    // ease in when status_b bit 29 is set
    if (obj && (obj->status_b & 0x20000000) && abs_delta < velocity * 4) {
        if (abs_delta >= velocity * 2)
            velocity = abs_delta >= velocity * 3 ? (velocity * 3) / 4 : velocity / 2;
        else if (abs_delta >= velocity)
            velocity /= 4;
        else
            velocity /= 8;
    }
    if (abs_delta < velocity) { // reached the target this frame
        if (obj)
            obj->status_a |= GOOL_FLAG_REACHED_TROT;
        return angb;
    }
    if (abs_delta == 0x800 && angb >= 0x800) // opposite: prefer clockwise
        delta = -delta;
    if (delta >= 0) {
        if (obj)
            obj->status_a &= ~GOOL_FLAG_TROT_DIR;
        return (S16)CRASH_ANGLE12((S32)anga + velocity);
    }
    if (obj)
        obj->status_a |= GOOL_FLAG_TROT_DIR;
    return (S16)CRASH_ANGLE12((S32)anga - velocity);
}

S16 GoolObjectRotate2(S16 anga, S16 angb, S32 speed, gool_object* obj)
{
    S32 velocity = (speed * GoolScaleTicks()) / 1024;
    S32 delta, abs_delta;

    anga = (S16)CRASH_ANGLE12(anga);
    angb = (S16)CRASH_ANGLE12(angb);
    delta = angb - anga;
    if (CRASH_ABS(delta) > 0x800)
        delta += delta > 0 ? -0x1000 : 0x1000;
    abs_delta = CRASH_ABS(delta);
    if (delta != 0 && (abs_delta >= CRASH_ABS(velocity) || (delta ^ velocity) < 0))
        return (S16)CRASH_ANGLE12((S32)anga + velocity);
    if (obj)
        obj->status_a |= GOOL_FLAG_REACHED_TROT;
    return angb;
}

S16 GoolAngDiff(S16 anga, S16 angb)
{
    S32 delta = CRASH_ANGLE12(angb) - CRASH_ANGLE12(anga);
    if (CRASH_ABS(delta) > 0x800)
        delta += delta > 0 ? -0x1000 : 0x1000;
    return (S16)delta;
}

S32 GoolSeek(S32 a, S32 b, S32 delta)
{
    S32 diff = b - a;
    if (delta > 0 && CRASH_ABS(diff) < delta)
        return b;
    return diff > 0 ? a + delta : a - delta;
}

S32 GoolCollide(gool_object* tgt, cBound* tgt_bound, gool_object* src, cBound* src_bound)
{
    gool_object* cur_collider = tgt->collider;
    cBound test_bound;

    if (cur_collider && cur_collider != src) {
        if (src->state_flags & 0x800) {
            src->collider = tgt;
            return CRASH_ERROR_COLLISION_OVERRIDE;
        }
        // keep the nearer collider, unless it lacks priority
        if (cMathApxDist(&tgt->trans, &src->trans) >= cMathApxDist(&tgt->trans, &cur_collider->trans)
            && !(cur_collider->state_flags & 0x800))
            return CRASH_ERROR_COLLISION_OVERRIDE;
    }
    src->collider = tgt;
    tgt->collider = src;
    if (tgt->hotspot_size) {
        test_bound.p1.x = tgt_bound->p1.x + tgt->hotspot_size;
        test_bound.p1.y = tgt_bound->p1.y;
        test_bound.p1.z = tgt_bound->p1.z + tgt->hotspot_size;
        test_bound.p2.x = tgt_bound->p2.x - tgt->hotspot_size;
        test_bound.p2.y = tgt_bound->p2.y;
        test_bound.p2.z = tgt_bound->p2.z - tgt->hotspot_size;
        if (cMathTestBoundIntersection(&test_bound, src_bound))
            tgt->status_a |= GOOL_FLAG_PLAYER_D_COLLIDER;
    }
    if (src->hotspot_size) {
        test_bound.p1.x = src_bound->p1.x + src->hotspot_size;
        test_bound.p1.y = src_bound->p1.y;
        test_bound.p1.z = src_bound->p1.z + src->hotspot_size;
        test_bound.p2.x = src_bound->p2.x - src->hotspot_size;
        test_bound.p2.y = src_bound->p2.y;
        test_bound.p2.z = src_bound->p2.z - src->hotspot_size;
        if (cMathTestBoundIntersection(&test_bound, tgt_bound))
            src->status_a |= GOOL_FLAG_PLAYER_D_COLLIDER;
    }
    return CRASH_SUCCESS;
}

static S32 GoolIsEnemyCategory(gool_object* obj)
{
    gool_header* header = GOOL_HEADER(obj);
    return header->category == 0x300 || header->category == 0x400;
}

static S32 GoolSendIfColliding(gool_object* recipient, S32 arg)
{
    gool_event_query* query = (gool_event_query*)arg;
    gool_object* sender = query->sender;
    cBound sender_bound, recipient_bound;

    if (recipient->handle.type != GOOL_HANDLE_OBJECT)
        return CRASH_SUCCESS;
    if (!query->type || !sender) {
        ++query->count;
        GoolSendEvent(sender, recipient, query->event, query->argc, query->argv);
        return CRASH_SUCCESS;
    }
    switch (query->type) {
    case 4:
        if (!GoolIsEnemyCategory(recipient))
            return CRASH_SUCCESS;
        // fall through
    case 1: // bounds intersect
        GoolCalcBound(&sender->bound, &sender->trans, &sender_bound);
        GoolCalcBound(&recipient->bound, &recipient->trans, &recipient_bound);
        if (cMathTestBoundIntersection(&recipient_bound, &sender_bound)) {
            ++query->count;
            GoolSendEvent(sender, recipient, query->event, query->argc, query->argv);
        }
        break;
    case 3:
        if (!GoolIsEnemyCategory(recipient))
            return CRASH_SUCCESS;
        // fall through
    case 2: // recipient's origin in sender's bound
        GoolCalcBound(&sender->bound, &sender->trans, &sender_bound);
        if (cMathTestPointInBound(&recipient->trans, &sender_bound)) {
            ++query->count;
            GoolSendEvent(sender, recipient, query->event, query->argc, query->argv);
        }
        break;
    case 5: // within the box misc_b around the sender
        if (!GoolIsEnemyCategory(recipient))
            return CRASH_SUCCESS;
        GoolCalcBound(&recipient->bound, &recipient->trans, &recipient_bound);
        sender_bound.p1.x = sender->trans.x - sender->misc_b.y;
        sender_bound.p1.y = sender->trans.y - sender->misc_b.x;
        sender_bound.p1.z = sender->trans.z - sender->misc_b.z;
        sender_bound.p2.x = sender->trans.x + sender->misc_b.y;
        sender_bound.p2.y = sender->trans.y + sender->misc_b.x;
        sender_bound.p2.z = sender->trans.z + sender->misc_b.z;
        if (cMathTestBoundIntersection(&recipient_bound, &sender_bound)) {
            if (query->count < 3 || (query->count % 5) == 0)
                GoolSendEvent(sender, recipient, query->event, query->argc, query->argv);
            ++query->count;
        }
        break;
    default:
        ++query->count;
        GoolSendEvent(sender, recipient, query->event, query->argc, query->argv);
        break;
    }
    return CRASH_SUCCESS;
}

S32 GoolSendToColliders(gool_object* sender, U32 event, S32 type, S32 argc, U32* argv)
{
    gool_event_query query;
    S32 i;

    query.sender = sender;
    query.event = event;
    query.type = type;
    query.argc = argc;
    query.argv = argv;
    query.count = 0;
    for (i = 0; i < GOOL_HANDLE_COUNT; i++)
        GoolObjectHandleTraverseTreePostorder(GOOL_OBJ(&gGoolHandles[i]), GoolSendIfColliding, (S32)&query);
    return CRASH_SUCCESS;
}

S32 GoolSendToColliders2(gool_object* sender, gool_object* recipients, U32 event, S32 type, S32 argc, U32* argv)
{
    gool_event_query query;
    gool_object *obj, *child, *sibling, *child_sibling;
    S32 res;

    if (!recipients || GOOL_ISFOREIGN(recipients)) {
        if (recipients)
            GoolSendEvent(sender, recipients, event, argc, argv);
        return CRASH_SUCCESS;
    }
    query.sender = sender;
    query.event = event;
    query.type = type;
    query.argc = argc;
    query.argv = argv;
    query.count = 0;
    obj = GoolObjectGetChildren(recipients);
    while (obj) {
        child = obj->children;
        sibling = obj->sibling;
        while (child) {
            child_sibling = child->sibling;
            res = GoolObjectTraverseTreePostorder(child, GoolSendIfColliding, (S32)&query);
            child = child_sibling;
            if (res == CRASH_ERROR_INVALID_RETURN)
                GoolObjectKill(obj, 0);
        }
        res = GoolSendIfColliding(obj, (S32)&query);
        obj = sibling;
        if (res == CRASH_ERROR_INVALID_RETURN)
            GoolObjectKill(recipients, 0);
    }
    return CRASH_SUCCESS;
}
