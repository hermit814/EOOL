#ifndef CGOOL_H
#define CGOOL_H

// GOOL ("Game Oriented Object LISP"), Crash Bandicoot's object language, ported from the
// C1 decompilation (c1/src/gool.c, gool.h, formats/gool.h, globals.h).
//
// GOOL executables (entries of type 11) hold bytecode, constant pools, state tables and
// animation records. Objects run that bytecode in a stack VM whose registers are the
// words of the object itself, so gool_object keeps c1's exact layout: field N of the
// process is register N, and the struct must not be reordered.
//
// What the VM needs from the rest of the game (drawing, sound, level collision, the
// camera, saving, the controller) goes through gGoolHost, which EvilEngine fills in
// (cGoolHost.cpp has the defaults). Events that cross between GOOL and EvilEngine go
// through zGoolEventBridge.

#include "crash/cTypes.h"
#include "crash/cNS.h"

// ----------------------------------------------------------------------------
// Events. A GOOL event is an index into an executable's event map, shifted left 8.
// ----------------------------------------------------------------------------

#define GOOL_EVENT_JUMPED_ON       0
#define GOOL_EVENT_HIT             0x300
#define GOOL_EVENT_SPIN_HIT        0x400
#define GOOL_EVENT_TRIGGERED       0x800
#define GOOL_EVENT_FALL_KILL       0x900
#define GOOL_EVENT_BOX_STACK_BREAK 0x900
#define GOOL_EVENT_HIT_INVINCIBLE  0xA00
#define GOOL_EVENT_PAUSE_RESUME    0xC00
#define GOOL_EVENT_STATUS          0xF00
#define GOOL_EVENT_COMBO           0x1000
#define GOOL_EVENT_RESPAWN         0x1300
#define GOOL_EVENT_EAT             0x1400
#define GOOL_EVENT_BOUNCE          0x1500
#define GOOL_EVENT_WARP            0x1600
#define GOOL_EVENT_STOMP           0x1800
#define GOOL_EVENT_SQUASH          0x1900
#define GOOL_EVENT_TERMINATE       0x1A00
#define GOOL_EVENT_WIN_BOSS        0x1D00
#define GOOL_EVENT_FLING           0x1D00
#define GOOL_EVENT_EXPLODE         0x1E00
#define GOOL_EVENT_BURN            0x1F00
#define GOOL_EVENT_DROWN           0x2100
#define GOOL_EVENT_SHOCK           0x2300
#define GOOL_EVENT_HIT_FENCE       0x2300
#define GOOL_EVENT_BOULDER_SQUASH  0x2500
#define GOOL_EVENT_LEVEL_END       0x2900
#define GOOL_EVENT_PLAYER_DAMAGE   0x2B00
#define GOOL_EVENT_NONE            0xFF

// status_a flags
#define GOOL_FLAG_GROUNDLAND        0x1
#define GOOL_FLAG_TOWARD_GOAL       0x4
#define GOOL_FLAG_TROT_DIR          0x8
#define GOOL_FLAG_CHANGE_PATH_DIR   0x10
#define GOOL_FLAG_FIRST_FRAME       0x20
#define GOOL_FLAG_HIT_AT_BOTTOM     0x80
#define GOOL_FLAG_INVALID_PATH      0x200
#define GOOL_FLAG_DYING             0x400
#define GOOL_FLAG_REACHED_TROT      0x800
#define GOOL_FLAG_PLAYER_D_COLLIDER 0x1000
#define GOOL_FLAG_LBOUND_INVALID    0x8000
#define GOOL_FLAG_KEEP_EVENT_STACK  0x20000
#define GOOL_FLAG_ON_FLOOR          0x40000
#define GOOL_FLAG_ATOP_OBJECT       0x200000

