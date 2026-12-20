#include "xCommon.h"
#include "crash/zGoolObject.h"

#include "crash/cGool.h"
#include "crash/cMath.h"
#include "crash/cNS.h"
#include "crash/cPlatform.h"
#include "crash/cSolid.h"
#include "crash/zCrashAssets.h"
#include "crash/zCrashEnv.h"
#include "crash/zGoolCollide.h"
#include "crash/zGoolEnv.h"
#include "crash/zGoolEventBridge.h"
#include "crash/zGoolLog.h"
#include "crash/zGoolRender.h"
#include "crash/zGoolShadow.h"
#include "xCam.h"
#include "zCam.h"
#include "zGlobals.h"
#include "xBound.h"
#include "xEnt.h"
#include "xEvent.h"
#include "xMath3.h"
#include "xModel.h"
#include "xOutputMgr.h"
#include "xPad.h"
#include "xstransvc.h"
#include "zEvent.h"
#include "zScene.h"
#include "zCombat.h"
#include "zGrid.h"
#include "xGrid.h"
#if RAT
#include "zINPC.h"
#endif

#define GOOL_OBJECT_MAX 64
#define GOOL_STEP (1.0f / 30.0f) // the PS1 game logic ran at 30 Hz
#define GOOL_MAX_STEPS 4

static zCrashEnt* sObjects[GOOL_OBJECT_MAX];
static S32 sObjectCount;
static S32 sRuntimeStarted;
static S32 sLevelReady;
static F32 sAccum;
static U8 sWasAlive[GOOL_OBJECT_MAX]; // for reporting objects that die

extern S32 (*gGoolBaseGetPosition)(xBase* base, F32* pos);

// ----------------------------------------------------------------------------
// Host functions
// ----------------------------------------------------------------------------

// GameCube pad to PS1 buttons: A cross, B square, X circle, Y triangle, triggers and
// shoulder buttons as L/R, the control stick as the D-pad (Crash 1 is digital)
// ============================================================================
// Controller ports: EDIT THIS to choose which GameCube controller drives GOOL.
//
// GOOL reads two PlayStation controllers; objects that the player controls (Crash and the
// like) read the first. Each entry is the GameCube port (0 = port 1 ... 3 = port 4) that a
// PlayStation port reads. The first PlayStation port is GameCube port 4, so port 1 stays
// with EvilEngine's own player; -1 disconnects a port.
// ============================================================================
static const S32 sGoolPadPorts[2] = {
    3, // PlayStation port 1 -> GameCube port 4
    1, // PlayStation port 2 -> GameCube port 2
};

// The party's control of Crash (zGoolObject_SetPadMode): PlayStation port 1 only
static S32 sPadMode = ZGOOL_PAD_PORTS;
static S32 sPadLeaderPort;
static U32 sPadFakeHeld;
static S32 sPadAngleOffset; // gGoolCamRotXZ while the party drives him
static S32 sCrashDrawnValid;
static F32 sCrashDrawn[3];
static xEnt* sCrashBody; // zGoolObject_SetCrashBody
static S32 sCrashHurtEvent = -1; // zGoolObject_HurtCrash: which hurt event works on him, once one has
static S32 sCrashRestartWanted;  // his code asked for the level to restart (the end of his death): see zGoolLevelRestart

// Crash's deaths, seen in the events he takes (zGoolDeathEventDelivered): c1 ends a death from its HUD objects (they
// fade out and restart the level), which an EvilEngine scene doesn't have, so the time a death takes is counted here
#define CRASH_HIT_CHECK 0.5f // seconds after a HIT with no mask before it counts as a death (unless he's invincible then)
F32 gGoolCrashDeathTime = 2.0f; // seconds from the deadly event to the end of his death (then he's made again)
enum { CRASH_ALIVE, CRASH_HIT_MAYBE_DEAD, CRASH_DYING };
static S32 sCrashDeath;
static F32 sCrashDeathTimer;
static U32 sCrashHitHealth;    // gGoolGlobals.health (Aku Aku's masks) as the last HIT came
static U32 sCrashHitInvincible; // and his invincibility_state
static void zGoolHurtEntities(F32 dt);

static U32 zGoolPadRead(S32 port)
{
    xPad* pad;
    U32 on, held = 0;
    S32 gcPort;

    if (port < 0 || port >= 2)
        return 0;
    if (port == 0 && sPadMode == ZGOOL_PAD_FAKE)
        return sPadFakeHeld;
    if (port == 0 && (sPadMode == ZGOOL_PAD_LEADER || sPadMode == ZGOOL_PAD_LEADER_DPAD)) {
        // the stick moves him (zGoolObject_PadAngleOffset makes it camera relative); the D-pad switches characters
        pad = (sPadLeaderPort >= 0 && sPadLeaderPort < k_XPAD_MAX) ? &mPad[sPadLeaderPort] : NULL;
        if (!pad || pad->state != ePad_Enabled)
            return 0;
        on = pad->on;
        if (on & k_XPAD_A) held |= GOOL_PAD_CROSS;    // GameCube A (iPad: A -> A, B -> D, X -> B, Y -> C)
        if (on & k_XPAD_D) held |= GOOL_PAD_SQUARE;   // B
        if (on & k_XPAD_B) held |= GOOL_PAD_CIRCLE;   // X
        if (on & k_XPAD_C) held |= GOOL_PAD_TRIANGLE; // Y
        if (on & k_XPAD_L1) held |= GOOL_PAD_L1;
        if (on & k_XPAD_R1) held |= GOOL_PAD_R1;
        if (on & k_XPAD_L2) held |= GOOL_PAD_L2;
        if (on & k_XPAD_R2) held |= GOOL_PAD_R2;
        if (pad->analog1.y < -48) held |= GOOL_PAD_UP;
        if (pad->analog1.y > 48) held |= GOOL_PAD_DOWN;
        if (pad->analog1.x < -48) held |= GOOL_PAD_LEFT;
        if (pad->analog1.x > 48) held |= GOOL_PAD_RIGHT;
        if (sPadMode == ZGOOL_PAD_LEADER_DPAD) {
            if (on & k_XPAD_UP) held |= GOOL_PAD_UP;
            if (on & k_XPAD_DOWN) held |= GOOL_PAD_DOWN;
            if (on & k_XPAD_LEFT) held |= GOOL_PAD_LEFT;
            if (on & k_XPAD_RIGHT) held |= GOOL_PAD_RIGHT;
        }
        return held;
    }
    gcPort = sGoolPadPorts[port];
    if (gcPort < 0 || gcPort >= k_XPAD_MAX)
        return 0;
    pad = &mPad[gcPort];
    if (pad->state != ePad_Enabled)
        return 0;
    on = pad->on;
    if (on & k_XPAD_A) held |= GOOL_PAD_CROSS;    // GameCube A (iPad: A -> A, B -> D, X -> B, Y -> C)
    if (on & k_XPAD_D) held |= GOOL_PAD_SQUARE;   // B
    if (on & k_XPAD_B) held |= GOOL_PAD_CIRCLE;   // X
    if (on & k_XPAD_C) held |= GOOL_PAD_TRIANGLE; // Y
    if (on & k_XPAD_L1) held |= GOOL_PAD_L1;
    if (on & k_XPAD_R1) held |= GOOL_PAD_R1;
    if (on & k_XPAD_L2) held |= GOOL_PAD_L2;
    if (on & k_XPAD_R2) held |= GOOL_PAD_R2;
    if (on & k_XPAD_START) held |= GOOL_PAD_START;
    if (on & k_XPAD_SELECT) held |= GOOL_PAD_SELECT;
    if ((on & k_XPAD_UP) || pad->analog1.y < -48) held |= GOOL_PAD_UP;
    if ((on & k_XPAD_DOWN) || pad->analog1.y > 48) held |= GOOL_PAD_DOWN;
    if ((on & k_XPAD_LEFT) || pad->analog1.x < -48) held |= GOOL_PAD_LEFT;
    if ((on & k_XPAD_RIGHT) || pad->analog1.x > 48) held |= GOOL_PAD_RIGHT;
    return held;
}

static S32 zGoolCollideIgnoreFollowed(const void* entity, gool_object* obj);
static void zGoolRiderStanding(const void* entity, gool_object* obj);
static void zGoolCarryRiders();

static S32 zGoolBaseGetPosition(xBase* base, F32* pos)
{
    xEnt* ent;

    if (!base || !(base->baseFlags & k_XBASE_IS_ENTITY))
        return 0;
    ent = (xEnt*)base;
    if (!ent->model || !ent->model->Mat)
        return 0;
    pos[0] = ent->model->Mat->pos.x;
    pos[1] = ent->model->Mat->pos.y;
    pos[2] = ent->model->Mat->pos.z;
    return 1;
}

static S32 (*sPrevEventFilter)(gool_object* sender, gool_object* recipient, U32 event, S32 argc, U32* argv);
static void (*sPrevEventDelivered)(gool_object* sender, gool_object* recipient, U32 event, S32 argc, U32* argv,
                                   S32 accepted);

static S32 zGoolEventKillsCrash(U32 event)
{
    switch (event) {
    case GOOL_EVENT_FALL_KILL:
    case GOOL_EVENT_STOMP:
    case GOOL_EVENT_SQUASH:
    case GOOL_EVENT_EXPLODE:
    case GOOL_EVENT_BURN:
    case GOOL_EVENT_DROWN:
    case GOOL_EVENT_SHOCK:
    case GOOL_EVENT_BOULDER_SQUASH:
        return 1;
    }
    return 0;
}

static S32 zGoolDeathEventFilter(gool_object* sender, gool_object* recipient, U32 event, S32 argc, U32* argv)
{
    if (recipient && recipient == gGoolCrash && (event == GOOL_EVENT_HIT || event == GOOL_EVENT_PLAYER_DAMAGE)) {
        sCrashHitHealth = gGoolGlobals.health;
        sCrashHitInvincible = recipient->invincibility_state;
    }
    return sPrevEventFilter ? sPrevEventFilter(sender, recipient, event, argc, argv) : 0;
}

