#ifndef ZIN2PLAYER_H
#define ZIN2PLAYER_H

// ADDED (evilengine, --allgames): the Rise of the Underminer player layer in the Ratatouille prototype. Mr.
// Incredible and Frozone are written for Rise of the Underminer's zPlayer and zCommonPlayer, which differ from
// Ratatouille's (see docs/allgames.md), so they build on this instead:
//
//   Ratatouille's ::zCommonPlayer -> in2::zPlayer -> in2::zCommonPlayer -> Mr. Incredible, Frozone
//
// in2::zPlayer and in2::zCommonPlayer add what Rise of the Underminer's versions have and Ratatouille's don't, and
// replace the functions whose Rise of the Underminer bodies differ (zIN2Player.cpp, zIN2CommonPlayer.cpp, generated
// from that side of zPlayer.cpp and zCommonPlayer.cpp). Everything else is inherited from Ratatouille's classes, so
// Ratatouille's code sees these players as ordinary players. The actions (zIN2PlayerAction.h,
// zIN2CommonPlayerActions.h) are Rise of the Underminer's own. Remy and Ratatouille's other players don't use any of
// this.
//
// Flags: for each flag both games have, the layer uses Ratatouille's bit (its accessors are inherited), so both
// games' code agree; the flags only Rise of the Underminer has get bits Ratatouille doesn't use (zPlayerFlags 24 to
// 26, uCommonPlayerFlags 16).

#if ALLGAMES_SUPPORT

#include "zCommonPlayer.h"
#include "xDecal.h"
#include "zMeshCircle.h"
#include "zMeshPosition.h"
#include "zHelperAI.h"
#include "allgames/in2/zIN2PlayerAction.h"
#include "zHud.h"

// Rise of the Underminer's lifts and ice bridges (zLift, zIceBridge, zInteraction.h) are ported (stage 3); the actions
// that check on one use them
#define IN2_HAS_LIFTS 1

namespace in2
{

struct zPlayer;
struct zCommonPlayer;

namespace zHud
{
using namespace ::zHud; // Ratatouille's HUD, which the layer's code also uses
class HealthMeter;
class SuperMoveVials;
class ExperiencePointMeter;
} // namespace zHud

struct zJump
{
    virtual void Begin() = 0;
    virtual void End() = 0;
    virtual void Update(F32 dt) = 0;
    virtual S32 State() = 0;
    virtual void Init(zPlayer* p, const char* n) = 0;
    virtual bool JumpCheck() const = 0;

    zPlayer* player;
    const char* name;
    bool camera_track;
    F32 blurLife;
    F32 blurAlpha;
    F32 blurFadeInTime;
    F32 blurFadeOutTime;

    void InitBlur(); // UNUSED
    void StartBlur();
    void StopBlur();
    bool GetCameraTrack() const;
};

struct zPlayerJump : zJump
{
    xVec3 direction;
    xVec3 gravity_velocity;
    F32 time;
    F32 y;
    F32 last_y;
    F32 velocity;
    F32 fall_gravity;
    F32 fall_gravity_blend_time;
    F32 fall_gravity_final;
    F32 accelerate_up_time;
    F32 slow_time;
    F32 height;
    F32 time_to_apex;
    F32 fall_start_time;
    F32 minimum_time;
    U32 kButtonJump;
    bool need_button;
    bool stop_button;

    virtual void Begin();
    virtual void End();
    virtual void Update(F32 dt);
    virtual S32 State();
    virtual void Init(zPlayer* p, const char* n);
    virtual bool JumpCheck() const;
};

struct zHelperAIJump : zJump
{
    F32 height;
    F32 gravity;
    F32 velocity;
    F32 time;
    F32 total_time;
    F32 apex_time;
    xVec3 end;
    xVec3 start;
    xVec3 position;
    xVec3 direction;
    bool active;
    bool turning;
    F32 angle;