// status_b flags
#define GOOL_FLAG_ROT_Y             0x1
#define GOOL_FLAG_TRACK_PATH_ROT    0x2
#define GOOL_FLAG_TRACK_PATH_SIGN   0x4
#define GOOL_FLAG_STOPPED_BY_SOLID  0x8
#define GOOL_FLAG_COLLIDABLE        0x10
#define GOOL_FLAG_GRAVITY           0x20
#define GOOL_FLAG_TRANS_MOTION      0x40
#define GOOL_FLAG_DPAD_CONTROL      0x80
#define GOOL_FLAG_INVISIBLE         0x100
#define GOOL_FLAG_2D                0x200
#define GOOL_FLAG_ROT_X             0x2000
#define GOOL_FLAG_SOLID_GROUND      0x4000
#define GOOL_FLAG_ORIENT_ON_PATH    0x8000
#define GOOL_FLAG_SOLID_SIDES       0x10000
#define GOOL_FLAG_SOLID_TOP         0x20000
#define GOOL_FLAG_ROT_Y2            0x80000
#define GOOL_FLAG_FORCE_UPDATE      0x2000000
#define GOOL_FLAG_HAS_SHADOW        0x4000000
#define GOOL_FLAG_SOLID_BOTTOM      0x8000000
#define GOOL_FLAG_STALL             0x10000000

// state flags (status_c)
#define GOOL_FLAG_GROUND_STATE      0x4
#define GOOL_FLAG_AIR_STATE         0x8
#define GOOL_FLAG_FLING_STATE       0x10
#define GOOL_FLAG_COLOVERRIDE_STATE 0x800
#define GOOL_FLAG_MENUTEXT_STATE    0x20000
#define GOOL_FLAG_NOTERM_STATE      0x40000
#define GOOL_FLAG_EXPENDABLE_STATE  0x80000

// display flags (gGoolGlobals.cur_display_flags)
#define GOOL_FLAG_DISPLAY_WORLDS    0x1
#define GOOL_FLAG_CAM_UPDATE        0x2
#define GOOL_FLAG_DISPLAY           0x4
#define GOOL_FLAG_ANIMATE           0x8
#define GOOL_FLAG_DISPLAY_C1        0x10
#define GOOL_FLAG_ANIMATE_C1        0x20
#define GOOL_FLAG_DISPLAY_C356      0x40
#define GOOL_FLAG_ANIMATE_C356      0x80
#define GOOL_FLAG_ANIMATE_C2        0x100
#define GOOL_FLAG_DISPLAY_C2        0x200
#define GOOL_FLAG_ANIMATE_C4        0x400
#define GOOL_FLAG_DISPLAY_C4        0x800
#define GOOL_FLAG_FORCE_DISP_MENUS  0x4000
#define GOOL_FLAG_FORCE_ANIM_MENUS  0x8000
#define GOOL_FLAG_DISPANIM_OBJECTS  0xFFFC

// interpreter flags
#define GOOL_FLAG_SUSPEND_ON_RET    0x1
#define GOOL_FLAG_SUSPEND_ON_RETLNK 0x2
#define GOOL_FLAG_SUSPEND_ON_ANIM   0x4
#define GOOL_FLAG_EVENT_SERVICE     0x8
#define GOOL_FLAG_STATUS_PRESERVE   0x10
#define GOOL_FLAG_RETURN_EVENT      0x20

// game states (gGoolGlobals.game_state)
#define GOOL_GAME_STATE_CUTSCENE 0
#define GOOL_GAME_STATE_PLAYING  0x100

#define GOOL_OBJECT_COUNT      96
#define GOOL_LEVEL_SPAWN_COUNT 3592
#define GOOL_SPAWN_COUNT       304
#define GOOL_HANDLE_COUNT      8
#define GOOL_BOUND_COUNT       28
#define GOOL_TICKS_PER_FRAME   34 // one PS1 frame at 30 Hz

