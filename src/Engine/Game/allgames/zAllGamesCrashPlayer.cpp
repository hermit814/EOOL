#include "xCommon.h"
#include "allgames/zAllGamesCrashPlayer.h"

// ADDED (evilengine, --allgames --crash): Crash as a player (see zAllGamesCrashPlayer.h, docs/allgames.md)

#if ALLGAMES_SUPPORT && CRASH_SUPPORT

#include "allgames/zAllGames.h"
#include "crash/cGool.h"
#include "crash/zGoolEventBridge.h"
#include "crash/zGoolObject.h"
#include "iAsync.h"
#include "xEnt.h"
#include "xMath.h"
#include "xModel.h"
#include "zCombat.h"
#include "zEnt.h"
#include "zEvent.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "xColor.h"
#include "xScrFx.h"
#include "zPad.h"
#include "zPlayerContainer.h"
#include "zScene.h"
#if RAT
#include "zCompLogicSpringBoard.h"
#include "zINPC.h"
#include "zSpringboard.h"
#endif

#include <string.h>

namespace
{
const F32 CRASH_DOWN_RESPAWN = 2.0f;   // seconds down (dying or gone) before he's made again
const F32 CRASH_HURT_COOLDOWN = 1.5f;  // EvilEngine damage hurts him at most this often
const F32 CRASH_SPIN_TIME = 0.5f;      // how long a spin hurts what's near him
const F32 CRASH_SPIN_RADIUS = 1.0f;    // meters from him
const S32 CRASH_SPIN_DAMAGE = 10;
const F32 CRASH_STANDIN_RADIUS = 0.5f; // the stand-in's bound, a sphere from his feet up
const S32 CRASH_HIT_POINTS = 100;      // the stand-in's health (Crash's own is GOOL's)
const F32 CRASH_MOVED_DIST = 0.5f;     // the stand-in this far from where it last went with Crash was moved: he goes too
const S32 CRASH_PLACE_TRIES = 60;      // frames to keep trying to make him
const F32 CRASH_SPRING_COOLDOWN = 0.3f; // seconds after a springboard launch before another
const F32 CRASH_DEATH_FADE = 0.75f;     // seconds of fade to black after his death, before the scene resets

// The stand-in's model when its PLYR asset names none: one tiny triangle, never drawn. Everything of EvilEngine's that
// reads a player's model (its matrix, its light kit) finds one. Made once, with the RenderWare calls the game's own
// code makes models with (zSpotlight's cone). It's in no clump, so it's made into a model instance directly
// (zEntParseModelInfo), not by xEntLoadModel, which looks through a model's clump for more atomics.
RpAtomic* sPlaceholder;

RpAtomic* PlaceholderModel()
{
    if (sPlaceholder) {
        return sPlaceholder;
    }
    iAsyncLockRWSentry rw_sentry;

    RpMaterial* material = RpMaterialCreate();
    RpGeometry* geom = RpGeometryCreate(3, 1, rpGEOMETRYPOSITIONS);
    RpAtomic* atomic = RpAtomicCreate();
    RwFrame* frame = RwFrameCreate();
    if (!material || !geom || !atomic || !frame) {
        if (material) {
            RpMaterialDestroy(material);
        }
        if (geom) {
            RpGeometryDestroy(geom);
        }
        if (atomic) {
            RpAtomicDestroy(atomic);
        }
        if (frame) {
            RwFrameDestroy(frame);
        }
        return NULL;
    }

    RpMorphTarget* mt = RpGeometryGetMorphTarget(geom, 0);
    RwV3d* v = RpMorphTargetGetVertices(mt);
    v[0].x = 0.0f;
    v[0].y = 0.0f;
    v[0].z = 0.0f;
    v[1].x = 0.01f;
    v[1].y = 0.0f;
    v[1].z = 0.0f;
    v[2].x = 0.0f;
    v[2].y = 0.01f;
    v[2].z = 0.0f;
    RpTriangle* tri = RpGeometryGetTriangles(geom);
    RpGeometryTriangleSetVertexIndices(geom, tri, 0, 1, 2);
    RpGeometryTriangleSetMaterial(geom, tri, material);
    RwSphere sphere;
    RpMorphTargetCalcBoundingSphere(mt, &sphere);
    RpMorphTargetSetBoundingSphere(mt, &sphere);
    RpGeometryUnlock(geom);

    RwFrameSetIdentity(frame);
    RpAtomicSetFrame(atomic, frame);
    RpAtomicSetGeometry(atomic, geom, 0);
    RpGeometryDestroy(geom);
    RpMaterialDestroy(material);

    sPlaceholder = atomic;
    return atomic;
}

F32 RadToDeg(F32 r)
{
    return r * (180.0f / M_PI);
}
} // namespace