    virtual void Begin();
    virtual void End();
    virtual void Update(F32 dt);
    virtual S32 State();
    virtual void Init(zPlayer* p, const char* n);
    virtual bool JumpCheck() const;
    virtual void Configure(const xVec3& from, const xVec3& to, F32 g, F32 h);

    void TurnToFace(F32 dt);
};

struct zPlayer : ::zCommonPlayer
{
    zPlayer();

    // Rise of the Underminer's functions whose bodies differ from Ratatouille's, and those Ratatouille doesn't have
    virtual void BeforeAnimMatrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone);
    virtual void BeginUpdate(F32 dt);
    void Collide(xScene*, F32 dt, F32 settle_rate, F32 max_settle_amount, F32 ground_threshold);
    void CollideSettle(bool on_ground_last_frame, F32 dt, F32 settle_rate, F32 max_settle_amount, F32 ground_threshold);
    void CollideTrigger(xScene* sc);
    virtual bool CollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos);
    void ComputeDepenetration(const xSphere** spheres, S32 num_spheres, const xVec3 initial_disp, xVec3& dpos);
    xAnimTable* CreateAnimTable();
    virtual bool Damage(const zCombatDamageInfo& damageInfo);
    virtual void EndUpdate(F32 dt);
    virtual void EnemyKilled(zNPC::zNPCCommon* npc);
    virtual bool FindShortestCollision(xSweptSphere& sws, U32& collisionFlags, S32 penby, bool);
    bool FindShortestCollision(const xSphere** spheres, S32 num_spheres, const xVec3& initial_disp, const xVec3& dir, F32 dist, SphereCollisionResults& results);
    virtual void FindStaticCollisions(const xSphere** spheres, S32 numSpheres, const xVec3& initialDisplacement, const xVec3& validDepenetration);
    S32 GetCollisionSpheres(const xSphere** sphereArray);
    static S32 GetGalleryPickupPoints();
    F32 GetHealthRatio() const;
    zJump* GetJump() const;
    static void GiveGalleryPickupPoints(S32 points);
    void HandleCollision(xScene* sc, F32 dt, F32 settleRate);
    virtual void HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    S32 IShouldMoveAwayFrom(zPlayer* other);
    virtual void Init(xEntAsset* asset);
    bool IsDefinitelyOffScreen() const;
    virtual bool IsDoingNuke() const;
    bool IsHumanControlled();
    bool IsOkToSwitchPlayers();
    bool IsSinglePlayer();
    bool IsSwitchPlayerValid();
    bool IsUsingLeftHUD();
    virtual bool JumpCheck() const;
    void MakeAIPlayer();
    void MakeHumanPlayer(zPad* newPad, bool checkOnScreen);
    void MakeHumanPlayerPort(S32 port, bool checkOnScreen);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    void Portaling(U32);
    void RegisterDamage(S32 damage, zHitSource hitSource);
    virtual void Render();
    virtual void RenderEffects();
    void Render_Reticle(xEnt*);
    virtual void Reset();
    virtual void SceneEnter(zScene*);
    virtual void SceneExit(zScene*);
    void SetAIController();
    void SetHumanController(zPad* newPad);
    virtual void SetJump(zJump* new_jump);
    void SetupHumanPlayer(bool useUnusedPad);
#if DEBUG || RELEASE
    virtual void SetupTweaks();