// gool_handle::type
#define GOOL_HANDLE_FREE    0
#define GOOL_HANDLE_OBJECT  1
#define GOOL_HANDLE_LIST    2
#define GOOL_HANDLE_FOREIGN 3 // EvilEngine: stands in for an xBase (zGoolEventBridge)

// Handle (object list) indices
#define GOOL_LIST_SPAWNED 3 // objects spawned from zone entities
#define GOOL_LIST_ENEMIES 4 // category 0x300 objects, searched by "find nearest"
#define GOOL_LIST_MAIN    6 // the main object (Crash)
#define GOOL_LIST_PAUSE   7

// ----------------------------------------------------------------------------
// Executable format
// ----------------------------------------------------------------------------

struct gool_header
{
    U32 type;
    U32 category; // 0x100 .. 0x600, << 8
    U32 unk_0x8;
    U32 init_sp;
    U32 subtype_map_idx;
    U32 unk_0x14;
};

struct gool_state
{
    U32 flags;
    U32 status_c;
    U16 extern_idx;
    U16 pc_event;
    U16 pc_trans;
    U16 pc_code;
};

#define GOOL_ANIM_TYPE_VTX    1
#define GOOL_ANIM_TYPE_SPRITE 2
#define GOOL_ANIM_TYPE_FONT   3
#define GOOL_ANIM_TYPE_TEXT   4
#define GOOL_ANIM_TYPE_FRAG   5

// Header of every animation record (formats/gool.h gool_anim). eid is the vertex
// animation (SVTX/CVTX) or texture page, depending on type.
struct gool_anim
{
    U8 type;
    U8 unused;
    U8 length;
    U8 unused_2;
    U32 eid;
};

// Executable items
#define GOOL_ITEM_HEADER 0
#define GOOL_ITEM_CODE   1
#define GOOL_ITEM_DATA   2
#define GOOL_ITEM_MAPS   3
#define GOOL_ITEM_STATES 4
#define GOOL_ITEM_ANIMS  5

// ----------------------------------------------------------------------------
// Objects
// ----------------------------------------------------------------------------

struct gool_object;

struct gool_handle
{
    S32 type;
    union
    {
        gool_object* children;
        S32 subtype;
    };
};

struct gool_link
{
    gool_object* prev;
    gool_object* next;
};

#define GOOL_PROCESS_WORDS 0x1FC // registers (and stack) per object

struct gool_object
{
    gool_handle handle;
    cBound bound;
    cEntry* global;   // the object's executable
    cEntry* external; // the executable holding the current state's code
    cEntry* zone;
    U32 state;
    gool_colors colors;

    // ---- process: register 0 starts here ----
    // links (registers 0-7)
    gool_object* self;
    gool_object* parent;
    gool_object* sibling;
    gool_object* children;
    gool_object* creator;
    gool_object* player;
    gool_object* collider;
    gool_object* interrupter;
    // vectors (registers 8-25)
    cVec trans;
    cAng rot;
    cVec scale;
    union
    {
        cVec velocity;
        cVec misc_a;
        gool_link box_link;
    };
    union
    {
        cAng misc_b;
        struct
        {
            S32 ang_velocity_x;
            cAng2 target_rot;
        };
    };
    union
    {
        cVec misc_c;
        struct
        {
            S32 mode_flags_a;
            S32 mode_flags_b;
            S32 mode_flags_c;
        };
    };
    // registers 26-62
    U32 status_a;
    U32 status_b;
    U32 status_c;
    U32 subtype;
    U32 pid_flags; // spawn id << 8
    U32* sp;
    U32* pc;
    U32* fp;
    U32* tp; // trans block
    U32* ep; // event service routine
    U32* once_p;
    union
    {
        U32 misc_flag;
        gool_object* misc_child;
        U32 misc_node;
        cEntry* misc_entry;
        U32 misc_memcard;
    };
    U32 ack;
    U32 anim_stamp;
    U32 state_stamp;
    U32 anim_counter;
    gool_anim* anim_seq;
    U32 anim_frame; // 24.8
    cZoneEntity* entity;
    S32 path_progress;
    U32 path_length;
    S32 floor_y;
    U32 state_flags;
    S32 speed;
    U32 invincibility_state;
    U32 invincibility_stamp;
    U32 floor_impact_stamp;
    S32 floor_impact_velocity;
    U32 size;
    U32 event;
    S32 cam_zoom;
    S32 ang_velocity_y;
    S32 hotspot_size;
    U32 voice_id;
    U32 _150;
    S32 _154;
    U32 node;
    // registers 63-126
    U32 memory[64];
    // registers 127-507: stack
    U32 stack[GOOL_PROCESS_WORDS - 127];
};