static void zGoolDeathEventDelivered(gool_object* sender, gool_object* recipient, U32 event, S32 argc, U32* argv,
                                     S32 accepted)
{
    if (sPrevEventDelivered)
        sPrevEventDelivered(sender, recipient, event, argc, argv, accepted);
    if (!accepted || !recipient || recipient != gGoolCrash || !sCrashBody || sCrashDeath == CRASH_DYING)
        return;
    if (zGoolEventKillsCrash(event)) {
        sCrashDeath = CRASH_DYING;
        sCrashDeathTimer = 0.0f;
        zGoolLog("Crash: dying (GOOL event 0x%X)", event);
    } else if ((event == GOOL_EVENT_HIT || event == GOOL_EVENT_PLAYER_DAMAGE) && sCrashDeath == CRASH_ALIVE &&
               !(sCrashHitInvincible >= 2 && sCrashHitInvincible <= 4) && sCrashHitHealth == 0) {
        // no mask to lose: a death, unless he turns out invincible (a mask after all) in a moment
        sCrashDeath = CRASH_HIT_MAYBE_DEAD;
        sCrashDeathTimer = 0.0f;
    }
}

static void zGoolDeathInstall()
{
    if (gGoolHost.eventFilter != zGoolDeathEventFilter) {
        sPrevEventFilter = gGoolHost.eventFilter;
        gGoolHost.eventFilter = zGoolDeathEventFilter;
    }
    if (gGoolHost.eventDelivered != zGoolDeathEventDelivered) {
        sPrevEventDelivered = gGoolHost.eventDelivered;
        gGoolHost.eventDelivered = zGoolDeathEventDelivered;
    }
}

static void zGoolDeathUpdate(F32 dt)
{
    if (sCrashDeath == CRASH_ALIVE)
        return;
    if (!sCrashBody) {
        sCrashDeath = CRASH_ALIVE;
        return;
    }
    sCrashDeathTimer += dt;
    if (sCrashDeath == CRASH_HIT_MAYBE_DEAD && sCrashDeathTimer >= CRASH_HIT_CHECK) {
        if (zGoolObject_CrashAlive() && gGoolCrash->invincibility_state >= 2 && gGoolCrash->invincibility_state <= 5) {
            sCrashDeath = CRASH_ALIVE; // Aku Aku took it
            return;
        }
        sCrashDeath = CRASH_DYING;
        zGoolLog("Crash: the hit killed him");
    }
    if (sCrashDeath == CRASH_DYING && sCrashDeathTimer >= gGoolCrashDeathTime) {
        sCrashDeath = CRASH_ALIVE;
        if (!sCrashRestartWanted)
            zGoolLog("Crash: his death is over");
        sCrashRestartWanted = 1;
    }
}

S32 zGoolObject_CrashDying()
{
    return sCrashDeath == CRASH_DYING;
}

// GOOL op "load level state" (misc 12, 1): c1's LevelRestart, which Crash's death runs when it's over. The level
// isn't restarted here (the scene goes on); whoever plays Crash makes him again (zCrashPlayer, at the checkpoint).
// It runs inside his code, so it only asks: he's remade between GOOL frames.
static void zGoolLevelRestart()
{
    if (!sCrashRestartWanted)
        zGoolLog("Crash: his code restarts the level (his death is over)%s",
                 sCrashBody ? "" : "; nothing plays him as a player (PLC1), so he stays as he is");
    sCrashRestartWanted = 1;
}

S32 zGoolObject_TakeCrashRestart()
{
    S32 wanted = sCrashRestartWanted;
    sCrashRestartWanted = 0;
    return wanted;
}

static void zGoolLevelChange(lid_t lid)
{
    // Changing Crash levels mid-scene would invalidate every object; leave it to the scene. When Crash is a player
    // (PLC1), it's his game over (out of lives, c1 goes to the title) or a level's end: he's made again instead.
    zGoolLog("GOOL asked for level 0x%X; ignored inside an EvilEngine scene%s", lid,
             sCrashBody ? " (Crash is made again, as after a death)" : "");
    if (sCrashBody)
        sCrashRestartWanted = 1;
}

// The zone that contains point, among zone's neighbors (or the current zone's)
static cEntry* zGoolZoneFindNeighbor(cEntry* zone, cVec* point)
{
    return cSolidZoneFindNeighbor(zone, point);
}

// ----------------------------------------------------------------------------
// Runtime
// ----------------------------------------------------------------------------

static S32 zCrashEntZoneKeep(gool_object* obj);
static void zCrashEntPathBase(const cZoneEntity* entity, cVec* origin, S32* scale);

static void zGoolRuntimeStart()
{
    if (sRuntimeStarted)
        return;

    cGoolHostSetDefaults(&gGoolHost);
    gGoolHost.padRead = zGoolPadRead;
    gGoolHost.levelChange = zGoolLevelChange;
    gGoolHost.levelRestart = zGoolLevelRestart;
    gGoolHost.zoneFindNeighbor = zGoolZoneFindNeighbor;
    gGoolHost.moveStopAtSolid = cSolidMoveStopAtSolid; // level collision
    zGoolEnv_Install();                                         // EvilEngine scenery is solid to GOOL
    gGoolCollideIgnore = zGoolCollideIgnoreFollowed;            // and GOOL objects to them
    gGoolCollideStanding = zGoolRiderStanding;                  // and carry what stands on them
    zGoolRender_Init(); // gGoolHost.draw
    gGoolBaseGetPosition = zGoolBaseGetPosition;
    gGoolHost.zoneKeep = zCrashEntZoneKeep; // Crash entities' objects outlive zones
    gGoolHost.entityPathBase = zCrashEntPathBase; // and carry their own paths

    zGoolEventBridgeReset();
    zGoolEventBridgeInit();
    zGoolDeathInstall(); // after the bridge: it wraps the bridge's event hooks
    GoolInitGlobals();
    GoolInitAllocTable();
    cPlatformMemSet(gGoolSpawns, 0, sizeof(gGoolSpawns));
    sAccum = 0.0f;
    sRuntimeStarted = 1;
}

// The scene's Crash level: every Crash asset loaded (zCrashAssets), made once per scene
static S32 zGoolLevelLoad()
{
    S32 entries, zones;

    if (sLevelReady)
        return sLevelReady > 0;

    entries = zCrashAssets_LoadLevel();
    if (!gCrashNS.inited) {
        sLevelReady = -1;
        return 0;
    }
    gGoolStatus.levelID = 0;
    GoolInitLid();
    GoolInitLevelSpawns(gCrashNS.lid);
    gGoolCurZone = NULL; // no spawn zone: the zone (if there are any) follows the camera or Crash
    gGoolObjZone = NULL;
    cSolidLevelInit();
    zones = NSCountEntries(eCrashEntry_ZDAT);
    gGoolStatus.pageCount = entries;
    zGoolLog("Crash level ready: %d entries, %d GOOL executables, %d zones", entries,
             NSCountEntries(eCrashEntry_GOOL), zones);
    sLevelReady = 1;
    return 1;
}

static S32 sZoneSpawned; // the level's zone objects are spawned (CENT_FLAG_SPAWN_ZONE)

static S32 zGoolZoneIsNeighbor(cEntry* zone, cEntry* of)
{
    cZoneHeader* header;
    S32 i;

    if (!zone || !of)
        return 0;
    header = (cZoneHeader*)CRASH_ITEM(of, 0);
    for (i = 0; i < (S32)header->neighbor_count && i < 8; i++) {
        if (NSLookup(&header->neighbors[i]) == zone)
            return 1;
    }
    return zone == of;
}

// c1 LevelUpdate's zone change: objects of zones that are no longer neighbors go away,
// those of the new neighbors spawn
static void zGoolChangeZone(cEntry* zone)
{
    cEntry* old = gGoolCurZone;
    cZoneHeader* header;
    S32 i;

    if (sZoneSpawned && old) {
        header = (cZoneHeader*)CRASH_ITEM(old, 0);
        for (i = 0; i < (S32)header->neighbor_count && i < 8; i++) {
            cEntry* n = NSLookup(&header->neighbors[i]);
            if (!CRASH_ISERRORCODE(n) && !zGoolZoneIsNeighbor(n, zone))
                GoolZoneObjectsTerminate(n);
        }
    }
    gGoolCurZone = zone;
    gGoolObjZone = zone;
    if (sZoneSpawned) {
        header = (cZoneHeader*)CRASH_ITEM(zone, 0);
        GoolSpawnZoneObjects(zone);
        for (i = 0; i < (S32)header->neighbor_count && i < 8; i++) {
            cEntry* n = NSLookup(&header->neighbors[i]);
            if (!CRASH_ISERRORCODE(n) && n != zone)
                GoolSpawnZoneObjects(n);
        }
    }
}

// The current zone follows Crash, or without Crash the EvilEngine camera (c1 follows
// the camera path). It decides which worlds draw and where collision looks.
static void zGoolTrackZone()
{
    cVec at;
    cEntry* zone;

    if (gGoolCrash && gGoolCrash->handle.type == GOOL_HANDLE_OBJECT) {
        at = gGoolCrash->trans;
    } else {
        RwCamera* cam = globals.screen ? globals.screen->icam : NULL;
        RwMatrix* m;
        if (!cam || !RwCameraGetFrame(cam))
            return;
        m = RwFrameGetLTM(RwCameraGetFrame(cam));
        if (!m)
            return;
        zGoolMetersToUnits(&m->pos.x, &at.x);
    }
    if (gGoolCurZone && cSolidPointInZone(gGoolCurZone, &at))
        return;
    zone = gGoolCurZone ? cSolidZoneFindNeighbor(gGoolCurZone, &at) : NULL;
    if (!zone)
        zone = cSolidZoneFind(&at);
    if (zone && zone != gGoolCurZone)
        zGoolChangeZone(zone);
}

