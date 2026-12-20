#ifndef ZPLAYER_H
#define ZPLAYER_H

#include "zEnt.h"
#include "zPlayerAction.h"
#include "xModelBlur.h"
#include "zPlayerInput.h"
#include "xJSP.h"
#include "zNPCAttacker.h"
#include "xEntDrive.h"
#include "zCombat.h"
#include "containers.h"
#include "xCam.h"
#include "xPtankPool.h"
#include "zPlayerContainer.h"
#if RAT
#include "zBrainTypes.h"
#endif
#if ROTU
#include "xDecal.h"
#include "xGlobals.h"
#include "zHelperAI.h"
#include "zMeshCircle.h"
#include "zMeshPosition.h"
#endif
#if INCREDIBLES
#include "xOneLinerManager.h"
#include "xShadowSimple.h"
#endif

struct zScene;
struct zSlideCam;
struct xModelAssetParam;
class zInteraction;
struct xSweptSphere;
struct SphereCollisionResults;
#if ROTU
struct zPlayer;

namespace zHud {

class HealthMeter;
class SuperMoveVials;
class ExperiencePointMeter;

} // namespace zHud
#endif
#if INCREDIBLES
struct xJSPHeader;
struct xClumpCollBSPTriangle;
struct zPlayer;
struct zTurret;

namespace zHud {

class Incredimeter;
class BossMeter;
class FamilyMeter;

} // namespace zHud
#endif

struct zPlayerCheckPoint
{
    xVec3 position;
    F32 rotation;
};

// zPlayer::controlOff
enum zControlOwner
{
    CONTROL_OWNER_GLOBAL = 0x1,
    CONTROL_OWNER_EVENT = 0x2,
    CONTROL_OWNER_OOB = 0x4,
    CONTROL_OWNER_INTERACTION = 0x8,
    CONTROL_OWNER_TALK_BOX = 0x10,
    CONTROL_OWNER_BLAST_DOORS = 0x20,
    CONTROL_OWNER_FLY_CAM = 0x200,
    CONTROL_OWNER_TURRET = 0x800,
    CONTROL_OWNER_REWARDANIM = 0x1000
};

enum ReticleOrder
{
    ROR_First,
    ROR_Last,
    ROR_None
};

#if ROTU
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

    void InitBlur(); // UNUSED, GUESSED NAME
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
    // GUESSED NAMES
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
#endif

#if ALLGAMES_SUPPORT
namespace in2
{
struct zPlayer;
struct zCommonPlayer;
} // namespace in2
#endif

#if INCREDIBLES
#line 173
// zPlayer::zPlayerFlags
#define ZPLAYER_CUTSCENEREADY 0x8000 // GUESSED NAME

enum jump_state
{
    UP,
    HOLD,
    FALL_START,
    FALL
};

struct jump
{
    virtual bool Check();
    virtual void Begin();
    virtual void Update(F32 dt);
    virtual jump_state State();

    void Init(zPlayer* p, const char* n);
#if IN_JUL19
    void SetButton(U32 button);
#endif
    void StopInfluence();
    void StartBlur();
    void StopBlur();

    zPlayer* player;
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
    F32 blurLife;
    F32 blurAlpha;
    F32 blurFadeInTime;
    F32 blurFadeOutTime;
    U32 kButtonJump;
    bool need_button;
    bool stop_button;
    bool camera_track;
    char* name;
};

struct TalkData
{
    S32 anim;
    xSndGroupHandle sndid;
    void* data;
    F32 time;
};

// zPlayer::collisionFlags
static const U32 zPLAYER_COLLISION_ENV = 0x1;
static const U32 zPLAYER_COLLISION_NPC = 0x2;
static const U32 zPLAYER_COLLISION_STATDYN = 0x4; // GUESSED NAME
static const U32 zPLAYER_COLLISION_DASH_TRACK = 0x10;
#endif
#line 240

struct zPlayer : zEnt
{
#if ALLGAMES_SUPPORT
    // ADDED (evilengine, --allgames): the Rise of the Underminer player layer (allgames/in2/zIN2Player.h) builds on
    // this class and uses members Ratatouille keeps private
    friend struct in2::zPlayer;
    friend struct in2::zCommonPlayer;
#endif
#line 243
#if DEBUG || RELEASE
    static const U32 BUTTON_COUNT = 12;
    static const char* BUTTON_NAMES[BUTTON_COUNT];
    static U32 BUTTON_DEFINITIONS[BUTTON_COUNT];
#endif
#if INCREDIBLES
    static TalkData playerTalkData;
#endif
    static const S32 MAX_EXTRA_SPHERES = 5;

#if RAT
    zPlayerActionManager actionManager;
#endif
#if RAT || ROTU
    S32 index;
#endif
#if IN_JUL19
    // GUESSED NAMES
    bool refract;
    bool reflect;
    bool wasRendered;
    bool wasUpdated;
#endif