zCrashPlayer::zCrashPlayer()
{
    xVec3Init(&startPos, 0.0f, 0.0f, 0.0f);
    startYaw = 0.0f;
    xVec3Init(&synced, 0.0f, 0.0f, 0.0f);
    syncedValid = false;
    placeWanted = true;
    onGround = false;
    haveCheckPoint = false;
    placeTries = 0;
    downTimer = 0.0f;
    hurtTimer = 0.0f;
    spinTimer = 0.0f;
    spinHitCount = 0;
}

void zCrashPlayer::Init(xEntAsset* asset)
{
    zAllGames_Trace("allgames: Crash's stand-in init\n");
    // the PLYR asset's model if it names one that's loaded, else the placeholder (zEntParseModelInfo). zPlayer's, not
    // zCommonPlayer's: that one sets up Remy's actions, animations and combat
    gZEntFallbackModel = PlaceholderModel();
    zPlayer::Init(asset);
    gZEntFallbackModel = NULL;
    zAllGames_Trace("allgames:   model %s\n", model ? "set" : "missing");

    // its health, where zCommonPlayer keeps it (user_data): no bones, so no hit bounds but its own sphere
    if (!user_data) {
        user_data = xMEMALLOC(sizeof(zCombat), 0, eMemMgrTag_Player, 0);
        memset(user_data, 0, sizeof(zCombat));
        zCombat* combat = GetCombat();
        combat->Setup(NULL, 0);
        combat->Init(NULL, CRASH_STANDIN_RADIUS, NULL, 0, CRASH_HIT_POINTS, 1.0f, "Player", NULL, -1);
    }

    startPos = asset->pos;
    startYaw = RadToDeg(asset->ang.x);
    Set_visible(false); // the GOOL object is what's drawn
    zGoolObject_SetCrashBody(this);
    placeWanted = true;
    placeTries = 0;
    zAllGames_Trace("allgames: Crash's stand-in ready at %d,%d,%d cm%s\n", (S32)(startPos.x * 100.0f),
                    (S32)(startPos.y * 100.0f), (S32)(startPos.z * 100.0f), model ? "" : " (no model)");
}

void zCrashPlayer::Reset()
{
    zAllGames_Trace("allgames: Crash's stand-in reset\n");
    zPlayer::Reset(); // back to its PLYR asset's position (zPlayer's: zCommonPlayer's resets Remy's actions)
    if (haveCheckPoint) {
        LoadCheckPoint(); // or to his last checkpoint (the scene resets after his death)
    }
    Set_visible(false);
    placeWanted = true;
    freshWanted = true; // whatever state he was in (dying, say), he starts over
    loseTimer = 0.0f;
    placeTries = 0;
    syncedValid = false;
    downTimer = 0.0f;
    hurtTimer = 0.0f;
    spinTimer = 0.0f;
    springTimer = 0.0f;
    hiddenByEvent = false;
}

void zCrashPlayer::StoreCheckPoint(const zPlayerCheckPoint& theCheckPoint)
{
    zPlayer::StoreCheckPoint(theCheckPoint);
    haveCheckPoint = true;
}

void zCrashPlayer::SceneSetup()
{
    zPlayer::SceneSetup();
}

