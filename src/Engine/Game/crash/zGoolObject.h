#ifndef ZGOOLOBJECT_H
#define ZGOOLOBJECT_H

// "CENT" (Crash Entity): an EvilEngine object that runs a Crash Bandicoot GOOL object
// anywhere in an EvilEngine scene, and stands in for it in EvilEngine's link/event system.
//
// Crash data comes from the scene's own assets (zCrashAssets: GOOL, SVTX, TGEO, TPAG, ...),
// not from NSD/NSF files: the first Crash entity in a scene makes the level of every Crash
// asset loaded and starts the GOOL runtime, which then steps at the PS1's 30 Hz from
// zSceneUpdate. Each Crash entity creates one GOOL object from the GOOL asset it names, and
// binds itself to it through zGoolEventBridge, so events convert automatically in both
// directions:
//   - EvilEngine events sent to the entity (links, triggers, ...) go to the GOOL object;
//   - events the GOOL object receives fire the entity's links;
//   - GOOL code that sends events to its creator link reaches creatorID's xBase.
// A few EvilEngine events control the object itself instead (see zCrashEnt::EventCB):
// Run spawns it, Destroy terminates it, Reset respawns it, Enable/Disable pause it and
// Visible/Invisible hide it.
//
// A Crash entity doesn't belong to a Crash zone: it can be placed anywhere in any level, and
// its object lives until the scene, its own code or an event ends it, whatever zone (if the
// scene has ZDAT assets at all) it's in. It's drawn where it is (zGoolRender), and stands on
// and runs into EvilEngine's scenery (JSPs, platforms: zGoolEnv), the solid zones of Crash
// environments (zCrashEnv) where there are some, and other GOOL objects.

#include "xBase.h"
#include "xBaseAsset.h"
#include "xVec3.h"

struct gool_object;
struct zGoolProxyLink;
struct zCrashEntPath;
struct zCrashEntOwnZone;

// zCrashEntAsset::flags
#define CENT_FLAG_SPAWN_ON_START   0x1  // spawn when the scene starts (else on Run)
#define CENT_FLAG_USE_POSITION     0x2  // place at position/yaw (else at the creator, or the origin)
#define CENT_FLAG_ONLY_ACCEPTED    0x4  // only events the object acted on fire links
#define CENT_FLAG_INHERIT_PROXY    0x8  // objects it creates send events as this entity
#define CENT_FLAG_SPAWN_ZONE       0x10 // also spawn the objects of the Crash zone it's in (ZDAT)
#define CENT_FLAG_REQUIRE_MAIN     0x20 // c1 behavior: nothing updates until Crash exists
#define CENT_FLAG_SYNC_ROTATION    0x40 // syncEntityID follows rotation as well as position
#define CENT_FLAG_ENTITY           0x80 // a zCrashEntEntity (and its path) follows args
#define CENT_FLAG_ZONE             0x100 // a zCrashEntZone follows (after the entity data)

// What a Crash zone's entity item (ZDAT item 3 + path count + n) holds besides its type and
// subtype, for a Crash entity: with CENT_FLAG_ENTITY, it follows zCrashEntAsset, then
// pathLength path points (xVec3, meters, in the scene), then the links.
struct zCrashEntEntity
{
    U16 spawnFlags; // c1 spawn_flags: bit 0 set, init[] are mode flags only (not a rotation)
    U16 group;      // c1 group: 3 updates (0 is read as 3)
    U16 spawnID;    // c1 entity ID: the object's slot in the level's spawn states (pid_flags)
    U16 pathLength; // path points that follow (0: no path)
    S16 init[3];    // c1 init_flags_a/b/c: mode flags a/b/c (<< 8), and with spawnFlags bit 0
                    // clear also the rotation x (yaw), y, z (0x1000 a full turn)
    U16 pad;
};