#endif
    virtual bool StayOnGround();
    void SweptSphereCollideCheckFloor(SphereCollisionResults& scene_collide);
    void SwitchNavMesh();
    static void SwitchedNavmeshes();
    virtual void Update(F32 dt);
    void UpdatePlayerDrive(F32 dt);
    void Update_Entity(F32 dt);
    void Update_MiscDamage(F32);
    void Update_Prediction(F32 dt);
    void Update_Teeter(F32 dt);
    void VisuallyIdentify();
    void VisuallyIdentifyRender();
    void VisuallyIdentifyUpdate(F32 dt);
    void mblur_update(F32);

    virtual S32 IsPunching() { return FALSE; }
    virtual S32 IsIdle() { return FALSE; }
    virtual S32 IsFalling() { return FALSE; }
    virtual void AddStates(xAnimTable*) {}

    zPlayer* GetOtherPlayer() const;
    zHelperAI& GetHelperAI() { return helperAI; }
    const zMeshPosition& GetCurrentMeshPos() const { return currentMeshPos; }
    void SetCurrentMeshPos(zMeshPosition* pos) { currentMeshPos = *pos; }
    const zMeshPosition& GetValidMeshPos() const { return validMeshPos; }
    const zMeshCircle& GetMeshCircle() const { return meshCircle; }
    bool IsUsingRightHUD() { return !IsUsingLeftHUD(); }
    static void ClearGalleryPickupPoints() { galleryPickupPoints = 0; }

    void SetPad(zPad* newPad) { pad = newPad; }
    void AllGamesTeleportTo(const xVec3& pos); // ADDED (evilengine): for the party

    zPad* TakePad()
    {
        zPad* p = pad;
        pad = NULL;
        return p;
    }

    // Ratatouille has Get_walkingOn (bit 17) but no setter
    void Set_walkingOn(bool bSet);

    // The flags only Rise of the Underminer has (its bits 16, 21 and 23)
    void Set_onMesh(bool bSet) { bSet ? (zPlayerFlags |= (1 << 24)) : (zPlayerFlags &= ~(1 << 24)); }
    bool Get_onMesh() const { return (zPlayerFlags >> 24) & 0x1; }
    void Set_attemptTeleport(bool bSet) { bSet ? (zPlayerFlags |= (1 << 25)) : (zPlayerFlags &= ~(1 << 25)); }
    bool Get_attemptTeleport() const { return (zPlayerFlags >> 25) & 0x1; }
    void Set_noStandFloorEnts() { zPlayerFlags |= (1 << 26); }
    void Clear_noStandFloorEnts() { zPlayerFlags &= ~(1 << 26); }
    bool Get_noStandFloorEnts() const { return (zPlayerFlags >> 26) & 0x1; }

    zHud::HealthMeter* pHealthMeter;
    zHud::SuperMoveVials* pSuperMoveVials;
    zHud::ExperiencePointMeter* pExperiencePointMeter;
    S32 teeter;
    zMeshPosition validMeshPos;
    zMeshPosition currentMeshPos;
    zMeshCircle meshCircle;
    zHelperAI helperAI;
    F32 visuallyIdentifyTimer;
    xDecalSimple visuallyIdentifyDecal;
    zJump* currentJump;
    F32 noStandFloorTimer;
    F32 floorDist[4];
    F32 floorTimer[4];
    xVec3 floorSupp[4];

    static S32 galleryPickupPoints;
};