// Events sent to the player (its links, or anything aiming at its PLYR asset): the ones about the player as a whole are
// zPlayer's (control, damage, the camera), a few act on Crash directly, and the rest go to his GOOL object converted, as
// they would to a Crash entity (docs/crash_gool.md, "Event conversion"). Crash is bound to the player as its proxy
// (Update), so the events he receives fire the player's links too; those come back here with emitting set.
void zCrashPlayer::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    zGoolProxyLink* link = zGoolEventBridgeFindProxy(this);
    if (link && link->emitting) {
        return; // an event Crash received, converted so the player's links fire: nothing more to do
    }

    switch (toEvent) {
    case eEventControlOff:
    case eEventControlOn:
#if RAT
    case eEventControlOffNoLetterbox:
#endif
#if RAT || ROTU
    case eEventBlastDoorsOpening:
    case eEventBlastDoorsOpened:
    case eEventPlayerCameraFocusOff:
    case eEventPlayerCameraFocusOn:
#endif
    case eEventSetLightKit:
    case eEventHit:          // zPlayer: Damage, which hurts him (as GOOL code does)
    case eEventDamagePlayer:
    case eEventPlayerDeath:
        zPlayer::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
        return;
    case eEventVisible:
    case eEventFastVisible:
        hiddenByEvent = false;
        zGoolObject_CrashSetHidden(0);
        return;
    case eEventInvisible:
    case eEventFastInvisible:
        hiddenByEvent = true;
        zGoolObject_CrashSetHidden(1);
        return;
    case eEventKill:
    case eEventFallToDeath:
        // c1's death (FALL_KILL); he comes back at the last checkpoint after a while (Update)
        if (!zGoolObject_SendToCrash(from, eEventFallToDeath, toParam)) {
            Respawn();
        }
        return;
    }

    link = zGoolObject_BindCrashProxy(this);
    if (link) {
        link->emitting = 1; // the links fired already: Crash's receiving it mustn't fire them again
    }
    zGoolObject_SendToCrash(from, toEvent, toParam);
    link = zGoolEventBridgeFindProxy(this);
    if (link) {
        link->emitting = 0;
    }
}

void zCrashPlayer::LoadCheckPoint()
{
    zPlayer::LoadCheckPoint();
}

void zCrashPlayer::ParseIni()
{
    zPlayer::ParseIni();
}

#if DEBUG || RELEASE
void zCrashPlayer::SetupTweaks()
{
    zPlayer::SetupTweaks();
}
#endif

xVec3 zCrashPlayer::get_target()
{
    xVec3 at = frame->mat.pos;
    at.y += CRASH_STANDIN_RADIUS;
    return at;
}

void zCrashPlayer::BoundUpdate(xVec3* pos)
{
    bound.type = k_XBOUNDTYPE_SPHERE;
    bound.sph.center.x = pos->x;
    bound.sph.center.y = pos->y + CRASH_STANDIN_RADIUS;
    bound.sph.center.z = pos->z;
    bound.sph.r = CRASH_STANDIN_RADIUS;
}

void zCrashPlayer::BeginUpdate(F32 dt)
{
    if (dt < EPSILON || !frame) {
        return;
    }
    last_update_dt = update_dt;
    update_dt = dt;
    lastmat = frame->mat;
    xEntBeginUpdate(this, globals.sceneCur, dt);
}

void zCrashPlayer::PlaceCrash(const xVec3& pos, F32 yaw)
{
    if (freshWanted ? zGoolObject_RespawnCrash(&pos.x, yaw) : zGoolObject_SpawnCrash(&pos.x, yaw)) {
        placeWanted = false;
        freshWanted = false;
        placeTries = 0;
        downTimer = 0.0f;
        synced = pos;
        syncedValid = true;
        return;
    }
    // the Crash level may not be ready yet; give up after a while (the log says why)
    if (++placeTries >= CRASH_PLACE_TRIES) {
        placeWanted = false;
        freshWanted = false;
        placeTries = 0;
        zAllGames_Trace("allgames: Crash couldn't be made: is PLC1.HIP loaded, with his GOOL executable?\n");
    }
}