    zPlayer();
    virtual void Init(xEntAsset* asset);
#if RAT || ROTU
    virtual void SceneSetup();
    virtual void SceneEnter(zScene*);
    virtual void SceneExit(zScene*);
#else
    virtual void SceneSetup() {}
#endif
    virtual void BoundUpdate(xVec3* _pos) = 0;
    virtual bool AllowInteraction(zInteraction*) { return true; }
#if IN_JUL19
    virtual void AttackHit() {}
    virtual xEnt* GetGrabbed() { return NULL; }
#else
    virtual void AttackHit(bool) {}
#endif
    virtual void BeginUpdate(F32 dt);
#if RAT
    virtual void DefaultBeginUpdate(F32 dt);
#endif
    virtual void Update(F32 dt);
#if RAT
    virtual void DefaultUpdate(F32 dt);
#endif
    virtual void EndUpdate(F32 dt);
#if RAT
    virtual void DefaultEndUpdate(F32 dt);
#endif
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
#if RAT
    virtual void DefaultMove(xScene*, F32, xEntFrame*) {}
#endif
    virtual void Render();
#if IN_JUL19
    virtual bool WasRendered() const { return wasRendered; }
#else
    virtual bool WasRendered() const { return Get_wasRendered(); }
#endif
    virtual void HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void Reset();
    virtual bool IsDead() const;
#if INCREDIBLES
    virtual zTurret* GetTurret() const { return NULL; }
#endif
    virtual void Exit();
#if ROTU
    virtual bool IsDoingNuke() const;
#endif
#if RAT || ROTU
    virtual void Save(xSerial*) {}
    virtual void Load(xSerial*) {}
#endif
#if ROTU
    virtual void BeforeAnimMatrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone);
#endif
    virtual bool Damage(const zCombatDamageInfo& damageInfo);

    void SetLorezModelID(U32 id) { lorezModelID = id; }
    xEntDrive* GetDrive()
    {
        return &drv;
    }
#if !IN_JUL19
    virtual xEnt* GetCarriedEntity() { return NULL; }
    virtual S32* GetHeadBones() { return NULL; }
#endif
    virtual void PostRenderCleanup() {}
    virtual void RenderCustomUI() {}
    virtual bool CanTakeDamage() const { return false; }
#if RAT || ROTU
    virtual void LoadCheckPoint();
    virtual void LoadCheckPointB(xVec3 pos, F32 ang);
    virtual void StoreCheckPoint(const zPlayerCheckPoint& theCheckPoint);

    zPlayerCheckPoint& GetCheckPoint() { return checkPoint; }
#else
    virtual void LoadCheckPoint() {}
    virtual void StoreCheckPoint() {}
#endif

    virtual void SetCamera() {}
#if RAT || ROTU
    virtual void RenderEffects();
#else
    virtual void RenderEffects() {}
#endif
#if ROTU
    virtual void SetJump(zJump* new_jump);
    virtual bool JumpCheck() const;
#elif INCREDIBLES
    virtual void SetJump(jump* new_jump);
#endif

#if DEBUG || RELEASE
    virtual void SetupTweaks();
#endif

    xModelInstance* GetLorezModel() const { return lorezModel; }
    xModelInstance* GetHirezModel() const { return hirezModel; }
#if ROTU
    zPlayer* GetOtherPlayer() const { return CURPLAYERS[index == 0]; }
#elif ALLGAMES_SUPPORT
    zPlayer* GetOtherPlayer() const; // ADDED (evilengine, --allgames): for Rise of the Underminer's NPCs (zAllGames.cpp)
#endif
#line 370

#if IN_JUL19
    virtual bool GiveHealth(S32) { return false; }
#else
    virtual void GiveHealth(S32, bool) {}
#endif
    virtual void ResetHealth() {}
    virtual bool NeedsHealth() const { return false; }
    virtual const xVec3& GetFloorNormal() const { return floor_normal; }

#if RAT
    virtual bool IsFloorColliding() const { return Get_floor_collision() && CollisionOn(); }
#else
    bool IsFloorColliding() const { return Get_floor_collision() && CollisionOn(); }
#endif
#if INCREDIBLES
    F32 GetFloorCollideDistance() const { return floor_distance; }
#endif
    xEnt* GetFloorEntity() const { return floor_entity; }

    virtual const xVec3* GetFloorPosition() const { return &floor_pos; }
    virtual const char** GetBoneNames() const { return NULL; }
#if IN_JUL19
    virtual void SetEnemyIsNear(bool) {}
#endif
    virtual bool IsVisible() const { return true; }
    virtual void RenderTransparent(F32 alpha);

#if RAT || ROTU
    void ResetStats()
    {
        playStats = PlayerStats();
    }
#endif

    virtual bool NeedsIncrediPower() const { return false; }
    virtual void GiveIncrediPower(S16, bool) {}
    virtual void TakeIncrediPower(F32) {}
    virtual bool IsSwimming() const { return false; }
#if ROTU
    virtual S32 IsPunching() { return FALSE; }
    virtual S32 IsIdle() { return FALSE; }
    virtual S32 IsFalling() { return FALSE; }
#elif INCREDIBLES
    bool IsFalling() const
    {
        return !GetJump() && GetFloorSurface();
    }
#endif

#if RAT || ROTU
    zPlayerInput& GetPlayerInput() { return playerInput; }