#define GOOL_REGS(obj)    ((U32*)&(obj)->self)
#define GOOL_LINKS(obj)   ((gool_object**)&(obj)->self)
#define GOOL_VECTORS(obj) ((cVec*)&(obj)->trans)
#define GOOL_COLORS_I(obj) ((U16*)&(obj)->colors)

#define GOOL_ISFREEOBJECT(obj) ((obj)->handle.type == GOOL_HANDLE_FREE)
#define GOOL_ISHANDLE(obj)     ((obj)->handle.type == GOOL_HANDLE_LIST)
#define GOOL_ISFOREIGN(obj)    ((obj)->handle.type == GOOL_HANDLE_FOREIGN)

// The globals block that GOOL reads and writes by word index (opcodes 0x1F, 0x20)
struct gool_globals
{
    lid_t cur_lid_ro;
    U32 dword_80061890;
    S32 screen_shake;
    S32 fog_z;
    U32 next_display_flags;
    S32 respawn_count;
    gool_object* fruit_hud;
    gool_object* life_hud;
    gool_object* ambiance_obj;
    U32 cur_display_flags;
    S32 i_death_cam;
    S32 dword_800618B8;
    gool_object* pause_obj;
    U32 dword_800618C0;
    gool_object* pickup_hud;
    S32 cam_rot_xz_ro;
    gool_object* doctor;
    S32 game_state;
    S32 title_state;
    S32 saved_title_state;
    S32 cur_map_level;
    U32 dword_800618E0;
    U32 dword_800618E4;
    U32 dowrd_800618E8;
    S32 life_count;
    U32 health;
    S32 fruit_count;
    S32 cortex_count;
    S32 brio_count;
    S32 tawna_count;
    U32 cur_zone_flags_ro;
    S32 init_life_count;
    U32 dword_8006190C;
    S32 mono;
    U32 sfx_vol;
    U32 mus_vol;
    gool_object* cam_spin_obj;
    cVec cam_trans_ro;
    cAng cam_rot_ro;
    U32 ticks_cur_frame;
    S32 screen_ro[2];
    S32 level_count;
    S32 levels_unlocked;
    U32 dword_8006194C;
    S32 cam_spin_obj_vert;
    U32 dword_80061954;
    U32 dowrd_80061958;
    U32 dword_8006195C;
    U32 dword_80061960;
    gool_object* light_src_obj;
    U32 dword_80061968;
    S32 dcam_zoom_speed;
    S32 dcam_flip_speed;
    U32 percent_complete;
    U32 card_flags_ro;
    S32 bonus_round;
    S32 card_part_count_ro;
    S32 box_count;
    U32 item_pool1;
    U32 island_cam_rot_x;
    U32 gem_stamp;
    S32 island_cam_state;
    U32 is_first_zone;
    S32 debug;
    S32 checkpoint_id;
    U32 dword_000619A4;
    U32 dword_800619A8;
    U32 item_pool2;
    U32 map_level_links;
    S32 title_pause_state;
    U32 map_key_links;
    gool_object* caption_obj;
    U32 dword_800619C0;
    U32 dword_800619C4;
    S32 draw_count_ro;
    char* card_str;
    void* card_icon;
    U32 card_partinfos[15];
    S32 gem_count;
    S32 key_count;
    U32 dword_80061A18;
    U32 saved_item_pool1;
    U32 saved_item_pool2;
    cVec spawn_trans;
    S32 pbak_state;
    S32 fade_counter;
    S32 fade_step;
    S32 death_count;
    U32 dword_80061A40;
    U32 dword_80061A44;
    U32 dword_80061A48;
    U32 dword_80061A4C;
    S32 saved_level_count;
    U32 dword_80061A54;
    S32 options_changed;
    gool_object* prev_box;
    U32 boxes_y;
    cZoneEntity* prev_box_entity;
};