void zCrashPlayer::FollowCrash()
{
    xVec3 pos;
    if (!zGoolObject_CrashPosition(&pos.x)) {
        return;
    }
    F32 yaw = DEG2RAD(zGoolObject_CrashYaw());
    frame->rot.angle = yaw;
    frame->rot.axis = xVec3::m_UnitAxisY;
    xMat3x3Euler(&frame->mat, yaw, 0.0f, 0.0f);
    frame->mat.pos = pos;
    if (model) {
        *(xMat4x3*)model->Mat = frame->mat;
    }
    xVec3Init(&frame->vel, 0.0f, 0.0f, 0.0f);
    xVec3Init(&frame->dvel, 0.0f, 0.0f, 0.0f);
    synced = pos;
    syncedValid = true;

    onGround = zGoolObject_CrashOnGround() != 0;
    if (onGround) {
        Set_floor_collision();
        xVec3Copy(&floor_pos, &pos);
    } else {
        Clear_floor_collision();
    }
}

void zCrashPlayer::SpinUpdate(F32 dt)
{
    // c1 spins with square and circle: GameCube B and X (k_XPAD_D and k_XPAD_B), while he's played
    if (Get_humanPlayer() && GetPad() && IsControlOn() && GetPad()->Pressed(k_XPAD_D | k_XPAD_B) &&
        zGoolObject_CrashAlive()) {
        spinTimer = CRASH_SPIN_TIME;
        spinHitCount = 0;
    }
    if (spinTimer <= 0.0f) {
        return;
    }
    spinTimer -= dt;

    zScene* sc = globals.sceneCur;
    if (!sc) {
        return;
    }
    xVec3 center = frame->mat.pos;
    center.y += CRASH_STANDIN_RADIUS;
    // Ratatouille's NPC entities are only in the NPC grid; Rise of the Underminer's NPCs are in the scene's lists
    static xEnt* gridNPCs[256];
    S32 gridCount = zGoolObject_GridNPCs(gridNPCs, 256);
    for (S32 list = 0; list < 3; list++) {
        xEnt** ents = list == 0 ? sc->npcs : (list == 1 ? sc->actEnts : gridNPCs);
        S32 count = list == 0 ? sc->numNpcs : (list == 1 ? sc->numActEnts : gridCount);
        if (!ents) {
            continue;
        }
        for (S32 i = 0; i < count; i++) {
            xEnt* ent = ents[i];
            if (!ent || ent == this || !(ent->baseFlags & k_XBASE_IS_ENTITY) || !xBaseIsEnabled(ent)) {
                continue;
            }
            if (ent->baseType != eBaseTypeNPC && ent->baseType != eBaseTypeNPCEntity) {
                continue;
            }
            if (!(ent->flags & k_XENT_IS_VISIBLE) || !ent->frame) {
                continue;
            }
            bool hit = false;
            for (S32 h = 0; h < spinHitCount; h++) {
                hit = hit || spinHit[h] == ent;
            }
            if (hit) {
                continue;
            }
            xVec3 at = ent->frame->mat.pos;
            at.y += CRASH_STANDIN_RADIUS;
            F32 reach = CRASH_SPIN_RADIUS + (ent->bound.type == k_XBOUNDTYPE_SPHERE ? ent->bound.sph.r : 0.5f);
            if (xVec3Dist(&at, &center) > reach) {
                continue;
            }
            xVec3 dir, knock;
            xVec3Sub(&dir, &at, &center);
            dir.y = 0.0f;
            if (xVec3Length2(&dir) > 0.0001f) {
                xVec3Normalize(&dir, &dir);
            } else {
                xVec3Init(&dir, 0.0f, 0.0f, 1.0f);
            }
            xVec3SMul(&knock, &dir, 3.0f);
            zCombatDamageInfo info(this, CRASH_SPIN_DAMAGE, zHS_MELEE_MID, zHT_ENTITY, knock, at, dir);
            zCombatDamage(ent, info); // from a player: Ratatouille's and Rise of the Underminer's NPCs take it
            if (spinHitCount < (S32)(sizeof(spinHit) / sizeof(spinHit[0]))) {
                spinHit[spinHitCount++] = ent;
            }
        }
    }
}