#endif
#if ROTU
    zHelperAI& GetHelperAI() { return helperAI; }
    const zMeshPosition& GetCurrentMeshPos() const { return currentMeshPos; }
    void SetCurrentMeshPos(zMeshPosition* pos) { currentMeshPos = *pos; }
#endif

#if RAT
    F32 GetPredictedVelocityMag() const { return predictCurrVel; }
#endif
    void GetPredictedVelocity(xVec3& velocity) const; // UNUSED
    void SetPredictedVelocityMag(F32 magnitude); // UNUSED

    bool CollisionOn() const { return Get_collisionOn(); }

#if RAT || ROTU
    virtual bool FindShortestCollision(xSweptSphere& sws, U32& collisionFlags, S32 penby, bool);
    virtual void FindStaticCollisions(const xSphere** spheres, S32 numSpheres, const xVec3& initialDisplacement, const xVec3& validDepenetration);
#else
    virtual void ParseIni();
    virtual void AddStates(xAnimTable*) {}
    virtual void AddTransitions(xAnimTable*) {}
    virtual bool FindShortestCollision(xSweptSphere& sws, U32& collisionFlags, S32 penby);
    virtual void FindStaticCollisions(const xSphere& sphere);
    virtual bool CollisionResponse(const xVec3& current_dir, const SphereCollisionResults& scene_collide, xVec3& response_dpos);
    virtual void RegisterCollision(const SphereCollisionResults&) {}
    virtual bool StayOnGround();
    virtual F32 InitialDepenetrationVelocity();
    virtual void ReactiveAnimationCollided() {}
    virtual xEnt* get_floor_entity() { return NULL; }
#endif
    virtual xVec3 get_target();
    F32 GetFallingTime() { return fallingTime; }
#if !IN_JUL19
    virtual F32 GetScreenFadeTime() { return 0.5f; }
    virtual F32 StartScreenFadeAt() { return 0.0f; }
#endif
#if RAT
    virtual F32 PredictY(F32 time) const;
#endif

#if INCREDIBLES
    void SpeakStart(xSndGroupHandle hSoundGroup, S32 anim);
    void SpeakStop();
    void SpeakUpdate(F32 dt);
#endif
    void UseLorezModel(bool useLorez);
    static void zPlayerEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    void InitHitSoundsMap();
    void mblur_setup();
    S32 GetCollisionSpheres(const xSphere** sphereArray);
    static bool IsAnyCheating();
#if RAT || ROTU
    S32 GetCameraFocus();
#endif
    xVec3 get_bone_world_position(S32 bone);
    void UpdatePlayerDrive(F32 dt);
#if RAT
    void Predict(xVec3* pos, F32 timeIntoFuture, F32 leadFactor, bool useTurn, bool useY = true);
#elif INCREDIBLES
    void Predict(xVec3* pos, F32 timeIntoFuture, F32 leadFactor, bool useTurn);
#endif
    void CollideTrigger(xScene* sc);
    static F32 GetStartFadeDistance();
#if RAT || ROTU
    static F32 GetEndFadeDistance();
#endif
    static U32 DepenQuery(xEnt* p, xEnt*, xScene*, F32, xCollis* coll); // UNUSED
    void QuickCullMergeExtraSpheres();
    xVec3 ResolveStaticCollisions(); // UNUSED
    void GetParameterList(const char* name, F32* value, S32 count, const F32* default_value);
    void CalcAnimSpeed(F32 mag, F32* animspeeds);
    bool mblur_active() const;
    bool mblur_activate(F32 lifetime, F32 alpha);
    void mblur_set_default_config();
#if !ROTU
    void mblur_set_config(F32 radius, F32 color_red, F32 color_green, F32 color_blue, F32 color_alpha, F32 card_dist,
                          F32 zbias, S32 max_card_renders);
#endif
    void mblur_set_lifetime(F32 value, F32 time);
    void mblur_set_alpha(F32 value, F32 time);
    void mblur_deactivate();
    F32 mblur_get_lifetime() const; // UNUSED
    F32 mblur_get_lifetime_goal() const;
    F32 mblur_get_alpha() const; // UNUSED
    F32 mblur_get_alpha_goal() const;
#if RAT || ROTU
    S32 NPCAttackerGetTotal(ezNPCAttackerType inType);
    static S32 NPCAttackerGetTotalForAll(ezNPCAttackerType inType);
    bool RoundRobinIsValid();
    bool RoundRobinIsNPC(zNPC::zNPCCommon* isNPC);
    zNPC::zNPCCommon* RoundRobinGet();
#endif
#if RAT
    bool HandleFlyCheat(xScene*, F32 dt, xEntFrame* frame);
#endif
#if !IN_JUL19
    void Update_MiscDamage(F32);
#endif
#if DEBUG || RELEASE
    void Update_SlowMotion(F32);
#endif
    void GetParameter(const char* name, bool* value, bool default_value);
    void GetParameter(const char* name, F32* value, F32 default_value);
    void GetParameter(const char* name, U8* value, U8 default_value);
    void GetParameter(const char* name, U32* value, U32 default_value); // UNUSED
    void GetParameter(const char* name, S32* value, S32 default_value);
    void GetParameter(const char* name, S16* value, S16 default_value);
    void GetParameter(const char* name, xVec3* value, xVec3 default_value);
    void GetParameter(const char* name, const char** value, const char* default_value); // UNUSED
    void HeadScaleBeforeRender();