// ============================================================================
// No-clip for the object played on GameCube port 4, as EvilEngine's players have it
// (zCommonPlayer::Update_FlyCheatMode, zPlayer::HandleFlyCheat): with master cheats on,
// L1 + R1 + down on the D-pad (or L2 alone with friendly fly) toggles it. While it's on the
// object flies through everything: the stick moves it relative to the camera at 3 m/s (4x
// with a shoulder button held), C rises and D sinks; its GOOL code waits, nothing collides
// with it and no event reaches it.
// ============================================================================
#define NOCLIP_SPEED 3.0f     // m/s at full stick (zPlayer::HandleFlyCheat)
#define NOCLIP_FAST 4.0f      // with a shoulder button held
#define NOCLIP_RISE (1.56f * 7.0f) // m/s with C or D (LEVITATE_RATE * SOME_MOVE_CONSTANT)

static F32 zGoolNoclipStick(S32 raw)
{
    const S32 inner = 40, outer = 127; // zGame's xPadNormalizeAnalog(pad, 40, 127)
    F32 v;

    if (raw > -inner && raw < inner)
        return 0.0f;
    if (raw > 0)
        v = (F32)(raw - inner) / (F32)(outer - inner);
    else
        v = (F32)(raw + inner) / (F32)(outer - inner);
    if (v > 1.0f)
        v = 1.0f;
    if (v < -1.0f)
        v = -1.0f;
    return v;
}

static void zGoolNoclipEnd(const char* why)
{
    gool_object* obj = gGoolNoclipObj;
    cEntry* zone;

    gGoolNoclipObj = NULL;
    if (!obj || obj->handle.type != GOOL_HANDLE_OBJECT)
        return;
    obj->velocity.x = obj->velocity.y = obj->velocity.z = 0; // no fall speed saved up
    zone = cSolidZoneFind(&obj->trans);
    if (zone)
        obj->zone = zone;
    zGoolLog("no-clip off (%s)", why);
}

static void zGoolNoclipUpdate(F32 dt)
{
    gool_object* obj = gGoolCrash;
    // the controller that plays him: GameCube port 4, or the person's while a scene's player drives him (PLC1)
    S32 gcPort = sPadMode == ZGOOL_PAD_PORTS ? sGoolPadPorts[0] :
                 (sPadMode == ZGOOL_PAD_LEADER || sPadMode == ZGOOL_PAD_LEADER_DPAD) ? sPadLeaderPort : -1;
    xPad* pad;
    S32 toggle;

    if (gGoolNoclipObj && (gGoolNoclipObj != obj || gGoolNoclipObj->handle.type != GOOL_HANDLE_OBJECT))
        zGoolNoclipEnd("the object is gone");
    if (!obj || obj->handle.type != GOOL_HANDLE_OBJECT || gcPort < 0 || gcPort >= k_XPAD_MAX)
        return;
    pad = &mPad[gcPort];
    if (pad->state != ePad_Enabled)
        return;

    if (!globals.bAllowMasterCheats) {
        if (gGoolNoclipObj)
            zGoolNoclipEnd("master cheats are off");
        return;
    }
    if (globals.enableFriendlyFly)
        toggle = (pad->pressed & k_XPAD_L2) != 0;
    else
        toggle = (pad->on & k_XPAD_L1) && (pad->on & k_XPAD_R1) && (pad->pressed & k_XPAD_DOWN);
    if (toggle) {
        if (gGoolNoclipObj) {
            zGoolNoclipEnd("toggled");
        } else {
            gGoolNoclipObj = obj;
            obj->velocity.x = obj->velocity.y = obj->velocity.z = 0;
            zGoolLog("no-clip on");
        }
    }
    if (gGoolNoclipObj != obj)
        return;

    {
        // as zPlayer::HandleFlyCheat: the stick relative to the camera
        // EvilEngine only normalizes the active controller's sticks (xPadNormalizeAnalog in
        // zGame), so port 4's raw stick is read here, with the same dead zone (40 of 127)
        F32 x = -zGoolNoclipStick(pad->analog1.x); // flipped: right on the stick goes right on screen
        F32 z = -zGoolNoclipStick(pad->analog1.y); // pushing up is negative (zGoolPadRead)
        F32 angle = xatan2(x, z), mag, upm = zGoolUnitsPerMeterScaled();
        xMat4x3 cam;
        F32 dx, dy = 0.0f, dz;

        xMat4x3Copy(&cam, &zCamGetMatrix());
        angle = xClampAngle0_2PI(angle - xatan2(cam.right.z, cam.right.x));
        mag = MAX(xabs(x), xabs(z)) * dt * NOCLIP_SPEED;
        if (pad->on & (k_XPAD_L1 | k_XPAD_L2 | k_XPAD_R1 | k_XPAD_R2))
            mag *= NOCLIP_FAST;
        dx = isin(angle) * mag;
        dz = icos(angle) * mag;
        if (pad->on & k_XPAD_C)
            dy = NOCLIP_RISE * dt;
        else if (pad->on & k_XPAD_D)
            dy = -NOCLIP_RISE * dt;

        obj->trans.x += (S32)(dx * upm);
        obj->trans.y += (S32)(dy * upm);
        obj->trans.z += (S32)(dz * upm);
    }
}

static void zGoolSpawnLevelZone()
{
    cZoneHeader* header;
    S32 i;

    if (!gGoolCurZone)
        return;
    GoolSpawnZoneObjects(gGoolCurZone);
    header = (cZoneHeader*)CRASH_ITEM(gGoolCurZone, 0);
    for (i = 0; i < (S32)header->neighbor_count && i < 8; i++) {
        cEntry* n = NSLookup(&header->neighbors[i]);
        if (!CRASH_ISERRORCODE(n) && n != gGoolCurZone)
            GoolSpawnZoneObjects(n);
    }
}

// ----------------------------------------------------------------------------
// zCrashEnt
// ----------------------------------------------------------------------------

// ----------------------------------------------------------------------------
// Entity data: a zone entity item made of the asset's, for GOOL (obj->entity)
// ----------------------------------------------------------------------------

#define CENT_PATH_MAGIC 0x43504154 // 'CPAT'
#define CENT_PATH_MAX 1024

// A zone entity with no parent zone: its path is origin + point << scale (world units), where
// a zone entity's is its zone's corner + point << 2 (zCrashEntPathBase)
struct zCrashEntPath
{
    U32 magic;
    S32 scale;
    cVec origin;
    cZoneEntity entity; // path_points run on past the end
};

static void zCrashEntPathBase(const cZoneEntity* entity, cVec* origin, S32* scale)
{
    const zCrashEntPath* p = (const zCrashEntPath*)((const U8*)entity - (U32)(&((zCrashEntPath*)0)->entity));

    if (p->magic != CENT_PATH_MAGIC) { // not one of ours: as an mdat entity
        origin->x = origin->y = origin->z = 0;
        *scale = 0;
        return;
    }
    *origin = p->origin;
    *scale = p->scale;
}

// The path's points, from meters in the scene to world units around the first point, at the
// finest step that fits every point in 16 bits (4 units, as zones have, unless it's long).
// Done at each spawn: the world's origin and scale may have changed.
static void zCrashEntFillPath(zCrashEntPath* p, const zCrashEntEntity* e, U32 id)
{
    const xVec3* pts = (const xVec3*)(e + 1);
    S32 n = p->entity.path_length, i, k, scale = 2, far = 0;
    S32 base[3];

    for (i = 0; i < n; i++) {
        S32 u[3];
        zGoolMetersToUnits(&pts[i].x, u);
        for (k = 0; k < 3; k++) {
            S32 w = u[k] >> 8;
            if (i == 0)
                base[k] = w;
            w -= base[k];
            if (CRASH_ABS(w) > far)
                far = CRASH_ABS(w);
        }
    }
    while (scale < 12 && (far >> scale) > 0x7FFF)
        scale++;
    if ((far >> scale) > 0x7FFF)
        zGoolLog("entity 0x%08X: its path is too long to hold; far points are cut short", id);
    p->scale = scale;
    p->origin.x = base[0];
    p->origin.y = base[1];
    p->origin.z = base[2];
    for (i = 0; i < n; i++) {
        S32 u[3], d[3];
        zGoolMetersToUnits(&pts[i].x, u);
        for (k = 0; k < 3; k++) {
            d[k] = ((u[k] >> 8) - base[k] + (1 << (scale - 1))) >> scale;
            if (d[k] > 0x7FFF)
                d[k] = 0x7FFF;
            if (d[k] < -0x8000)
                d[k] = -0x8000;
        }
        p->entity.path_points[i].x = (S16)d[0];
        p->entity.path_points[i].y = (S16)d[1];
        p->entity.path_points[i].z = (S16)d[2];
    }
}

// ----------------------------------------------------------------------------
// Zone data: a zone of the object's own, made of the asset's (obj->zone)
// ----------------------------------------------------------------------------

// A zone entry (header, rect) that's in no level: GOOL reads its colors, flags, water and
// box from it as from the zone a zone entity's object lives in
struct zCrashEntOwnZone
{
    cEntry entry;     // items[0]: header, items[1]: rect, items[2]: end
    U8* moreItems[2];
    cZoneHeader header;
    cZoneRect rect;
};

typedef char zCrashEntZoneSize[(sizeof(zCrashEntZone) == 128 && sizeof(gool_colors) == 48) ? 1 : -1];

static void zCrashEntFillZone(zCrashEntOwnZone* z, const zCrashEntZone* a)
{
    S32 lo[3], hi[3], k;
    xVec3 water;

    cPlatformMemSet(z, 0, sizeof(*z));
    z->entry.magic = CRASH_MAGIC_HOST_ZONE;
    z->entry.eid = CRASH_EID_NONE;
    z->entry.type = eCrashEntry_ZDAT;
    z->entry.item_count = 2;
    z->entry.items[0] = (U8*)&z->header;
    z->moreItems[0] = (U8*)&z->rect;
    z->moreItems[1] = (U8*)(&z->rect + 1);

    z->header.paths_idx = 2; // no paths, no entities
    z->header.flags = a->zoneFlags;
    cPlatformMemCopy(&z->header.object_colors, a->objectColors, sizeof(gool_colors));
    cPlatformMemCopy(&z->header.player_colors, a->playerColors, sizeof(gool_colors));
    water.x = water.z = 0.0f;
    water.y = a->waterY;
    {
        S32 u[3];
        zGoolMetersToUnits(&water.x, u);
        z->header.water_y = u[1]; // compared with GOOL positions
    }

    // the box, in world units (GOOL units >> 8), as zone rects are
    zGoolMetersToUnits(&a->boundsMin.x, lo);
    zGoolMetersToUnits(&a->boundsMax.x, hi);
    for (k = 0; k < 3; k++) {
        lo[k] >>= 8;
        hi[k] >>= 8;
        if (hi[k] < lo[k]) {
            S32 t = lo[k];
            lo[k] = hi[k];
            hi[k] = t;
        }
    }
    z->rect.x = lo[0];
    z->rect.y = lo[1];
    z->rect.z = lo[2];
    z->rect.w = (U32)(hi[0] - lo[0]);
    z->rect.h = (U32)(hi[1] - lo[1]);
    z->rect.d = (U32)(hi[2] - lo[2]);
}