void zCrashPlayer::Update(F32 dt)
{
    if (!frame) {
        return; // never set up (no PLYR asset)
    }
    Set_visible(false);
    if (hurtTimer > 0.0f) {
        hurtTimer -= dt;
    }
    if (loseTimer > 0.0f) { // his death's fade: then the scene resets as when Remy loses a chance (zPlayer)
        loseTimer -= dt;
        if (loseTimer <= 0.0f) {
            loseTimer = 0.0f;
            if (zGameStateGet() == eGameState_Play) {
                zAllGames_Trace("allgames: Crash lost a chance; the scene resets\n");
                zGameStateSwitch(eGameState_LoseChance); // zGame: zSceneReset, his Reset makes him afresh
            } else {
                Respawn();
                freshWanted = true;
            }
        }
        return;
    }
    // as zPlayer::DefaultUpdate (which a stand-in doesn't run): the control timers, and ControlOn events (which only
    // ask for control back) taking effect, or the player's control stays off after the level's first ControlOff
    Update_BaseTimers(dt);
    zPlayer::Update_Control();

    // who drives him: the person's controller while he's the human player, else the party's follower. In a party the
    // D-pad is the party's (D-pad up switches); on his own it moves him too
    if (Get_humanPlayer() && GetPad() && IsControlOn()) {
        zGoolObject_SetPadMode(zAllGames_PartyActive() ? ZGOOL_PAD_LEADER : ZGOOL_PAD_LEADER_DPAD,
                               GetPad()->GetPadPort(), 0);
    } else if (zAllGames_PartyActive() && !Get_humanPlayer()) {
        zGoolObject_SetPadMode(ZGOOL_PAD_FAKE, -1, zAllGames_PartyCrashFollowPad(this, dt));
    } else {
        zGoolObject_SetPadMode(ZGOOL_PAD_FAKE, -1, 0); // control off: no buttons
    }

    // his death is over (his code asked for c1's level restart): back at the last checkpoint (or the start), made afresh
    if (zGoolObject_TakeCrashRestart()) {
        if (Get_humanPlayer() && zGameModeGet() == eGameMode_Game && zGameStateGet() == eGameState_Play) {
            // played by the person: the scene goes back to the checkpoint, as when Remy dies
            xScrFxFade(&g_CLEAR, &g_BLACK, CRASH_DEATH_FADE, 1);
            loseTimer = CRASH_DEATH_FADE;
            zAllGames_Trace("allgames: Crash's death is over; fading out\n");
            return;
        }
        // following the party (or not in play): only he comes back
        Respawn();
        freshWanted = true;
        zAllGames_Trace("allgames: Crash's death is over; he comes back\n");
    }

    // something else moved the stand-in (a teleport, a checkpoint, the party): Crash goes there
    if (syncedValid && xVec3Dist(&frame->mat.pos, &synced) > CRASH_MOVED_DIST) {
        placeWanted = true;
    }
    if (placeWanted) {
        PlaceCrash(frame->mat.pos, RadToDeg(frame->rot.angle));
        return;
    }

    if (!zGoolObject_CrashAlive()) {
        // he's down: after a while, back at the last checkpoint (or the start)
        downTimer += dt;
        if (downTimer >= CRASH_DOWN_RESPAWN) {
            Respawn();
            zAllGames_Trace("allgames: Crash is down; he comes back\n");
        }
        return;
    }
    downTimer = 0.0f;
    FollowCrash();
    zGoolObject_BindCrashProxy(this); // (again after he's remade) the events he receives fire the player's links
    if (hiddenByEvent) {
        zGoolObject_CrashSetHidden(1);
    }
    // triggers: as a player's update does (zCommonPlayer, zPlayer::CollideTrigger), from where he was last frame to
    // where he is; FollowCrash moved the stand-in already, so there's no move still to come
    if (globals.sceneCur) {
        frame->setDpos(xVec3::m_Null);
        CollideTrigger(globals.sceneCur);
    }
    SpringboardUpdate(dt);
    SpinUpdate(dt);
}