#if !RAT
    void Update_Entity(F32 dt);
    void Update_Teeter(F32 dt);
#endif
    void Update_PlaySoundInIdleAnim(F32 dt);
    void Update_Prediction(F32 dt);
#if DEBUG || RELEASE
    void AnimPhysicsDebugReset();
    void AnimPhysicsDebugUpdate(F32);
#endif
    void Update_BaseTimers(F32 dt);
    void Update_Fall(F32 dt);
#if RAT || ROTU
    void RegisterDamage(S32 damage, zHitSource hitSource);
#else
    void Update_PlayerDeathState(F32 dt);
#endif
    void ReactiveAnimationCollision();
    void mblur_update(F32);
#if RAT || ROTU
    void EnemyKilledComboUpdate(F32 dt);
    void RoundRobinUpdate(F32 dt);
#endif
    ReticleOrder GetReticleOrder(xEnt* ent) const;
    void Render_Reticle(xEnt*);
    void mblur_reset();
    void HandleCollision(xScene* sc, F32 dt, F32 settleRate);
    void Collide(xScene*, F32 dt, F32 settle_rate, F32 max_settle_amount, F32 ground_threshold);
    void CollideSettle(bool on_ground_last_frame, F32 dt, F32 settle_rate, F32 max_settle_amount, F32 ground_threshold);
    void AdjustDepenetration(xVec3& depenetration, F32 dt);
#if IN_JUL19
    void ComputeDepenetration(const xSphere** spheres, S32 num_spheres, F32, const xVec3 initial_disp, xVec3& dpos);
#else
    void ComputeDepenetration(const xSphere** spheres, S32 num_spheres, const xVec3 initial_disp, xVec3& dpos);
#endif
    bool FindShortestCollision(const xSphere** spheres, S32 num_spheres, const xVec3& initial_disp, const xVec3& dir, F32 dist, SphereCollisionResults& results);
    void SweptSphereCollideCheckFloor(SphereCollisionResults& scene_collide);
    void SweptSphereCollideComputeResponse(S32 stuck_collisions, SphereCollisionResults* scene_collide, S32 depth, const xVec3& current_dir, xVec3& remaining_dpos);
    void SweptSphereCollide(const xSphere** spheres, S32 num_spheres, const xVec3& initial_disp, xVec3& dpos);
    bool IsNearLedgeNow() const;
#if IN_JUL19
    void CollisionOnOff(bool off);
#endif
#if INCREDIBLES
    void TranslateMovement();
#endif
    void mblur_get_center(xVec3& center);
#if RAT
    void mblur_refresh_test();
#endif
#if RAT || ROTU
    void NPCAttackerAddPrvt(zNPC::zNPCCommon* addAttacker, S32 listIdx);
    zNPC::zNPCCommon* NPCAttackerGet(ezNPCAttackerType inType, S32 idx);
    void NPCAttackerAdd(zNPC::zNPCCommon* addAttacker);
    void NPCAttackerReset();
    void RoundRobinAttacking();
    static bool AllControlOff();
#endif

#if !IN_JUL19
    virtual bool IsInteractioning() { return false; }
#endif

#if RAT || ROTU
    bool CanSayOneLiner();
#endif
#if ROTU
    bool IsUsingLeftHUD();
    bool IsUsingRightHUD() { return !IsUsingLeftHUD(); }
    void Portaling(U32);

    static void ClearGalleryPickupPoints() { galleryPickupPoints = 0; }
    static void GiveGalleryPickupPoints(S32 points);
    static S32 GetGalleryPickupPoints();
    static void SwitchedNavmeshes();
    void SwitchNavMesh();
    bool IsDefinitelyOffScreen() const;
    void SetupHumanPlayer(bool useUnusedPad);
    void SetAIController();
    void MakeAIPlayer();
    void MakeHumanPlayer(zPad* newPad, bool checkOnScreen);
    void MakeHumanPlayerPort(S32 port, bool checkOnScreen);
    void SetHumanController(zPad* newPad);
    bool IsOkToSwitchPlayers();
    bool IsSwitchPlayerValid();
    bool IsHumanControlled();
    bool IsSinglePlayer();
    void VisuallyIdentifyUpdate(F32 dt);
    void VisuallyIdentifyRender();
    void VisuallyIdentify();
    S32 IShouldMoveAwayFrom(zPlayer* other);
    zJump* GetJump() const;

    const zMeshPosition& GetValidMeshPos() const
    {
        return validMeshPos;
    }

    const zMeshCircle& GetMeshCircle() const
    {
        return meshCircle;
    }
#elif ALLGAMES_SUPPORT
    // ADDED (evilengine, --allgames): which side of Rise of the Underminer's HUD a player's pickups fly to (its pickups
    // ask). Defined in allgames/zAllGames.cpp.
    bool IsUsingRightHUD();
#elif INCREDIBLES
#line 636
    jump* GetJump() const;