void zCrashEnt_Init(void* ent, void* asset)
{
    ((zCrashEnt*)ent)->Init((zCrashEntAsset*)asset);
}

void zCrashEnt::Init(zCrashEntAsset* a)
{
    xBaseInit(this, a);
    baseType = eBaseTypeCrashEntity; // whatever the asset says

    asset = a;
    eventFunc = EventCB;
    entityAsset = NULL;
    path = NULL;
    zoneAsset = NULL;
    zone = NULL;
    link = linkCount ? (xLinkAsset*)(a + 1) : NULL;
    const U8* after = (const U8*)(a + 1); // what follows: entity data, zone data, links
    if (a->flags & CENT_FLAG_ENTITY) {
        const zCrashEntEntity* e = (const zCrashEntEntity*)(a + 1);
        U32 n = e->pathLength;
        if (n > CENT_PATH_MAX) {
            zGoolLog("entity 0x%08X: %u path points is wrong (byte-swapped asset?); entity data left out", id, n);
        } else {
            entityAsset = e;
            after = (const U8*)(e + 1) + n * sizeof(xVec3);
            link = linkCount ? (xLinkAsset*)after : NULL;
            path = (zCrashEntPath*)cPlatformAlloc(sizeof(zCrashEntPath) + (n ? n - 1 : 0) * sizeof(cZoneEntityPathPoint), 4);
            if (!path)
                zGoolLog("entity 0x%08X: out of memory for its entity data", id);
        }
    }
    if (a->flags & CENT_FLAG_ZONE) {
        if ((a->flags & CENT_FLAG_ENTITY) && !entityAsset) {
            zGoolLog("entity 0x%08X: its zone data is left out too (it follows the entity data)", id);
        } else {
            zoneAsset = (const zCrashEntZone*)after;
            after = (const U8*)(zoneAsset + 1);
            link = linkCount ? (xLinkAsset*)after : NULL;
            zone = (zCrashEntOwnZone*)cPlatformAlloc(sizeof(zCrashEntOwnZone), 4);
            if (!zone)
                zGoolLog("entity 0x%08X: out of memory for its zone data", id);
        }
    }
    proxy = NULL;
    syncEntity = NULL;
    paused = 0;
    pendingSpawn = (a->flags & CENT_FLAG_SPAWN_ON_START) ? 1 : 0;
    pendingRetries = 0;

    zGoolRuntimeStart();
    if (a->flags & CENT_FLAG_REQUIRE_MAIN)
        gGoolRequireMain = 1;
    zGoolLevelLoad();

    gGoolStatus.assets++;
    zGoolLog("entity 0x%08X: GOOL asset 0x%08X (%s), subtype %d, flags 0x%X%s", id, a->goolID,
             a->goolID ? xSTAssetNameOrID(a->goolID) : "-", a->subtype, a->flags,
             (a->flags & CENT_FLAG_SPAWN_ON_START) ? "" : " (waits for a Run event)");
    if (sObjectCount < GOOL_OBJECT_MAX) {
        sWasAlive[sObjectCount] = 0;
        sObjects[sObjectCount++] = this;
    } else {
        zGoolLog("too many Crash entities (max %d)", GOOL_OBJECT_MAX);
    }
}

gool_object* zCrashEnt::GetGoolObject() const
{
    return proxy ? proxy->obj : NULL;
}

// The GOOL executable an entity runs: its GOOL asset, or (with no asset ID) the executable
// it names by EID. An EID always has bit 0 set; one that only makes sense byte-swapped was
// written little-endian, and is used with a message.
static cEntry* zCrashEntGool(const zCrashEntAsset* asset, U32 id)
{
    U32 e = asset->execEID;
    U32 swapped = (e >> 24) | ((e >> 8) & 0xFF00) | ((e << 8) & 0xFF0000) | (e << 24);
    cEntry* gool;
    char name[16];

    if (asset->goolID) {
        gool = zCrashAssets_Entry(asset->goolID, eCrashEntry_GOOL);
        if (!gool) {
            if (!xSTFindAsset(asset->goolID, NULL))
                zGoolLog("entity 0x%08X: GOOL asset 0x%08X isn't loaded", id, asset->goolID);
            else
                zGoolLog("entity 0x%08X: asset 0x%08X (%s) isn't a GOOL executable", id, asset->goolID,
                         xSTAssetNameOrID(asset->goolID));
        }
        return gool;
    }
    if (!e) {
        zGoolLog("entity 0x%08X names no GOOL asset", id);
        return NULL;
    }
    if (e & 1) {
        gool = NSLookupEID(e);
        if (!CRASH_ISERRORCODE(gool) && gool->type == eCrashEntry_GOOL)
            return gool;
    }
    if (swapped & 1) {
        gool = NSLookupEID(swapped);
        if (!CRASH_ISERRORCODE(gool) && gool->type == eCrashEntry_GOOL) {
            zGoolLog("entity 0x%08X: execEID 0x%08X is byte-swapped (%s); write it big-endian", id, e,
                     NSEIDToString(swapped, name));
            return gool;
        }
    }
    zGoolLog("entity 0x%08X: execEID 0x%08X isn't a loaded GOOL asset's executable", id, e);
    return NULL;
}

// The object's group (its handle subtype): the entity data's, or 3 (objects that update)
U16 zCrashEnt::Group() const
{
    return (entityAsset && entityAsset->group) ? entityAsset->group : 3;
}

// Nonzero for the objects Crash entities run (gGoolHost.zoneKeep)
static S32 zCrashEntZoneKeep(gool_object* obj)
{
    S32 i;

    for (i = 0; i < sObjectCount; i++) {
        if (sObjects[i]->GetGoolObject() == obj)
            return 1;
    }
    return 0;
}

S32 zCrashEnt::Spawn()
{
    gool_object* obj;
    gool_header* header;
    cEntry* gool;
    eid_t held;
    S32 exec, i;
    U32 argv[4];
    U32 argc, proxyFlags = 0;
    char name[16];

    if (GetGoolObject())
        return 1;
    gGoolStatus.spawnAttempts++;
    if (!zGoolLevelLoad()) {
        gGoolStatus.spawnFailures++;
        gGoolStatus.lastSpawnError = CRASH_ERROR_READ_FAILED;
        return 0;
    }

    gool = zCrashEntGool(asset, id);
    if (!gool) {
        gGoolStatus.spawnFailures++;
        gGoolStatus.lastSpawnError = CRASH_ERROR_INVALID_REF;
        return 0;
    }
    // the executable's own exec map index (its header's first word): GOOL creates objects by it
    exec = (S32)((gool_header*)CRASH_ITEM(gool, 0))->type;
    if (exec < 0 || exec >= CRASH_NSD_EXEC_COUNT) {
        zGoolLog("entity 0x%08X: GOOL executable %s has exec map index %d (0-63 can run)", id,
                 NSEIDToString(gool->eid, name), exec);
        gGoolStatus.spawnFailures++;
        gGoolStatus.lastSpawnError = CRASH_ERROR_INVALID_REF;
        return 0;
    }
    // another executable with the same index holds the slot: this one is put there while its
    // object is created (objects it creates of that index will be the other's)
    held = gCrashNS.ldat->exec_map[exec];
    if (held != gool->eid) {
        if (held != CRASH_EID_NONE)
            zGoolLog("entity 0x%08X: %s shares exec map index %d with another GOOL asset", id,
                     NSEIDToString(gool->eid, name), exec);
        gCrashNS.ldat->exec_map[exec] = gool->eid;
    }

    argc = asset->argc > 4 ? 4 : asset->argc;
    for (i = 0; i < (S32)argc; i++)
        argv[i] = (U32)asset->args[i];

    obj = GoolObjectCreate(&gGoolHandles[GOOL_LIST_SPAWNED], exec, asset->subtype, argc, argv, 1);
    if (held != gool->eid && held != CRASH_EID_NONE)
        gCrashNS.ldat->exec_map[exec] = held;
    if (CRASH_ISERRORCODE(obj)) {
        zGoolLog("entity 0x%08X: couldn't create GOOL object (exec %d, subtype %d): error %d", id, exec,
                 asset->subtype, (S32)obj);
        gGoolStatus.spawnFailures++;
        gGoolStatus.lastSpawnError = (S32)obj;
        return 0;
    }

    header = GoolObjectHeader(obj);
    if (header && header->category == 0x300) // enemies go where "find nearest" looks
        GoolObjectAddChild((gool_object*)&gGoolHandles[GOOL_LIST_ENEMIES], obj);

    // entity data, as c1 GoolObjectSpawn gives a zone entity's object its own
    if (entityAsset && path) {
        const zCrashEntEntity* e = entityAsset;
        cZoneEntity* en = &path->entity;
        path->magic = CENT_PATH_MAGIC;
        en->parent_zone = NULL;
        en->spawn_flags = e->spawnFlags;
        en->group = Group();
        en->id = e->spawnID;
        en->path_length = e->pathLength;
        en->init_flags_a = e->init[0];
        en->init_flags_b = e->init[1];
        en->init_flags_c = e->init[2];
        en->type = (U8)exec;
        en->subtype = (U8)asset->subtype;
        zCrashEntFillPath(path, e, id);
        obj->entity = en;
        obj->path_length = (S32)en->path_length << 8;
        obj->handle.subtype = en->group;
        obj->pid_flags = (U32)en->id << 8;
        if (!(en->spawn_flags & 1)) { // rotation initializer
            obj->rot.x = en->rot.x;
            obj->rot.y = en->rot.y;
            obj->rot.z = en->rot.z;
            obj->target_rot.x = obj->rot.x;
        }
        obj->mode_flags_a = ((S32)en->init_flags_a) << 8;
        obj->mode_flags_b = ((S32)en->init_flags_b) << 8;
        obj->mode_flags_c = ((S32)en->init_flags_c) << 8;
        if (en->path_length) // at the path's first point, as c1 places a zone entity's object
            GoolObjectOrientOnPath(obj, 0, &obj->trans);
    }

    if (asset->flags & CENT_FLAG_USE_POSITION) {
        zGoolMetersToUnits(&asset->position.x, &obj->trans.x);
        if (!entityAsset || (entityAsset->spawnFlags & 1)) { // the entity data's rotation wins
            obj->rot.x = CRASH_ANGLE12((S32)(asset->yaw * (4096.0f / 360.0f)));
            obj->target_rot.x = obj->rot.x;
        }
    } else if (asset->creatorID && !(entityAsset && entityAsset->pathLength)) { // start at the creator
        xBase* creator = zSceneFindObject(asset->creatorID);
        F32 pos[3];
        if (creator && gGoolBaseGetPosition && gGoolBaseGetPosition(creator, pos))
            zGoolMetersToUnits(pos, &obj->trans.x);
    }
    // no level zone owns it (zCrashEntZoneKeep). With zone data it has one of its own, as a zone
    // entity's object has its zone: colors, flags, water, box; the objects it creates share it.
    obj->zone = NULL;
    if (zoneAsset && zone) {
        zCrashEntFillZone(zone, zoneAsset);
        obj->zone = &zone->entry;
        obj->colors = obj == gGoolCrash ? zone->header.player_colors : zone->header.object_colors;
    }
    if (!gGoolCurZone) {
        cEntry* zone = cSolidZoneFind(&obj->trans);
        if (zone) {
            gGoolCurZone = zone;
            gGoolObjZone = zone;
        }
    }

    if (asset->flags & CENT_FLAG_ONLY_ACCEPTED) proxyFlags |= GOOL_PROXY_ONLY_ACCEPTED;
    if (asset->flags & CENT_FLAG_INHERIT_PROXY) proxyFlags |= GOOL_PROXY_INHERIT;
    proxy = zGoolEventBridgeBind(obj, this, proxyFlags);

    if (asset->creatorID) {
        xBase* creator = zSceneFindObject(asset->creatorID);
        if (creator)
            obj->creator = zGoolForeignFor(creator);
    }
    if (paused)
        obj->handle.subtype = 0;

    gGoolStatus.spawned++;
    {
        S32 units[3];
        F32 m[3];
        units[0] = obj->trans.x;
        units[1] = obj->trans.y;
        units[2] = obj->trans.z;
        zGoolUnitsToMeters(units, m);
        zGoolLog("entity 0x%08X: spawned %s (exec %d, subtype %d) at %d,%d,%d cm%s", id, NSEIDToString(gool->eid, name),
                 exec, asset->subtype, (S32)(m[0] * 100.0f), (S32)(m[1] * 100.0f), (S32)(m[2] * 100.0f),
                 (obj == gGoolCrash) ? " (Crash, the main object)" : "");
    }
    return 1;
}