void zCrashPlayer::SpringboardUpdate(F32 dt)
{
#if RAT
    if (springTimer > 0.0f) {
        springTimer -= dt;
        return;
    }
    if (!onGround) {
        return;
    }
    xEnt* ent = zGoolObject_CrashFloorEntity();
    if (!ent) {
        return;
    }
    xVec3 vel;
    if (ent->baseType == eBaseTypeSpringboard) { // zSpringboard, as zCommonPlayer's springboard actions use it
        zSpringboard* board = (zSpringboard*)ent;
        if (board->GetType() == zSpringboardAsset::Chargeboard) {
            return; // charged by holding jump on it, as Remy does: no launch of its own
        }
        board->GetLaunchVelocity(vel);
        if (board->GetType() == zSpringboardAsset::BouncePad) {
            if (board->GetState() == zSpringboard::Idle) {
                board->Launch();
            }
        } else { // a trampoline: down, then up
            if (board->GetState() == zSpringboard::Idle || board->GetState() == zSpringboard::Launching) {
                board->Compress();
            }
            if (board->GetState() == zSpringboard::Compressing) {
                board->Launch();
            }
        }
    } else if (zINPC::IsInteractingNPC(ent)) { // a springboard NPC (zCompLogicSpringBoard)
        zCompLogicSpringBoard* logic = (zCompLogicSpringBoard*)zINPC::GetNPCLogic(ent);
        if (!logic) {
            return;
        }
        logic->GetLaunchVelocity(vel);
        logic->Launch();
    } else {
        return;
    }
    // as high as the board throws Remy under the scene's gravity, under GOOL's
    F32 sceneGravity = globals.sceneCur ? -globals.sceneCur->gravity : 0.0f;
    if (sceneGravity > 0.001f) {
        xVec3SMul(&vel, &vel, xsqrt(zGoolObject_GoolGravity() / sceneGravity));
    }
    zGoolObject_LaunchCrash(&vel.x);
    springTimer = CRASH_SPRING_COOLDOWN;
    zAllGames_Trace("allgames: a springboard launches Crash\n");
#else
    (void)dt;
#endif
}

void zCrashPlayer::Respawn()
{
    downTimer = 0.0f;
    if (haveCheckPoint) {
        LoadCheckPoint();
    } else {
        frame->mat.pos = startPos;
        frame->rot.angle = DEG2RAD(startYaw);
    }
    placeWanted = true;
}

void zCrashPlayer::EndUpdate(F32 dt)
{
    if (!frame) {
        return;
    }
    xEntEndUpdate(this, globals.sceneCur, dt);
    xVec3Sub(&lastDeltaPos, &frame->mat.pos, &frame->oldmat.pos);
}

void zCrashPlayer::Move(xScene*, F32, xEntFrame*)
{
    // Crash moves himself; the stand-in goes where he is (Update)
}

void zCrashPlayer::Render()
{
    // the GOOL object is what's drawn (crash/zGoolRender)
}

bool zCrashPlayer::Damage(const zCombatDamageInfo& damageInfo)
{
    if (damageInfo.source == zHS_INFINITE_FALL) { // fell out of the level: straight back
        Respawn();
        return true;
    }
    if (hurtTimer > 0.0f || !zGoolObject_CrashAlive() || zGoolObject_CrashDying() || loseTimer > 0.0f) {
        return false;
    }
    hurtTimer = CRASH_HURT_COOLDOWN;
    zGoolObject_HurtCrash(damageInfo.from);
    return true;
}

bool zCrashPlayer::IsJumping() const
{
    return !onGround;
}

bool zCrashPlayer::IsFloorColliding() const
{
    return onGround;
}

zPlayer* zAllGames_CreateCrashPlayer()
{
    // zeroed: zCommonPlayer's constructor leaves its members as they are, and only some are set here
    void* mem = xMEMALLOC(sizeof(zCrashPlayer), 16, eMemMgrTag_Player, 0);
    memset(mem, 0, sizeof(zCrashPlayer));
    zCrashPlayer* player = new (mem) zCrashPlayer;
    CURPLAYERS.PushBack(player);
    player->brain_id = eBrainType_Crash_Player;
    player->index = CURPLAYERS.size() - 1;
    zAllGames_Trace("allgames: made player PLAYER_TYPE_CRASH (player %d)\n", player->index);
    return player;
}

bool zAllGames_IsCrashPlayer(const zPlayer* player)
{
    return player && player->brain_id == eBrainType_Crash_Player;
}

#endif