#endif
#line 638

#if RAT || ROTU
    void Set_floor_collision() { zPlayerFlags |= (1 << 1); }
    void Set_floor_interior() { zPlayerFlags |= (1 << 2); }
    void Set_collisionOn() { zPlayerFlags |= (1 << 3); }
    void Set_gravityDisabled() { zPlayerFlags |= (1 << 4); }
    void Set_floor_is_npc() { zPlayerFlags |= (1 << 13); }
    void Set_cutsceneReady() { zPlayerFlags |= (1 << 14); }
#if ROTU
    void Set_noStandFloorEnts() { zPlayerFlags |= (1 << 23); }
#endif

    void Set_visible(bool bSet) { bSet ? (zPlayerFlags |= (1 << 6)) : (zPlayerFlags &= ~(1 << 6)); }
    void Set_refract(bool bSet) { bSet ? (zPlayerFlags |= (1 << 7)) : (zPlayerFlags &= ~(1 << 7)); }
    void Set_reflect(bool bSet) { bSet ? (zPlayerFlags |= (1 << 8)) : (zPlayerFlags &= ~(1 << 8)); }
    void Set_wasRendered(bool bSet) { bSet ? (zPlayerFlags |= (1 << 9)) : (zPlayerFlags &= ~(1 << 9)); }
    void Set_wasUpdated(bool bSet) { bSet ? (zPlayerFlags |= (1 << 10)) : (zPlayerFlags &= ~(1 << 10)); }
    void Set_nearEnemy(bool bSet) { bSet ? (zPlayerFlags |= (1 << 11)) : (zPlayerFlags &= ~(1 << 11)); }
    void Set_nearEnemyPrevious(bool bSet) { bSet ? (zPlayerFlags |= (1 << 12)) : (zPlayerFlags &= ~(1 << 12)); }
#if ROTU
    void Set_attemptTeleport(bool bSet) { bSet ? (zPlayerFlags |= (1 << 21)) : (zPlayerFlags &= ~(1 << 21)); }
#endif
    void Set_defeated(bool bSet) { bSet ? (zPlayerFlags |= (1 << 15)) : (zPlayerFlags &= ~(1 << 15)); }
#if RAT
    void Set_cameraFocus(bool bSet) { bSet ? (zPlayerFlags |= (1 << 16)) : (zPlayerFlags &= ~(1 << 16)); }
    void Set_humanPlayer(bool bSet) { bSet ? (zPlayerFlags |= (1 << 18)) : (zPlayerFlags &= ~(1 << 18)); }
    void Set_cameraOverrideFocus(bool bSet) { bSet ? (zPlayerFlags |= (1 << 19)) : (zPlayerFlags &= ~(1 << 19)); }
    void Set_navMeshCollision(bool bSet) { bSet ? (zPlayerFlags |= (1 << 21)) : (zPlayerFlags &= ~(1 << 21)); }
    void Set_useBaseSphere(bool bSet) { bSet ? (zPlayerFlags |= (1 << 22)) : (zPlayerFlags &= ~(1 << 22)); }
    void Set_settlePass(bool bSet) { bSet ? (zPlayerFlags |= (1 << 23)) : (zPlayerFlags &= ~(1 << 23)); }
#else
    void Set_onMesh(bool bSet) { bSet ? (zPlayerFlags |= (1 << 16)) : (zPlayerFlags &= ~(1 << 16)); }
    void Set_cameraFocus(bool bSet) { bSet ? (zPlayerFlags |= (1 << 17)) : (zPlayerFlags &= ~(1 << 17)); }
    void Set_walkingOn(bool bSet);
    void Set_humanPlayer(bool bSet) { bSet ? (zPlayerFlags |= (1 << 19)) : (zPlayerFlags &= ~(1 << 19)); }
    void Set_cameraOverrideFocus(bool bSet) { bSet ? (zPlayerFlags |= (1 << 20)) : (zPlayerFlags &= ~(1 << 20)); }
    void Set_navMeshCollision(bool bSet) { bSet ? (zPlayerFlags |= (1 << 22)) : (zPlayerFlags &= ~(1 << 22)); }
#endif

    bool Get_visible() const { return (zPlayerFlags >> 6) & 0x1; }
    bool Get_wasRendered() const { return (zPlayerFlags >> 9) & 0x1; }
    bool Get_nearEnemy() const { return (zPlayerFlags >> 11) & 0x1; }
    bool Get_nearEnemyPrevious() const { return (zPlayerFlags >> 12) & 0x1; }
    bool Get_cutsceneReady() const { return (zPlayerFlags >> 14) & 0x1; }
    bool Get_defeated() const { return (zPlayerFlags >> 15) & 0x1; }
#if RAT
    bool Get_cameraFocus() const { return (zPlayerFlags >> 16) & 0x1; }
    bool Get_walkingOn() const { return (zPlayerFlags >> 17) & 0x1; }
    bool Get_humanPlayer() const { return (zPlayerFlags >> 18) & 0x1; }
    bool Get_cameraOverrideFocus() const { return (zPlayerFlags >> 19) & 0x1; }
    bool Get_navMeshCollision() const { return (zPlayerFlags >> 21) & 0x1; }
    bool Get_useBaseSphere() const { return (zPlayerFlags >> 22) & 0x1; }
    bool Get_settlePass() const { return (zPlayerFlags >> 23) & 0x1; }