void zCrashEnt::Despawn(S32 terminate)
{
    gool_object* obj = GetGoolObject();

    if (!obj)
        return;
    if (terminate)
        GoolObjectTerminate(obj, 0); // sends GOOL_EVENT_TERMINATE first
    else
        GoolObjectKill(obj, 0);
    if (proxy)
        proxy->obj = NULL;
}

void zCrashEnt::SyncEntity()
{
    gool_object* obj = GetGoolObject();
    xEnt* ent;
    xMat4x3* mat;

    if (!obj || !asset->syncEntityID)
        return;
    if (!syncEntity)
        syncEntity = zSceneFindObject(asset->syncEntityID);
    if (!syncEntity || !(syncEntity->baseFlags & k_XBASE_IS_ENTITY))
        return;
    ent = (xEnt*)syncEntity;
    if (!ent->model || !ent->model->Mat)
        return;
    mat = (xMat4x3*)ent->model->Mat;
    if (asset->flags & CENT_FLAG_SYNC_ROTATION) {
        const F32 toRad = 2.0f * 3.14159265f / 4096.0f;
        xMat3x3Euler(mat, CRASH_ANGLE12(obj->rot.x) * toRad, CRASH_ANGLE12(obj->rot.y) * toRad,
                     CRASH_ANGLE12(obj->rot.z) * toRad);
    }
    zGoolUnitsToMeters(&obj->trans.x, &mat->pos.x);
}

void zCrashEnt::EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32)
{
    zCrashEnt* self = (zCrashEnt*)to;
    gool_object* obj;

    if (self->proxy && self->proxy->emitting)
        return; // a GOOL event converted for this proxy: zEntEvent fires its links

    switch (toEvent) {
    case eEventRun:
        if (!self->GetGoolObject()) {
            self->Spawn();
            return;
        }
        break; // already running: GOOL code may want it
    case eEventDestroy:
        self->Despawn(1);
        return;
    case eEventReset: { // respawn if it was running (scene resets send this to everything)
        S32 wasRunning = self->GetGoolObject() != NULL;
        self->Despawn(0);
        if (wasRunning)
            self->Spawn();
        return;
    }
    case eEventEnable:
    case eEventDisable:
        self->paused = toEvent == eEventDisable;
        obj = self->GetGoolObject();
        if (obj)
            obj->handle.subtype = self->paused ? 0 : self->Group(); // group 3 objects update
        return;
    case eEventVisible:
    case eEventInvisible:
        obj = self->GetGoolObject();
        if (obj) {
            if (toEvent == eEventInvisible)
                obj->status_b |= GOOL_FLAG_INVISIBLE;
            else
                obj->status_b &= ~GOOL_FLAG_INVISIBLE;
        }
        return;
    }

    obj = self->GetGoolObject();
    if (!obj || !self->proxy)
        return;
    self->proxy->emitting = 1;
    zGoolEventBridgeSendToGool(from, obj, toEvent, toParam);
    if (self->proxy)
        self->proxy->emitting = 0;
}

// ----------------------------------------------------------------------------
// Scene
// ----------------------------------------------------------------------------

static void zGoolStartPending()
{
    S32 i;

    if (!sLevelReady)
        sZoneSpawned = 0;
    for (i = 0; i < sObjectCount; i++) {
        zCrashEnt* o = sObjects[i];
        if (o->pendingSpawn) {
            o->pendingSpawn = 0;
            if (o->Spawn() == SPAWN_NOT_READY && o->pendingRetries < 30) {
                o->pendingSpawn = 1; // the level may still be named by another asset
                o->pendingRetries++;
            }
            if ((o->asset->flags & CENT_FLAG_SPAWN_ZONE) && sLevelReady > 0 && !sZoneSpawned) {
                zGoolSpawnLevelZone();
                sZoneSpawned = 1;
            }
        }
    }
}

// Counts live objects and reports assets whose object died (GOOL objects often kill
// themselves: out of their zone, fallen out of the level, missing data)
static void zGoolReportObjects()
{
    S32 i, alive = 0;

    if (gGoolObjects) {
        for (i = 0; i < GOOL_OBJECT_COUNT; i++) {
            if (gGoolObjects[i].handle.type == GOOL_HANDLE_OBJECT)
                alive++;
        }
    }
    if (gGoolCrash && gGoolCrash->handle.type == GOOL_HANDLE_OBJECT)
        alive++;
    gGoolStatus.alive = alive;
    gGoolStatus.pageBytes = gCrashNS.bytes_loaded;

    for (i = 0; i < sObjectCount; i++) {
        gool_object* obj = sObjects[i]->GetGoolObject();
        S32 now = obj && obj->handle.type == GOOL_HANDLE_OBJECT;
        if (sWasAlive[i] && !now)
            zGoolLog("entity 0x%08X: its GOOL object is gone (killed by its own code or the level)", sObjects[i]->id);
        sWasAlive[i] = (U8)now;
    }
}

void zGoolObject_SceneUpdate(F32 dt)
{
    S32 steps = 0, i;

    if (!sRuntimeStarted)
        return;
    zGoolStartPending();
    if (sLevelReady <= 0)
        return;

    // driven by the party: the stick and the followers' directions are relative to the camera's view of him
    gGoolCamRotXZ = 0;
    if (sPadMode != ZGOOL_PAD_PORTS && sCrashDrawnValid) {
        const xMat4x3& cam = zCamGetMatrix();
        F32 fx = sCrashDrawn[0] - cam.pos.x, fz = sCrashDrawn[2] - cam.pos.z;
        if (fx * fx + fz * fz > 0.0001f) {
            // up (0x800) goes away from the camera
            S32 ahead = (S32)(xatan2(fx, fz) * (4096.0f / (2.0f * M_PI)));
            sPadAngleOffset = CRASH_ANGLE12(ahead - 0x800);
        }
        gGoolCamRotXZ = sPadAngleOffset;
    }
    zGoolNoclipUpdate(dt);
    zGoolTrackZone();
    sAccum += dt;
    while (sAccum >= GOOL_STEP && steps < GOOL_MAX_STEPS) {
        zGoolForeignSync();
        zGoolRender_BeginStep();
        GoolFrame(1);
        gGoolStatus.frames++;
        sAccum -= GOOL_STEP;
        steps++;
    }
    zGoolReportObjects();
    if (sAccum > GOOL_STEP)
        sAccum = 0.0f; // too far behind: drop the backlog rather than spiral

    // entities that follow GOOL objects move smoothly too; and what entities collide with is where
    // the objects are drawn
    zGoolRender_InterpBegin(zGoolObject_StepFraction());
    for (i = 0; i < sObjectCount; i++)
        sObjects[i]->SyncEntity();
    sCrashDrawnValid = 0;
    if (gGoolCrash && gGoolCrash->handle.type == GOOL_HANDLE_OBJECT) { // where Crash is drawn, for the party
        S32 units[3];
        units[0] = gGoolCrash->trans.x;
        units[1] = gGoolCrash->trans.y;
        units[2] = gGoolCrash->trans.z;
        zGoolUnitsToMeters(units, sCrashDrawn);
        sCrashDrawnValid = 1;
    }
    zGoolCollide_UpdateBounds();
    zGoolRender_InterpEnd();

    zGoolDeathUpdate(dt); // a death that's over: he's made again

    zGoolHurtEntities(dt); // GOOL enemies hurt the EvilEngine characters touching them

    zGoolCarryRiders(); // entities standing on moving GOOL objects go with them
}