// What a Crash zone's header gives the objects in it, for a Crash entity's object: with
// CENT_FLAG_ZONE the object gets a zone of its own made of these (a host zone: no octree, no
// neighbors, kept whatever level zone it's in), and objects it creates share it.
struct zCrashEntZone
{
    U32 zoneFlags;     // c1 zone header flags: 0x1 up/down, 0x2 bottom not solid, 0x4 water,
                       // 0x8 location-based box waits, 0x2000 spawns not saved,
                       // 0x20000 solid top, 0x100000 no walls
    xVec3 boundsMin;   // meters: the zone's box (its bottom catches, or with 0x2 kills, what
    xVec3 boundsMax;   // falls below it outside the level's zones; 0x20000 makes it a ceiling)
    F32 waterY;        // meters: the water surface (with 0x4)
    U16 objectColors[24]; // c1 gool_colors for objects: light matrix [9], color rgb, color
                          // matrix [9], intensity rgb (0x1000 is 1.0)
    U16 playerColors[24]; // the same for Crash (the main object)
};

// The 'CENT' asset (big-endian, like every asset in a HIP), followed (with CENT_FLAG_ENTITY) by
// a zCrashEntEntity and its path, then (with CENT_FLAG_ZONE) a zCrashEntZone, then linkCount
// xLinkAssets
struct zCrashEntAsset : xBaseAsset
{
    U32 goolID;       // asset ID of the GOOL asset to run
    U32 execEID;      // or, with goolID 0, a GOOL executable by EID (a packed name)
    S32 subtype;      // GOOL subtype (selects the initial state)
    U32 flags;        // CENT_FLAG_*
    xVec3 position;   // meters, with CENT_FLAG_USE_POSITION
    F32 yaw;          // degrees, with CENT_FLAG_USE_POSITION
    U32 creatorID;    // xBase that GOOL sees as the object's creator (0 = none)
    U32 syncEntityID; // xEnt moved to follow the GOOL object every frame (0 = none)
    U32 argc;         // initial state arguments (0-4)
    S32 args[4];      // in GOOL fixed point (24.8 for most values)
};

class zCrashEnt : public xBase
{
public:
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

    void Init(zCrashEntAsset* asset);
    S32 Spawn(); // 1 spawned, 0 failed, SPAWN_NOT_READY not yet
    void Despawn(S32 terminate);
    gool_object* GetGoolObject() const;
    U16 Group() const;
    void SyncEntity();

    zCrashEntAsset* asset;
    const zCrashEntEntity* entityAsset; // NULL without CENT_FLAG_ENTITY
    zCrashEntPath* path;                // the entity item GOOL sees (obj->entity), made at Init
    const zCrashEntZone* zoneAsset;     // NULL without CENT_FLAG_ZONE
    zCrashEntOwnZone* zone;             // the zone GOOL sees (obj->zone), made at Init
    zGoolProxyLink* proxy;
    xBase* syncEntity;
    U8 pendingSpawn;
    U8 paused;
    U8 pendingRetries;
    U8 pad;
};

// zScene's init function for 'CENT' assets
void zCrashEnt_Init(void* ent, void* asset);

#define SPAWN_NOT_READY (-1)

// Scene hooks (zScene.cpp, under CRASH_SUPPORT)
void zGoolObject_SceneUpdate(F32 dt);
void zGoolObject_SceneReset();
void zGoolObject_SceneExit();
// How far (0-1) EvilEngine's clock is into the next 30 Hz GOOL frame, for smoothing
F32 zGoolObject_StepFraction();
// Whether base is an entity that follows a GOOL object (syncEntityID)
S32 zGoolObject_IsFollower(const xBase* base);

struct xEnt;