#else
    bool Get_onMesh() const { return (zPlayerFlags >> 16) & 0x1; }
    bool Get_cameraFocus() const { return (zPlayerFlags >> 17) & 0x1; }
    bool Get_walkingOn() const { return (zPlayerFlags >> 18) & 0x1; }
    bool Get_attemptTeleport() const { return (zPlayerFlags >> 21) & 0x1; }
    bool Get_humanPlayer() const { return (zPlayerFlags >> 19) & 0x1; }
    bool Get_cameraOverrideFocus() const { return (zPlayerFlags >> 20) & 0x1; }
    bool Get_navMeshCollision() const { return (zPlayerFlags >> 22) & 0x1; }
    bool Get_noStandFloorEnts() const { return (zPlayerFlags >> 23) & 0x1; }
#endif

    void Clear_switch_to_slide() { zPlayerFlags &= ~(1 << 0); }
    void Clear_floor_collision() { zPlayerFlags &= ~(1 << 1); }
    void Clear_floor_interior() { zPlayerFlags &= ~(1 << 2); }
    void Clear_collisionOn() { zPlayerFlags &= ~(1 << 3); }
    void Clear_gravityDisabled() { zPlayerFlags &= ~(1 << 4); }
    void Clear_floor_is_npc() { zPlayerFlags &= ~(1 << 13); }
    void Clear_cutsceneReady() { zPlayerFlags &= ~(1 << 14); }
#if ROTU
    void Clear_noStandFloorEnts() { zPlayerFlags &= ~(1 << 23); }
#endif

    bool Get_floor_collision() const { return (zPlayerFlags >> 1) & 0x1; }
    bool Get_collisionOn() const { return (zPlayerFlags >> 3) & 0x1; }
    bool Get_gravityDisabled() const { return (zPlayerFlags >> 4) & 0x1; }
    bool Get_floor_is_npc() const { return (zPlayerFlags >> 13) & 0x1; }

    bool Get_collision_underneath() const { return (zPlayerFlags >> 5) & 0x1; }
    void Set_collision_underneath() { zPlayerFlags |= (1 << 5); }
    void Clear_collision_underneath() { zPlayerFlags &= ~(1 << 5); }
#else
    void Set_started_death_screen_fade() { zPlayerFlags |= (1 << 0); }
    void Set_floor_collision() { zPlayerFlags |= (1 << 2); }
    void Set_floor_interior() { zPlayerFlags |= (1 << 3); }
    void Set_collisionOn() { zPlayerFlags |= (1 << 4); }
    void Set_gravityDisabled() { zPlayerFlags |= (1 << 5); }
    void Set_collision_underneath() { zPlayerFlags |= (1 << 6); }
    void Set_floor_is_npc() { zPlayerFlags |= (1 << 14); }
    void Set_cutsceneReady() { zPlayerFlags |= ZPLAYER_CUTSCENEREADY; }

    void Set_visible(bool bSet) { bSet ? (zPlayerFlags |= (1 << 7)) : (zPlayerFlags &= ~(1 << 7)); }
    void Set_refract(bool bSet) { bSet ? (zPlayerFlags |= (1 << 8)) : (zPlayerFlags &= ~(1 << 8)); }
    void Set_reflect(bool bSet) { bSet ? (zPlayerFlags |= (1 << 9)) : (zPlayerFlags &= ~(1 << 9)); }
    void Set_wasRendered(bool bSet) { bSet ? (zPlayerFlags |= (1 << 10)) : (zPlayerFlags &= ~(1 << 10)); }
    void Set_wasUpdated(bool bSet) { bSet ? (zPlayerFlags |= (1 << 11)) : (zPlayerFlags &= ~(1 << 11)); }
    void Set_nearEnemy(bool bSet) { bSet ? (zPlayerFlags |= (1 << 12)) : (zPlayerFlags &= ~(1 << 12)); }
    void Set_nearEnemyPrevious(bool bSet) { bSet ? (zPlayerFlags |= (1 << 13)) : (zPlayerFlags &= ~(1 << 13)); }

    bool Get_started_death_screen_fade() const { return (zPlayerFlags >> 0) & 0x1; }
    bool Get_floor_collision() const { return (zPlayerFlags >> 2) & 0x1; }
    bool Get_floor_interior() const { return (zPlayerFlags >> 3) & 0x1; }
    bool Get_collisionOn() const { return (zPlayerFlags >> 4) & 0x1; }
    bool Get_gravityDisabled() const { return (zPlayerFlags >> 5) & 0x1; }
    bool Get_collision_underneath() const { return (zPlayerFlags >> 6) & 0x1; }
    bool Get_visible() const { return (zPlayerFlags >> 7) & 0x1; }
    bool Get_wasRendered() const { return (zPlayerFlags >> 10) & 0x1; }
    bool Get_wasUpdated() const { return (zPlayerFlags >> 11) & 0x1; }
    bool Get_nearEnemy() const { return (zPlayerFlags >> 12) & 0x1; }
    bool Get_nearEnemyPrevious() const { return (zPlayerFlags >> 13) & 0x1; }
    bool Get_floor_is_npc() const { return (zPlayerFlags >> 14) & 0x1; }
    bool Get_cutsceneReady() const { return (zPlayerFlags >> 15) & 0x1; }

    void Clear_started_death_screen_fade() { zPlayerFlags &= ~(1 << 0); }
    void Clear_switch_to_slide() { zPlayerFlags &= ~(1 << 1); }
    void Clear_floor_collision() { zPlayerFlags &= ~(1 << 2); }
    void Clear_floor_interior() { zPlayerFlags &= ~(1 << 3); }
    void Clear_collisionOn() { zPlayerFlags &= ~(1 << 4); }
    void Clear_gravityDisabled() { zPlayerFlags &= ~(1 << 5); }
    void Clear_collision_underneath() { zPlayerFlags &= ~(1 << 6); }
    void Clear_floor_is_npc() { zPlayerFlags &= ~(1 << 14); }
    void Clear_cutsceneReady() { zPlayerFlags &= ~(1 << 15); }