// ----------------------------------------------------------------------------
// Riders: entities standing on GOOL objects move with them (zGoolCollide reports who
// stands on what while entities collide; the carrying follows the objects' smoothed
// positions, so a rider moves as smoothly as the platform is drawn)
// ----------------------------------------------------------------------------

#define GOOL_RIDER_MAX 8

S32 gGoolCarryEntities = 1;
S32 gGoolCarryTurn = 1; // riders of a turning object turn with it

struct zGoolRider
{
    xEnt* ent;
    gool_object* obj;
    U32 seen;   // sRiderFrame it last stood on obj
    S32 placed; // last is valid
    cVec last;  // obj's smoothed position when last carried
    S32 lastYaw; // and its turn (c1 angle)
};

static zGoolRider sRiders[GOOL_RIDER_MAX];
static U32 sRiderFrame;

static void zGoolRiderStanding(const void* entity, gool_object* obj)
{
    xEnt* ent = (xEnt*)entity;
    zGoolRider* free = NULL;
    S32 i;

    if (!gGoolCarryEntities || !ent || !obj)
        return;
    for (i = 0; i < GOOL_RIDER_MAX; i++) {
        zGoolRider* r = &sRiders[i];
        if (r->ent == ent) {
            if (r->obj != obj) { // stepped onto another object
                r->obj = obj;
                r->placed = 0;
            }
            r->seen = sRiderFrame;
            return;
        }
        if (!r->ent && !free)
            free = r;
    }
    if (!free)
        return;
    free->ent = ent;
    free->obj = obj;
    free->seen = sRiderFrame;
    free->placed = 0;
}

static void zGoolMoveEntity(xEnt* ent, const xVec3* d)
{
    if (ent->model && ent->model->Mat) {
        xMat4x3* m = (xMat4x3*)ent->model->Mat;
        xVec3AddTo(&m->pos, d);
    }
    if (ent->frame) {
        xVec3AddTo(&ent->frame->mat.pos, d);
        xVec3AddTo(&ent->frame->oldmat.pos, d); // carried, not moved by itself: no extra speed
    }
    if (ent->bound.type == k_XBOUNDTYPE_SPHERE)
        xVec3AddTo(&ent->bound.sph.center, d);
    else if (ent->bound.type == k_XBOUNDTYPE_BOX || ent->bound.type == k_XBOUNDTYPE_OBB)
        xVec3AddTo(&ent->bound.box.center, d);
}

// Turns v about the vertical by the angle whose cosine and sine are c and s: the sense
// xMat3x3RotY and c1's model matrices share (x' = c x + s z, z' = -s x + c z)
static inline void zGoolTurnVec(xVec3* v, F32 c, F32 s)
{
    F32 x = v->x, z = v->z;
    v->x = c * x + s * z;
    v->z = -s * x + c * z;
}

static inline void zGoolTurnMat(xMat4x3* m, F32 c, F32 s)
{
    zGoolTurnVec(&m->right, c, s);
    zGoolTurnVec(&m->up, c, s);
    zGoolTurnVec(&m->at, c, s);
}

// Turns ent by angle (radians) about the vertical line through center (meters)
static void zGoolTurnEntity(xEnt* ent, const xVec3* center, F32 angle)
{
    F32 c = icos(angle), s = isin(angle);
    xVec3 pos, off, d;

    if (!ent->model || !ent->model->Mat)
        return;
    pos = ((xMat4x3*)ent->model->Mat)->pos;
    off.x = pos.x - center->x;
    off.y = 0.0f;
    off.z = pos.z - center->z;
    d = off;
    zGoolTurnVec(&d, c, s);
    d.x -= off.x;
    d.y = 0.0f;
    d.z -= off.z;
    zGoolMoveEntity(ent, &d); // around the platform's center

    // and facing: the matrices, and the yaw EvilEngine rebuilds them from
    zGoolTurnMat((xMat4x3*)ent->model->Mat, c, s);
    if (ent->frame) {
        zGoolTurnMat(&ent->frame->mat, c, s);
        zGoolTurnMat(&ent->frame->oldmat, c, s); // carried, not turned by itself
        if (xabs(ent->frame->rot.axis.x) < 0.01f && ent->frame->rot.axis.y > 0.99f && xabs(ent->frame->rot.axis.z) < 0.01f)
            ent->frame->rot.angle = xAngleClamp(ent->frame->rot.angle + angle);
    }
}

static void zGoolCarryRiders()
{
    F32 t = zGoolObject_StepFraction(), u2m = 1.0f / zGoolUnitsPerMeterScaled();
    S32 i;

    sRiderFrame++;
    for (i = 0; i < GOOL_RIDER_MAX; i++) {
        zGoolRider* r = &sRiders[i];
        cVec now;
        xVec3 d;

        if (!r->ent)
            continue;
        if (!gGoolCarryEntities || sRiderFrame - r->seen > 2 || !r->obj || r->obj->handle.type != GOOL_HANDLE_OBJECT
            || r->obj == gGoolNoclipObj) {
            r->ent = NULL; // stepped off, or the object is gone
            continue;
        }
        S32 yaw, dyaw;
        zGoolRender_SmoothPose(r->obj, t, &now, &yaw);
        if (!r->placed) {
            r->last = now;
            r->lastYaw = yaw;
            r->placed = 1;
            continue;
        }
        dyaw = ((yaw - r->lastYaw + 0x800) & 0xFFF) - 0x800; // the short way round
        r->lastYaw = yaw;
        d.x = (F32)(now.x - r->last.x) * u2m;
        d.y = (F32)(now.y - r->last.y) * u2m;
        d.z = (F32)(now.z - r->last.z) * u2m;
        r->last = now;
        if (xabs(d.x) > 2.0f || xabs(d.y) > 2.0f || xabs(d.z) > 2.0f)
            continue; // a jump (teleport, respawn): don't fling the rider
        if (d.x != 0.0f || d.y != 0.0f || d.z != 0.0f)
            zGoolMoveEntity(r->ent, &d);
        if (dyaw && gGoolCarryTurn && CRASH_ABS(dyaw) < 0x400) { // less than a quarter turn a frame
            xVec3 center;
            zGoolUnitsToMeters(&now.x, &center.x);
            zGoolTurnEntity(r->ent, &center, (F32)dyaw * (2.0f * 3.14159265f / 4096.0f));
        }
    }
}

// gGoolCollideIgnore: an entity doesn't collide with the GOOL object it follows
static S32 zGoolCollideIgnoreFollowed(const void* entity, gool_object* obj)
{
    if (entity && entity == sCrashBody)
        return 1; // Crash's stand-in: GOOL objects meet Crash himself
    const xBase* base = (const xBase*)entity;
    S32 i;

    for (i = 0; i < sObjectCount; i++) {
        zCrashEnt* o = sObjects[i];
        if (o->GetGoolObject() != obj)
            continue;
        if (o->syncEntity == base || (o->asset && o->asset->syncEntityID && o->asset->syncEntityID == base->id))
            return 1;
    }
    return 0;
}

S32 zGoolObject_IsFollower(const xBase* base)
{
    if (base && base == sCrashBody)
        return 1; // Crash's stand-in goes where he is
    S32 i;

    for (i = 0; i < sObjectCount; i++) {
        zCrashEnt* o = sObjects[i];
        if (o->syncEntity == base || (base && o->asset && o->asset->syncEntityID && o->asset->syncEntityID == base->id))
            return 1;
    }
    return 0;
}

F32 zGoolObject_StepFraction()
{
    F32 t = sAccum / GOOL_STEP;
    if (t < 0.0f)
        t = 0.0f;
    if (t > 1.0f)
        t = 1.0f;
    return t;
}

void zGoolObject_SceneReset()
{
    S32 i;

    sCrashDeath = CRASH_ALIVE; // the reset is what a death leads to: it's over
    sCrashRestartWanted = 0;

    if (!sRuntimeStarted)
        return;
    for (i = 0; i < sObjectCount; i++) {
        zCrashEnt* o = sObjects[i];
        o->Despawn(0);
        o->paused = 0;
        o->pendingSpawn = (o->asset->flags & CENT_FLAG_SPAWN_ON_START) ? 1 : 0;
        o->pendingRetries = 0;
        sWasAlive[i] = 0;
    }
    if (sLevelReady > 0) {
        // level objects go away and come back fresh, as if the level restarted
        if (sZoneSpawned && gGoolCurZone) {
            cZoneHeader* header = (cZoneHeader*)CRASH_ITEM(gGoolCurZone, 0);
            GoolZoneObjectsTerminate(gGoolCurZone);
            for (i = 0; i < (S32)header->neighbor_count && i < 8; i++) {
                cEntry* n = NSLookup(&header->neighbors[i]);
                if (!CRASH_ISERRORCODE(n) && n != gGoolCurZone)
                    GoolZoneObjectsTerminate(n);
            }
        }
        cPlatformMemSet(gGoolSpawns, 0, sizeof(gGoolSpawns));
        GoolInitLevelSpawns(gCrashNS.lid);
        cSolidReset();
    }
    sZoneSpawned = 0;
    sAccum = 0.0f;
}