struct zCommonPlayer : zPlayer
{
    virtual void AbsControl(F32 x, F32 z, F32 dt);
    virtual void AddStates(xAnimTable* table); // ADDED (evilengine): Rise of the Underminer's (zPlayer's is empty here)
    virtual void AddTransitions(xAnimTable* table);
    void ApplyAnimPhysics(F32);
    virtual void BeginUpdate(F32 dt);
    void BoundUpdateMidSphere(U32 chestBone, F32 radius);
    void ClearCurrentAction();
    virtual bool CollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos);
    virtual bool Damage(const zCombatDamageInfo& damageInfo);
    void DamagedFX(zHitSource source, const xVec3& hitLocation);
    virtual void DefaultBeginUpdate(F32 dt);
    virtual bool DefaultCollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos);
    virtual void DefaultEndUpdate(F32 dt);
    virtual void DefaultMove(xScene* s, F32 dt, xEntFrame* frame);
    virtual void DefaultUpdate(F32 dt, bool);
    void DrawBounds() const;
    virtual void EndUpdate(F32 dt);
    virtual const char* GetComboSection(S32 section) const;
    void HandleControl(F32 dt);
    virtual void HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    void HandleMovement(xScene*, F32 dt, xEntFrame* frame);
    virtual void Init(xEntAsset* asset);
    void InitCombat(zCombatAttack* attackTableStates, U16 attackTableStateCount);
    bool IsDefinitelyOnScreen() const;
    virtual bool IsDoingNuke() const;
    virtual S32 IsFalling();
    virtual S32 IsIdle();
    virtual S32 IsPunching();
    virtual void Load(xSerial* serial);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void ParseIni();
    virtual void Reset();
    void ResetFade();
    void ResetHelperAISpeeds();
    void ResetRespawnTimer();
    void ResetWalkOn();
    virtual void Save(xSerial* serial);
    virtual void SetJump(zJump* new_jump);
    void StartFadeIn();
    void StartFadeInFromCurrentOpacity();
    void StartFadeOut();
    virtual bool StayOnGround();
    bool TeleportAtOtherPlayer(const zCommonPlayer* other, zMeshPosition& meshPos, xVec3& pos) const;
    bool TeleportFadeInOnScreen(const zPlayer* other, zMeshPosition& meshPos, xVec3& pos) const;
    bool TeleportNearOtherPlayer();
    bool TeleportNextToOtherPlayer(const zCommonPlayer* other, zMeshPosition& meshPos, xVec3& pos) const;
    bool TeleportSlightlyOffScreen();
    bool TeleportSlightlyOffScreen(const zPlayer* other, zMeshPosition& meshPos, xVec3& pos) const;
    void TweakHelperAISpeeds();
    virtual void Update(F32 dt);
    void UpdateFade(F32 dt);
    void UpdatePosToValid();
    void UpdateWalkOn(F32 dt);
    void Update_Control();
    void Update_FlyCheatMode(F32);
    void Update_Ledge(F32 dt);
    void Update_Velocity(F32 dt);
    static void WalkOnEnable(bool);
    virtual void InitActions() = 0;
    virtual void PlayGetHitSound() {}

    // Rise of the Underminer's FadeOut flag (its bit 13; Invincibility, its bit 14, uses Ratatouille's)
    void Set_FadeOut() { uCommonPlayerFlags |= (1 << 16); }
    void Clear_FadeOut() { uCommonPlayerFlags &= ~(1 << 16); }
    bool Get_FadeOut() const { return (uCommonPlayerFlags >> 16) & 0x1; }

    zPlayerActionManager actionManager; // Rise of the Underminer's (hides Ratatouille's zPlayer::actionManager)
    F32 walkOnTimer;
    zPlayerJump normal_jump;
    zHelperAIJump helper_ai_jump;
    S32 splashType;
    F32 respawnTimer;
    F32 helperAIMoveSpeedNormal[6];
    F32 helperAIMoveSpeedJump[6];
    F32 helperAIMoveSpeedSwim[6];
    F32 moveSpeedSwim[6];
    F32 moveSpeedSlideStop[6];
    F32 moveSpeedSneak[6];
    F32 swimTurnFactor;
    F32 animSwim[3];
};

// The helper AI's command sound pitch (zIN2Player.cpp)
extern F32 FOLLOW_SND_PITCH;

// The pad port each player last used (defined with Mr. Incredible and Frozone)
S32 zPlayerMRIGetLastUsedPad();
S32 zPlayerFROGetLastUsedPad();

// Whether Mr. Incredible is carrying something large (his carry action; defined with him)
bool zMrIPlayerCarryIsLarge(zCommonPlayer* player);

// A player made from this layer (Mr. Incredible or Frozone, by its brain), or NULL. The Rise of the Underminer code
// that looks at another player (CURPLAYERS, GetOtherPlayer) goes through this, since the other player can be one of
// Ratatouille's.
zPlayer* AsPlayer(::zPlayer* player);

// ADDED (evilengine): the scene can have other players too (Ratatouille's), so "the other player" is the other of
// these, and the lead one (human controlled with one controller, as Rise of the Underminer's first player) is the
// scene's first player if that's one of these, else the first of these in CURPLAYERS
zPlayer* GetPartner(const ::zPlayer* player);
bool IsLeadPlayer(const ::zPlayer* player);

} // namespace in2

#endif

#endif