// Crash, the main object, as a player of another game's party (allgames/zAllGames.cpp, PLC1)
enum zGoolPadMode
{
    ZGOOL_PAD_PORTS,  // as sGoolPadPorts says (GameCube port 4)
    ZGOOL_PAD_LEADER, // the person's controller drives him: the stick moves him, relative to the camera, and the
                      // buttons are his (not the D-pad, which switches characters, nor Start or Z)
    ZGOOL_PAD_FAKE,   // these PlayStation buttons (GOOL_PAD_*), held: a follower's
    ZGOOL_PAD_LEADER_DPAD, // as ZGOOL_PAD_LEADER, with the D-pad moving him too (not in a party)
};
void zGoolObject_SetPadMode(S32 mode, S32 gcPort, U32 fakeHeld);
// How the PlayStation D-pad turns into directions on the ground: D-pad direction n (0 down, 0x400 right, 0x800 up,
// 0xC00 left; c1 angles, 0x1000 a turn) moves him along world angle (n + this), sin for x and cos for z
S32 zGoolObject_PadAngleOffset();
// Crash: whether there's one, alive; where he's drawn (meters); whether he's standing on something
S32 zGoolObject_CrashAlive();
S32 zGoolObject_CrashPosition(F32* pos);
S32 zGoolObject_CrashOnGround();
// Puts him down at pos (meters), standing still
void zGoolObject_CrashTeleport(const F32* pos);
// Which way he faces (degrees about Y, as an xEnt's yaw)
F32 zGoolObject_CrashYaw();
// Makes Crash (the GOOL executable with exec map index 0, from the loaded Crash assets) at pos, facing yaw (degrees),
// starting the GOOL runtime if no CENT has; one already alive is only moved there. 0 if there's no such executable.
S32 zGoolObject_SpawnCrash(const F32* pos, F32 yaw);
// The EvilEngine entity that stands in for Crash (allgames' zCrashPlayer): GOOL objects don't collide with it or hurt
// it, since they meet Crash himself
void zGoolObject_SetCrashBody(xEnt* body);
// Whether Crash is dying (a deadly GOOL event, or a HIT with no mask, until gGoolCrashDeathTime has gone by)
S32 zGoolObject_CrashDying();
extern F32 gGoolCrashDeathTime;
// Like zGoolObject_SpawnCrash, but a Crash who's still there (dead, as his death left him) goes first: he's made afresh
S32 zGoolObject_RespawnCrash(const F32* pos, F32 yaw);
// Whether Crash's code asked for the level to restart (it does when his death is over: c1's LevelRestart) since the
// last call; clears it. Whoever plays him makes him again.
S32 zGoolObject_TakeCrashRestart();
// Hurts Crash as c1's enemies do (GOOL_EVENT_HIT, or GOOL_EVENT_PLAYER_DAMAGE if his code ignores HIT; the first
// that changes his state is kept for the scene), from an EvilEngine object if any
void zGoolObject_HurtCrash(xBase* from);
// The EvilEngine entity Crash is standing on (zGoolEnv_FloorEntity), or NULL
xEnt* zGoolObject_CrashFloorEntity();
// GOOL gravity in meters per second squared (c1's 4000 units per tick, about 20 m/s^2 at scale 1)
F32 zGoolObject_GoolGravity();
// Throws Crash into the air at vel (meters per second), as a jump: c1's floor check lets go of him while he rises
void zGoolObject_LaunchCrash(const F32* vel);
// Hides or shows Crash (GOOL_FLAG_INVISIBLE), as the Invisible/Visible events do to a player
void zGoolObject_CrashSetHidden(S32 hidden);
// Makes proxy the xBase whose links fire for the events Crash receives (zGoolEventBridge), and the one events from
// him come from; call it again whenever he's remade. The link: NULL if there's no Crash.
struct zGoolProxyLink;
zGoolProxyLink* zGoolObject_BindCrashProxy(xBase* proxy);
// Sends an EvilEngine event to Crash, converted (zGoolEventBridgeSendToGool); 0 if it has no GOOL meaning or he's gone
S32 zGoolObject_SendToCrash(xBase* from, U32 eeEvent, const F32* params);
// The NPC entities in the scene's NPC grid (npcs_grid), at most max of them, into out; how many. Ratatouille's NPC
// entities (zICompNPCEntity) are only there: they aren't in the scene's entity lists (actEnts, npcs), so anything that
// looks for NPCs looks here too.
S32 zGoolObject_GridNPCs(xEnt** out, S32 max);

// GOOL enemies (category 0x300) hurt the EvilEngine players and NPCs that touch them, through EvilEngine's combat
// (zCombatDamage), at most once a second each (default 1)
extern S32 gGoolEnemiesHurtEntities;
extern S32 gGoolEnemyDamage; // the damage a touch does (default 10)

#endif