void zGoolObject_SceneExit()
{
    // the level's table and the Crash environments go with the scene, whether or not a
    // Crash entity started the runtime
    zCrashEnv_SceneExit();
    zGoolCollide_Reset(); // the objects' bounds and who was hit go with the object pool
    zGoolAttackReset();
    sPadMode = ZGOOL_PAD_PORTS; // a party drives Crash scene by scene
    sCrashDrawnValid = 0;
    sCrashBody = NULL;
    sCrashHurtEvent = -1; // the next scene's Crash may be another executable
    sCrashRestartWanted = 0;
    sCrashDeath = CRASH_ALIVE;
    gGoolCamRotXZ = 0;
    if (!sRuntimeStarted) {
        zGoolRender_SceneExit();
        cNSKill();
        sLevelReady = 0;
        return;
    }
    // the scene heap holds the level and the object pool; drop every reference to them
    zGoolRender_SceneExit();
    zGoolShadow_SceneExit();
    cSolidLevelKill();
    cNSKill();
    gGoolObjects = NULL;
    gGoolPlayer = NULL;
    gGoolCrash = NULL;
    gGoolNoclipObj = NULL;
    cPlatformMemSet(sRiders, 0, sizeof(sRiders));
    gGoolCurZone = NULL;
    gGoolObjZone = NULL;
    gGoolRequireMain = 0;
    zGoolEventBridgeReset();
    sObjectCount = 0;
    sRuntimeStarted = 0;
    cPlatformMemSet(&gGoolStatus, 0, sizeof(gGoolStatus));
    sLevelReady = 0;
    sZoneSpawned = 0;
    sAccum = 0.0f;
}

// ----------------------------------------------------------------------------
// Crash in another game's party (allgames/zAllGames.cpp)
// ----------------------------------------------------------------------------

void zGoolObject_SetPadMode(S32 mode, S32 gcPort, U32 fakeHeld)
{
    if (mode == ZGOOL_PAD_FAKE && sPadMode != ZGOOL_PAD_FAKE && gGoolNoclipObj)
        zGoolNoclipEnd("nobody plays Crash now");
    sPadMode = mode;
    sPadLeaderPort = gcPort;
    sPadFakeHeld = fakeHeld;
}

S32 zGoolObject_PadAngleOffset()
{
    return sPadMode != ZGOOL_PAD_PORTS ? sPadAngleOffset : 0;
}

S32 zGoolObject_CrashAlive()
{
    return gGoolCrash && gGoolCrash->handle.type == GOOL_HANDLE_OBJECT && !(gGoolCrash->status_a & GOOL_FLAG_DYING);
}

S32 zGoolObject_CrashPosition(F32* pos)
{
    if (!gGoolCrash || gGoolCrash->handle.type != GOOL_HANDLE_OBJECT)
        return 0;
    if (sCrashDrawnValid) {
        pos[0] = sCrashDrawn[0];
        pos[1] = sCrashDrawn[1];
        pos[2] = sCrashDrawn[2];
    } else {
        S32 units[3];
        units[0] = gGoolCrash->trans.x;
        units[1] = gGoolCrash->trans.y;
        units[2] = gGoolCrash->trans.z;
        zGoolUnitsToMeters(units, pos);
    }
    return 1;
}

S32 zGoolObject_CrashOnGround()
{
    return gGoolCrash && gGoolCrash->handle.type == GOOL_HANDLE_OBJECT &&
           (gGoolCrash->status_a & (GOOL_FLAG_ON_FLOOR | GOOL_FLAG_ATOP_OBJECT | GOOL_FLAG_GROUNDLAND)) != 0;
}

void zGoolObject_CrashTeleport(const F32* pos)
{
    if (!gGoolCrash || gGoolCrash->handle.type != GOOL_HANDLE_OBJECT)
        return;
    zGoolMetersToUnits(pos, &gGoolCrash->trans.x);
    gGoolCrash->velocity.x = gGoolCrash->velocity.y = gGoolCrash->velocity.z = 0;
    gGoolCrash->speed = 0;
    sCrashDrawn[0] = pos[0];
    sCrashDrawn[1] = pos[1];
    sCrashDrawn[2] = pos[2];
    sCrashDrawnValid = 1;
}

F32 zGoolObject_CrashYaw()
{
    if (!gGoolCrash || gGoolCrash->handle.type != GOOL_HANDLE_OBJECT)
        return 0.0f;
    // c1 angles: 0x1000 a turn; he moves along (sin, cos) of rot.x, as an entity faces along its at vector
    return (F32)CRASH_ANGLE12(gGoolCrash->rot.x) * (360.0f / 4096.0f);
}

static void zGoolCrashRevive(const F32* pos, S32 angle);

S32 zGoolObject_SpawnCrash(const F32* pos, F32 yaw)
{
    gool_object* obj;
    S32 angle = CRASH_ANGLE12((S32)(yaw * (4096.0f / 360.0f)));

    zGoolRuntimeStart();
    if (!zGoolLevelLoad())
        return 0;
    if (zGoolObject_CrashAlive()) {
        zGoolObject_CrashTeleport(pos);
        gGoolCrash->rot.x = gGoolCrash->target_rot.x = angle;
        return 1;
    }
    if (!gCrashNS.ldat || gCrashNS.ldat->exec_map[0] == CRASH_EID_NONE) {
        zGoolLog("Crash: no GOOL executable with exec map index 0 is loaded (PLC1.HIP?)");
        return 0;
    }
    if (gGoolCrash && gGoolCrash->handle.type == GOOL_HANDLE_OBJECT) {
        zGoolCrashRevive(pos, angle); // there, but dying: c1 keeps its main object and revives it
        return 1;
    }
    obj = GoolObjectCreate(&gGoolHandles[GOOL_LIST_MAIN], 0, 0, 0, NULL, 1); // exec 0, subtype 0: the main object
    if (CRASH_ISERRORCODE(obj) || !obj) {
        zGoolLog("Crash: couldn't create him: error %d", (S32)obj);
        return 0;
    }
    zGoolMetersToUnits(pos, &obj->trans.x);
    obj->rot.x = obj->target_rot.x = angle;
    obj->velocity.x = obj->velocity.y = obj->velocity.z = 0;
    if (!gGoolCurZone) {
        cEntry* zone = cSolidZoneFind(&obj->trans);
        if (zone) {
            gGoolCurZone = zone;
            gGoolObjZone = zone;
        }
    }
    sCrashDrawn[0] = pos[0];
    sCrashDrawn[1] = pos[1];
    sCrashDrawn[2] = pos[2];
    sCrashDrawnValid = 1;
    zGoolLog("Crash: made at %d,%d,%d cm", (S32)(pos[0] * 100.0f), (S32)(pos[1] * 100.0f), (S32)(pos[2] * 100.0f));
    return 1;
}

// c1 never kills Crash outside the title screen (GoolObjectKill keeps him): LevelRestart sends him RESPAWN, which his
// code takes back to how he starts, then puts him at the checkpoint, still, with nothing under him (level.c)
static void zGoolCrashRevive(const F32* pos, S32 angle)
{
    gool_object* collider;

    if (gGoolCrash == gGoolNoclipObj)
        zGoolNoclipEnd("Crash is made again");
    zGoolForeignSync();
    GoolSendEvent(NULL, gGoolCrash, GOOL_EVENT_RESPAWN, 0, NULL);
    if (!gGoolCrash || gGoolCrash->handle.type != GOOL_HANDLE_OBJECT)
        return;
    zGoolObject_CrashTeleport(pos); // and still
    gGoolCrash->rot.x = gGoolCrash->target_rot.x = angle;
    gGoolCrash->floor_impact_stamp = 0;
    if ((collider = gGoolCrash->collider)) {
        collider->collider = NULL;
        gGoolCrash->collider = NULL;
    }
    if (!gGoolCrash->zone || !gGoolCurZone) {
        cEntry* zone = cSolidZoneFind(&gGoolCrash->trans);
        if (zone) {
            gGoolCrash->zone = zone;
            if (!gGoolCurZone) {
                gGoolCurZone = zone;
                gGoolObjZone = zone;
            }
        }
    }
    zGoolLog("Crash: back at %d,%d,%d cm (RESPAWN)%s", (S32)(pos[0] * 100.0f), (S32)(pos[1] * 100.0f),
             (S32)(pos[2] * 100.0f), (gGoolCrash->status_a & GOOL_FLAG_DYING) ? "; his code still has him dying" : "");
}

S32 zGoolObject_RespawnCrash(const F32* pos, F32 yaw)
{
    sCrashRestartWanted = 0;
    sCrashDeath = CRASH_ALIVE;
    if (sRuntimeStarted && gGoolCrash && gGoolCrash->handle.type == GOOL_HANDLE_OBJECT) {
        zGoolCrashRevive(pos, CRASH_ANGLE12((S32)(yaw * (4096.0f / 360.0f))));
        return 1;
    }
    return zGoolObject_SpawnCrash(pos, yaw);
}

void zGoolObject_SetCrashBody(xEnt* body)
{
    sCrashBody = body;
}

// The events tried, in order, to hurt Crash: HIT is what c1's enemies send him (his code takes Aku Aku's mask, or his
// life, and makes him briefly invincible); PLAYER_DAMAGE if his executable takes that instead. An event his code
// ignores leaves his state alone, so the next one is tried; the one that worked is kept for the rest of the scene.
static const U32 sCrashHurtEvents[] = { GOOL_EVENT_HIT, GOOL_EVENT_PLAYER_DAMAGE };

static S32 zGoolCrashHurtWith(gool_object* sender, U32 event)
{
    gool_object* crash = gGoolCrash;
    U32 state = crash->state, stamp = crash->state_stamp, invincible = crash->invincibility_state;
    U32 arg = 0;

    GoolSendEvent(sender, crash, event, 1, &arg);
    if (gGoolCrash != crash || crash->handle.type != GOOL_HANDLE_OBJECT)
        return 1; // it killed him
    return crash->state != state || crash->state_stamp != stamp || crash->invincibility_state != invincible;
}