#endif

#if RAT
    void Update_Control();
#endif

#if RAT || ROTU
    void TurnControlOn(zControlOwner owner)
    {
        controlOff &= ~owner;
    }
    void TurnControlOff(zControlOwner owner)
    {
        controlOff |= owner;
    }

    bool IsCheating() const { return cheatMode; }

    U32 GetControlOff() const { return controlOff; }
    bool IsControlOn() const { return controlOff == 0; }

    zPad* GetPad()
    {
        return pad;
    }
#endif

#if ROTU || ALLGAMES_SUPPORT
    void SetPad(zPad* newPad)
    {
        pad = newPad;
    }
#endif

    U32* GetHitSoundsMap() const { return hitSoundsMap; }

#if !IN_JUL19
    virtual void SetEnemyIsNear(bool isit);
#endif
#if RAT || ROTU
    virtual void EnemyKilled(zNPC::zNPCCommon* npc);
#if RAT
    virtual bool IsJumping() const = 0;
#endif
    virtual void ParseIni();
#endif
    xAnimTable* CreateAnimTable();
#if RAT
    virtual void AddStates(xAnimTable* table);
#elif ROTU
    virtual void AddStates(xAnimTable*) {}
#endif
#if RAT || ROTU
    virtual void AddTransitions(xAnimTable*) {}
#if RAT
    virtual void InitActions() = 0;
#endif
    virtual bool CollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos);
#if RAT
    virtual bool DefaultCollisionResponse(const xVec3& current_dir, const SphereCollisionResults& scene_collide, xVec3& response_dpos);
#endif
    virtual void RegisterCollision(const SphereCollisionResults&) {}
    virtual bool StayOnGround();
    virtual bool CollideWithNPC() { return true; }
    virtual F32 InitialDepenetrationVelocity();
    virtual void ReactiveAnimationCollided() {}
#endif

    xSurface* GetFloorSurface() const
    {
        return floor_surface;
    }

#if ROTU
    F32 GetHealthRatio() const;
#endif

    zCombat* GetCombat() const
    {
        return zCombatGetFrom(this);
    }

    zCombat* GetCombat()
    {
        return zCombatGetFrom(this);
    }

    S32 GetCurrentHitPoints() const
    {
        const zCombat* combat = GetCombat();
        if (combat) {
            return combat->currentHitPoints;
        }
        return 0;
    }

    S32 GetMaximumHitPoints() const
    {
        const zCombat* combat = GetCombat();
        if (combat) {
            return combat->maximumHitPoints;
        }
        return 0;
    }

    bool IsNearLedge() const
    {
        if (!currentIsNearLedgeValid) {
            currentIsNearLedgeValid = true;
            currentIsNearLedge = IsNearLedgeNow();
        }
        return currentIsNearLedge;
    }

#if ROTU
    zPad* TakePad()
    {
        zPad* p = pad;
        pad = NULL;
        return p;
    }
#endif

    struct PlayerStats
    {
        S32 enemiesDefeated;
        S32 meleeDamage;
        S32 airMeleeDamage;
        S32 rangeDamage;
        S32 dodgeDamage;
        S32 finishingMoves;
        S32 damageTaken;
        S32 biggestCombo;
        S32 timesDefeated;
    };

    struct mblur_data
    {
        xModelBlur::config_data cfg;
        xModelBlur blur;
    };

    xVec3 trigLastFramePos;
#if ROTU
    zHud::HealthMeter* pHealthMeter; // GUESSED NAME
    zHud::SuperMoveVials* pSuperMoveVials; // GUESSED NAME
    zHud::ExperiencePointMeter* pExperiencePointMeter; // GUESSED NAME
#elif INCREDIBLES
    xOneLinerManager* pOneLinerSys;
#if IN_JUL19
    F32 chronosTimer; // GUESSED NAME
    F32 unkF8;
#endif
    zHud::Incredimeter* pIncredimeter;
    zHud::BossMeter* pBossMeter;
    zHud::FamilyMeter* pFamilyMeter;