// PS1 controller state. Buttons: L2 1, R2 2, L1 4, R1 8, triangle 0x10, circle 0x20,
// cross 0x40, square 0x80, select 0x100, start 0x800, up 0x1000, right 0x2000,
// down 0x4000, left 0x8000.
struct gool_pad
{
    U32 tapped;
    U32 held;
    U32 held_prev;
    U32 tapped_prev;
    U32 held_prev2;
};

#define GOOL_PAD_L2       0x1
#define GOOL_PAD_R2       0x2
#define GOOL_PAD_L1       0x4
#define GOOL_PAD_R1       0x8
#define GOOL_PAD_TRIANGLE 0x10
#define GOOL_PAD_CIRCLE   0x20
#define GOOL_PAD_CROSS    0x40
#define GOOL_PAD_SQUARE   0x80
#define GOOL_PAD_SELECT   0x100
#define GOOL_PAD_START    0x800
#define GOOL_PAD_UP       0x1000
#define GOOL_PAD_RIGHT    0x2000
#define GOOL_PAD_DOWN     0x4000
#define GOOL_PAD_LEFT     0x8000

// ----------------------------------------------------------------------------
// Host interface. Every member may be NULL; cGoolHostSetDefaults installs fallbacks
// that keep objects running without the subsystem (no drawing, no sound, no level
// collision, etc.).
// ----------------------------------------------------------------------------

struct cGoolHost
{
    // Controller: PS1 button bits for port 0 or 1
    U32 (*padRead)(S32 port);

    // Draw an object (anim_seq, anim_frame, trans/rot/scale, colors)
    void (*draw)(gool_object* obj);

    // Move an object by velocity, stopping at level geometry (c1 TransSmoothStopAtSolid)
    void (*moveStopAtSolid)(gool_object* obj, cVec* velocity);
    // c1 ZoneReboundVector, ZoneFindNearestObjectNode(2, 3), ZoneColorsScaleSeekByEntityNode
    S32 (*zoneRebound)(gool_object* obj, cVec* trans, cVec* v);
    U32 (*zoneFindNode)(gool_object* obj, cVec* trans, S32 kind, S32 flags, S32 flag2);
    void (*zoneColorsSeek)(gool_object* obj);
    // The zone containing point, from zone's neighbors (NULL: zone itself)
    cEntry* (*zoneFindNeighbor)(cEntry* zone, cVec* point);

    // Camera: world point to screen (GoolProject) and to camera space (GoolTransform2)
    void (*project)(const cVec* in, cVec* out);
    void (*toCamera)(const cVec* in, cVec* out, S32 prev);

    // Sound
    S32 (*voiceCreate)(gool_object* obj, U32* adio, S32 volume);
    void (*audioControl)(S32 voice, S32 op, U32* arg, gool_object* obj);
    void (*voiceFree)(gool_object* obj);
    void (*midiControl)(S32 op, U32 arg); // op 0 = reset fade, 1 = toggle playback

    // Level flow
    void (*levelSaveState)(gool_object* obj, S32 spawning);
    void (*levelRestart)();
    void (*levelChange)(lid_t lid);
    void (*levelResetGlobals)();
    S32 (*cardControl)(S32 op, S32 part);