void zGoolObject_HurtCrash(xBase* from)
{
    gool_object* sender;
    S32 i;

    if (!zGoolObject_CrashAlive() || sCrashDeath == CRASH_DYING)
        return;
    zGoolForeignSync();
    sender = from ? zGoolForeignFor(from) : NULL;
    if (sender == gGoolCrash)
        sender = NULL; // his own player (his proxy) hurting him
    if (sCrashHurtEvent >= 0) {
        zGoolCrashHurtWith(sender, sCrashHurtEvents[sCrashHurtEvent]);
        return;
    }
    if (gGoolCrash->invincibility_state >= 2 && gGoolCrash->invincibility_state <= 4)
        return; // invincible (just hurt, or Aku Aku's third mask): nothing to learn from this hit
    for (i = 0; i < (S32)(sizeof(sCrashHurtEvents) / sizeof(sCrashHurtEvents[0])); i++) {
        if (zGoolCrashHurtWith(sender, sCrashHurtEvents[i])) {
            sCrashHurtEvent = i;
            zGoolLog("Crash: EvilEngine damage hurts him with GOOL event 0x%X", sCrashHurtEvents[i]);
            return;
        }
        if (!zGoolObject_CrashAlive())
            return;
    }
    zGoolLog("Crash: his GOOL code ignored every hurt event (HIT, PLAYER_DAMAGE)");
}

static S32 zGoolGridAddList(xGridBound** head, xEnt** out, S32 n, S32 max)
{
    xGridIterator it;
    xGridBound* cell = xGridIterFirstCell(head, it);

    while (cell) {
        xEnt* ent = (xEnt*)cell->data;
        if (!cell->deleted && ent && n < max) {
            S32 k;
            for (k = 0; k < n && out[k] != ent; k++) {
            }
            if (k == n)
                out[n++] = ent;
        }
        cell = xGridIterNextCell(it); // closes the iterator at the end
    }
    return n;
}

S32 zGoolObject_GridNPCs(xEnt** out, S32 max)
{
    xGrid* grid = &npcs_grid;
    S32 n = 0, gx, gz;

    if (!out || max <= 0 || !grid->cells || !grid->nx || !grid->nz)
        return 0;
    for (gz = 0; gz < grid->nz; gz++) {
        for (gx = 0; gx < grid->nx; gx++)
            n = zGoolGridAddList(grid->cells + gz * grid->nx + gx, out, n, max);
    }
    return zGoolGridAddList(&grid->other, out, n, max); // the ones too big for a cell
}

xEnt* zGoolObject_CrashFloorEntity()
{
    if (!zGoolObject_CrashAlive())
        return NULL;
    return zGoolEnv_FloorEntity(gGoolCrash);
}

F32 zGoolObject_GoolGravity()
{
    return 4000.0f * 1024.0f / zGoolUnitsPerMeterScaled(); // velocity drops 4000 * scale a tick, scale / 1024 seconds
}

void zGoolObject_LaunchCrash(const F32* vel)
{
    F32 upm = zGoolUnitsPerMeterScaled();

    if (!zGoolObject_CrashAlive() || gGoolCrash == gGoolNoclipObj)
        return;
    gGoolCrash->velocity.x = (S32)(vel[0] * upm);
    gGoolCrash->velocity.y = (S32)(vel[1] * upm);
    gGoolCrash->velocity.z = (S32)(vel[2] * upm);
    gGoolCrash->status_a &= ~GOOL_FLAG_GROUNDLAND; // off the ground (c1 clears it too once he rises)
    zGoolLog("Crash: launched at %d,%d,%d cm/s", (S32)(vel[0] * 100.0f), (S32)(vel[1] * 100.0f), (S32)(vel[2] * 100.0f));
}

void zGoolObject_CrashSetHidden(S32 hidden)
{
    if (!zGoolObject_CrashAlive())
        return;
    if (hidden)
        gGoolCrash->status_b |= GOOL_FLAG_INVISIBLE;
    else
        gGoolCrash->status_b &= ~GOOL_FLAG_INVISIBLE;
}

zGoolProxyLink* zGoolObject_BindCrashProxy(xBase* proxy)
{
    zGoolProxyLink* link;

    if (!proxy || !zGoolObject_CrashAlive())
        return NULL;
    link = zGoolEventBridgeFindProxy(proxy);
    if (link && link->obj == gGoolCrash)
        return link;
    link = zGoolEventBridgeBind(gGoolCrash, proxy, 0);
    zGoolLog("Crash: his events now reach the player's links (%s)", link ? "bound" : "the proxy table is full");
    return link;
}

S32 zGoolObject_SendToCrash(xBase* from, U32 eeEvent, const F32* params)
{
    if (!zGoolObject_CrashAlive())
        return 0;
    zGoolForeignSync();
    return zGoolEventBridgeSendToGool(from, gGoolCrash, eeEvent, params);
}

// ----------------------------------------------------------------------------
// GOOL enemies hurt EvilEngine's players and NPCs
// ----------------------------------------------------------------------------

S32 gGoolEnemiesHurtEntities = 1;
S32 gGoolEnemyDamage = 10;

#define GOOL_HURT_MAX 16
#define GOOL_GRID_NPC_MAX 256
#define GOOL_HURT_COOLDOWN 1.0f

struct zGoolHurt
{
    xEnt* ent;
    F32 timer;
};
static zGoolHurt sHurt[GOOL_HURT_MAX];

static S32 zGoolHurtReady(xEnt* ent, F32 dt)
{
    S32 i, free = -1;
    for (i = 0; i < GOOL_HURT_MAX; i++) {
        if (sHurt[i].ent == ent)
            return sHurt[i].timer <= 0.0f;
        if (free < 0 && (!sHurt[i].ent || sHurt[i].timer <= -1.0f))
            free = i;
    }
    return free >= 0;
}

static void zGoolHurtMark(xEnt* ent)
{
    S32 i, slot = -1;
    for (i = 0; i < GOOL_HURT_MAX && slot < 0; i++)
        if (sHurt[i].ent == ent)
            slot = i;
    for (i = 0; i < GOOL_HURT_MAX && slot < 0; i++)
        if (!sHurt[i].ent || sHurt[i].timer <= -1.0f)
            slot = i;
    if (slot < 0)
        return;
    sHurt[slot].ent = ent;
    sHurt[slot].timer = GOOL_HURT_COOLDOWN;
}

static void zGoolHurtEntity(xEnt* ent, F32 dt)
{
    F32 center[3], radius;
    gool_object* enemy;

    if (!ent || ent == sCrashBody || !(ent->baseFlags & k_XBASE_IS_ENTITY) || !xBaseIsEnabled(ent))
        return;
    if (!(ent->collType & (k_XENT_COLLTYPE_PC | k_XENT_COLLTYPE_NPC)))
        return;
#ifdef k_XENT_COLLTYPE_INHIBIT
    if (ent->collType & k_XENT_COLLTYPE_INHIBIT)
        return;
#endif
    if (!(ent->flags & k_XENT_IS_VISIBLE) || zGoolObject_IsFollower(ent))
        return;
    if (ent->baseType != eBaseTypePlayer && ent->baseType != eBaseTypeNPC
#if RAT
        && ent->baseType != eBaseTypeNPCEntity
#endif
    )
        return;
    if (!zGoolHurtReady(ent, dt))
        return;
    if (ent->bound.type == k_XBOUNDTYPE_SPHERE) {
        center[0] = ent->bound.sph.center.x;
        center[1] = ent->bound.sph.center.y;
        center[2] = ent->bound.sph.center.z;
        radius = ent->bound.sph.r;
    } else {
        center[0] = ent->frame ? ent->frame->mat.pos.x : 0.0f;
        center[1] = (ent->frame ? ent->frame->mat.pos.y : 0.0f) + 0.5f;
        center[2] = ent->frame ? ent->frame->mat.pos.z : 0.0f;
        radius = 0.5f;
    }
    enemy = zGoolEnemyTouching(center, radius);
    if (!enemy)
        return;

    {
        zGoolProxyLink* link = zGoolEventBridgeFind(enemy);
        xBase* from = link ? link->proxy : NULL;
        xVec3 at, dir, knock;
        S32 units[3];
        F32 m[3];
        units[0] = enemy->trans.x;
        units[1] = enemy->trans.y;
        units[2] = enemy->trans.z;
        zGoolUnitsToMeters(units, m);
        at.x = center[0];
        at.y = center[1];
        at.z = center[2];
        dir.x = center[0] - m[0];
        dir.y = 0.0f;
        dir.z = center[2] - m[2];
        if (xVec3Length2(&dir) > 0.0001f)
            xVec3Normalize(&dir, &dir);
        else
            xVec3Init(&dir, 0.0f, 0.0f, 1.0f);
        xVec3SMul(&knock, &dir, 2.0f);
        zCombatDamageInfo info(from, gGoolEnemyDamage, zHS_GENERAL, zHT_ENTITY, knock, at, dir);
        zGoolHurtMark(ent);
#if RAT
        if (ent->baseType == eBaseTypeNPCEntity) { // Ratatouille's NPCs only take damage from players by zCombatDamage
            zINPC::NPCGetsDamage(ent, info);
            return;
        }
#endif
        zCombatDamage(ent, info);
    }
}

static void zGoolHurtEntities(F32 dt)
{
    zScene* sc = globals.sceneCur;
    S32 i;

    for (i = 0; i < GOOL_HURT_MAX; i++) {
        if (sHurt[i].ent)
            sHurt[i].timer -= dt;
    }
    if (!gGoolEnemiesHurtEntities || !sc)
        return;
    if (sc->actEnts) {
        for (i = 0; i < sc->numActEnts; i++)
            zGoolHurtEntity(sc->actEnts[i], dt);
    }
    if (sc->npcs) {
        for (i = 0; i < sc->numNpcs; i++)
            zGoolHurtEntity(sc->npcs[i], dt);
    }
    { // Ratatouille's NPC entities are only in the NPC grid
        static xEnt* gridNPCs[GOOL_GRID_NPC_MAX];
        S32 n = zGoolObject_GridNPCs(gridNPCs, GOOL_GRID_NPC_MAX);
        for (i = 0; i < n; i++)
            zGoolHurtEntity(gridNPCs[i], dt);
    }
}