#endif
    xScene* sc;
#if INCREDIBLES
    xLightKit* lightKit;
#endif
    xMat4x3 lastmat;
#if RAT || ROTU
    PlayerStats playStats;
#endif
#if RAT
    eBrainType brain_id;
#else
    S32 brain_id;
#endif
#if RAT || ROTU
    xVec3 floor_pos;
    xVec3 floor_normal;
    xSphere extraSpheres[MAX_EXTRA_SPHERES];
    S32 numExtraSpheres;
    S32 zPlayerFlags;
    F32 collision_underneath_height;
    F32 collision_underneath_time;
    mblur_data* mblur;

protected:
    zPad* pad;
#if ROTU
    S32 teeter; // GUESSED NAME
#endif
    F32 slipFadeTimer;
    S32 slide;
    F32 slideTimer;
    F32 controlOffTimer;
    F32 controlOnTime;
    U32 controlOff;
    U32 controlOnEvent;
    zPlayerCheckPoint checkPoint;
    bool cheatMode;
#if ROTU
    zMeshPosition validMeshPos; // GUESSED NAME
    zMeshPosition currentMeshPos; // GUESSED NAME
    zMeshCircle meshCircle; // GUESSED NAME
#endif
    zPlayerInput playerInput;
#if ROTU
    U8 unk2D4[0xC];
    zHelperAI helperAI; // GUESSED NAME
    F32 visuallyIdentifyTimer; // GUESSED NAME
    xDecalSimple visuallyIdentifyDecal; // GUESSED NAME
#endif
#elif IN_JUL19
    U32 visible; // GUESSED NAME
#endif
    xVec3 lastDeltaPos;
    F32 update_dt;
    F32 last_update_dt;
    xVec3 update_motion;
    xVec3 previous_position;
#if ROTU
    zJump* currentJump;
#elif INCREDIBLES
    jump* currentJump;
#endif
    xVec3 predictRotate;
    xVec3 predictTranslate;
    F32 predictAngV;
    xVec3 predictCurrDir;
    F32 predictCurrVel;
    zSlideCam* slideCam;
    xJSPHeader* floor_jsp;
    xClumpCollBSPTriangle* floor_bspTriangle;
    xVec3 floorNorm;
    S32 slope;
    F32 floor_collision_timer;
    F32 floor_distance;
    xEnt* floor_entity;
    U32 floor_oid;
    xSurface* floor_surface;
#if INCREDIBLES
    xVec3 floor_pos;
    xVec3 floor_normal;
    xSphere extraSpheres[MAX_EXTRA_SPHERES];
    S32 numExtraSpheres;
#endif
    U32 collisionFlags;
    mutable bool currentIsNearLedge;
    mutable bool currentIsNearLedgeValid;
#if INCREDIBLES
    F32 depenetration_velocity;
#endif
    F32 fallingTime;
#if !IN_JUL19
    F32 idleAnimationTimer;
#endif
#if ROTU
    F32 noStandFloorTimer; // GUESSED NAME
#endif
#if RAT || ROTU
    U32 lorezModelID;
    xModelInstance* lorezModel;
    xModelInstance* hirezModel;
    zNPCAttackerData npcAttacker[ezNPCAT_Total];
    zNPC::zNPCCommon* roundRobinMelee;
    F32 roundRobinTimeOut;
    F32 enemyKilledComboTimer;
    S32 enemyKilledCombo;

private:
    F32 depenetration_velocity;
#endif
    xEntShadow entShadow_embedded;
    xShadowSimpleCache simpShadow_embedded;
    U32 loaded_assetid;
    xEntDrive drv;
#if !RAT
    F32 floorDist[4];
    F32 floorTimer[4];
    xVec3 floorSupp[4];
#endif
    U16 parametersSize;
    xModelAssetParam* parameters;
    xEnt* reticleTarget;
    RpAtomic* reticleModel;
    F32 reticleRot;
    F32 reticleAlpha;
    xMat4x3 reticleMat;
#if INCREDIBLES
#if IN_JUL19
    U8 unk4B0[4];
#endif
    F32 deathTimer;
#if !IN_JUL19
    bool deathStartedAnim;
#endif
#endif
    F32 idleSoundTimer;
    U32 oldSlidePen;
#if INCREDIBLES
    S32 zPlayerFlags;
    F32 collision_underneath_height;
    F32 collision_underneath_time;
    mblur_data* mblur;
#endif

#if DEBUG || RELEASE
    struct
    {
        static const S32 POS_COUNT_MAX = 180;

        bool debugging;
        xVec3 positions[POS_COUNT_MAX];
        xVec3 startPos;
        xVec3 endPos;
        S32 posCount;
    } physicsDebug;
#endif

public:
    U32* hitSoundsMap;
#if INCREDIBLES
    U32 lorezModelID;
    xModelInstance* lorezModel;
    xModelInstance* hirezModel;
#endif

#if ROTU
    static S32 galleryPickupPoints;
#endif
};

bool zPlayerIsOnScreen(xVec3 pos);

#if ROTU
extern F32 FOLLOW_SND_PITCH;
#endif

#endif
#line 1095