    // Events. Before an event is delivered: return nonzero to consume it (the bridge
    // delivers events for foreign objects this way). After: accepted is nonzero when
    // the recipient changed state, ran an interrupt or its event routine took it.
    S32 (*eventFilter)(gool_object* sender, gool_object* recipient, U32 event, S32 argc, U32* argv);
    void (*eventDelivered)(gool_object* sender, gool_object* recipient, U32 event, S32 argc, U32* argv, S32 accepted);

    // Object lifetime
    void (*objectKilled)(gool_object* obj);
    // Nonzero for an object that zones don't own: leaving a zone (c1 terminates the objects
    // of zones that stop being neighbors) doesn't terminate it
    S32 (*zoneKeep)(gool_object* obj);
    // Where the path of an entity with no parent zone is: its points are origin + point <<
    // scale, in world units (GOOL units >> 8), as a zone entity's are its zone's corner +
    // point << 2. (EvilEngine's Crash entities carry their own entity data.)
    void (*entityPathBase)(const cZoneEntity* entity, cVec* origin, S32* scale);

    // EvilEngine: the host's own solid geometry, which objects that stop at solid matter
    // (c1 TransSmoothStopAtSolid, cSolid) meet besides Crash scenery and each other.
    //   stepBegin: before every object update pass (gather what's solid this frame)
    //   solidFloorY: the highest floor under at (x, z) with its top between bottom and top
    //     (GOOL units); 1 and *y if there is one
    //   solidPushOut: after every step of a move, push trans out of the host's walls (and
    //     ceilings, stopping upward velocity)
    void (*stepBegin)();
    S32 (*solidFloorY)(gool_object* obj, const cVec* at, S32 top, S32 bottom, S32* y);
    void (*solidPushOut)(gool_object* obj, cVec* trans, cVec* velocity);
};

extern cGoolHost gGoolHost;
void cGoolHostSetDefaults(cGoolHost* host);

// ----------------------------------------------------------------------------
// State
// ----------------------------------------------------------------------------

extern gool_globals gGoolGlobals;
extern gool_pad gGoolPads[2];
extern gool_handle gGoolHandles[GOOL_HANDLE_COUNT];
extern gool_handle gGoolFreeObjects;
extern gool_object* gGoolObjects;
extern gool_object* gGoolPlayer;    // c1 player: the main object's storage
extern gool_object* gGoolCrash;     // c1 crash: the main object, once created
extern gool_object* gGoolCurObj;
extern U32 gGoolFramesElapsed;
extern U32 gGoolDrawStamp;          // ticks; frames_elapsed = draw_stamp / 34
extern U32 gGoolTicksPerFrame;
extern S32 gGoolDrawCount;
extern cEntry* gGoolCurZone;        // c1 cur_zone
extern cEntry* gGoolObjZone;        // c1 obj_zone

// Bounds of the collidable objects, gathered while objects update (c1 object_bounds).
// Level collision (cSolid) stops objects at the solid ones.
struct gool_bound
{
    cBound bound;
    gool_object* obj;
};
extern gool_bound gGoolObjectBounds[GOOL_BOUND_COUNT];
extern S32 gGoolObjectBoundCount;
extern S32 gGoolCamRotXZ;
extern U32 gGoolSpawns[GOOL_SPAWN_COUNT];
extern U16 gGoolLevelSpawns[GOOL_LEVEL_SPAWN_COUNT];
// When 0 (the default) objects update even without a main (Crash) object; c1 skipped
// all updates until Crash existed.
extern S32 gGoolRequireMain;
// An object the host moves itself (EvilEngine's no-clip): its code and physics don't run, it
// takes no part in collisions and ignores every event, but it's still drawn. NULL: none.
extern gool_object* gGoolNoclipObj;

// ----------------------------------------------------------------------------
// API (c1 names)
// ----------------------------------------------------------------------------

// Result of an event service routine: the state to go to (0xFF: none), and whether the
// return was guarded (opcode 0x89)
struct gool_state_ref
{
    U32 state;
    S32 guard;
};

S32 GoolInitAllocTable();
S32 GoolKillAllocTable();
S32 GoolInitLid();
void GoolInitGlobals();
void GoolResetGlobals(S32 flag);
void GoolInitLevelSpawns(lid_t lid);

gool_object* GoolObjectSpawn(cEntry* zone, S32 entity_idx);
// The point at progress (24.8 points) along obj's entity path (c1 GoolObjectOrientOnPath)
S32 GoolObjectOrientOnPath(gool_object* obj, S32 progress, cVec* loc);
gool_object* GoolObjectCreate(void* parent, S32 exec, S32 subtype, S32 argc, U32* argv, S32 flag);
S32 GoolObjectInit(gool_object* obj, S32 exec, S32 subtype, S32 argc, U32* argv);
S32 GoolObjectKill(gool_object* obj, S32 sig);
S32 GoolObjectTerminate(gool_object* obj, S32 ignored);
void GoolZoneObjectsTerminate(cEntry* zone);
void GoolSpawnZoneObjects(cEntry* zone); // every group 3 entity of a zone (c1 LevelSpawnObjects)

// One PS1 frame: advances the clock, reads the pads and updates every object
void GoolFrame(S32 animate);
void GoolUpdateObjects(S32 flag);
S32 GoolObjectUpdate(gool_object* obj, S32 flag);
S32 GoolObjectChangeState(gool_object* obj, U32 state, S32 argc, U32* argv);
S32 GoolObjectInterpret(gool_object* obj, U32 flags, gool_state_ref* transition);
S32 GoolObjectInterrupt(gool_object* obj, U32 addr, S32 argc, U32* argv);

S32 GoolSendEvent(gool_object* sender, gool_object* recipient, U32 event, S32 argc, U32* argv);
S32 GoolSendToColliders(gool_object* sender, U32 event, S32 type, S32 argc, U32* argv);
S32 GoolSendToColliders2(gool_object* sender, gool_object* recipients, U32 event, S32 type, S32 argc, U32* argv);

S16 GoolObjectRotate(S16 anga, S16 angb, S32 speed, gool_object* obj);
S16 GoolObjectRotate2(S16 anga, S16 angb, S32 speed, gool_object* obj);
S16 GoolAngDiff(S16 anga, S16 angb);
S32 GoolSeek(S32 a, S32 b, S32 delta);
S32 GoolCollide(gool_object* tgt, cBound* tgt_bound, gool_object* src, cBound* src_bound);

typedef S32 (*gool_ifnptr_t)(gool_object*, S32);
S32 GoolObjectTraverseTreePreorder(gool_object* obj, gool_ifnptr_t func, S32 arg);
S32 GoolObjectTraverseTreePostorder(gool_object* obj, gool_ifnptr_t func, S32 arg);
S32 GoolObjectSearchTree(gool_object* obj, gool_ifnptr_t func, S32 arg);
S32 GoolObjectHandleTraverseTreePreorder(gool_object* obj, gool_ifnptr_t func, S32 arg);
S32 GoolObjectHandleTraverseTreePostorder(gool_object* obj, gool_ifnptr_t func, S32 arg);
void GoolObjectAddChild(gool_object* obj, gool_object* child);
void GoolObjectRemoveChild(gool_object* obj, gool_object* child);

// Helpers for EvilEngine
S32 GoolExecIndex(eid_t eid);                 // index in the level's exec map, or -1
gool_header* GoolObjectHeader(gool_object* obj);
void GoolObjectWorldBound(gool_object* obj, cBound* out); // EvilEngine: its bound in the world now
S32 GoolObjectIsAlive(gool_object* obj);
gool_object* GoolFindObjectBySpawnId(U32 id); // c1 opcode 0x1C sop 7

#endif
