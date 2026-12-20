#ifndef ZCOMMONPLAYER_H
#define ZCOMMONPLAYER_H

#include "zPlayer.h"
#include "zPlayerConstrainer.h"
#include "zPlayerOneLinerData.h"
#include "zGlobals.h"
#include "xJaw.h"
#if RAT
#include "zContextObject.h"
#endif

struct pointer_asset;
struct tweak_info;
struct xModelInstance;
struct xNearFloorPoly;
struct zParEmitter;
struct xEnv;
struct xHierarchyBoundInitData;
struct xLight;
struct zSurfAssetIN;
class zCarryableObject;
class zCombatAttack;
class zInteraction;
class zMeshPosition;
class zNPCBase;
class zSpringboard;
#if INCREDIBLES
class zKaboomMinigame;

namespace xRumble {

struct effect;

} // namespace xRumble
#endif

#if !RAT || ALLGAMES_SUPPORT
#define MAX_EXP_POINTS 27500
#endif

enum zCommonPlayerUpgradeType
{
    ezCommonPlayerUpgradeType_Melee,
    ezCommonPlayerUpgradeType_AirMelee,
    ezCommonPlayerUpgradeType_Distance,
    ezCommonPlayerUpgradeType_Health,
    ezCommonPlayerUpgradeType_NukeCnt,
    ezCommonPlayerUpgradeType_Count
};

enum zCommonPlayerUpgradeLevel
{
    ezCommonPlayerUpgradeLevel_Normal,
    ezCommonPlayerUpgradeLevel_Level1,
    ezCommonPlayerUpgradeLevel_Level2,
    ezCommonPlayerUpgradeLevel_Count
};

enum ezCommonPlayerRumbleType // GUESSED NAME
{
    // GUESSED NAMES, except ezCommonPlayerRumbleType_Count
    ezCommonPlayerRumbleType_Small,
    ezCommonPlayerRumbleType_Medium,
    ezCommonPlayerRumbleType_Large,
    ezCommonPlayerRumbleType_Count
};

#if IN_JUL19
struct zCommonPlayer;

struct jump_ledge : jump
{
    virtual bool Check();
    virtual void Init(zCommonPlayer* p, const char* n);

    bool ShouldCheckLedge();

    F32 check_delay; // GUESSED NAME
};
#endif

struct zCommonPlayer : zPlayer
{
#if ALLGAMES_SUPPORT
    // ADDED (evilengine, --allgames): the Rise of the Underminer player layer (allgames/in2/zIN2Player.h) builds on
    // this class and uses members Ratatouille keeps private
    friend struct in2::zPlayer;
    friend struct in2::zCommonPlayer;
#endif
#line 85
#if RAT || ROTU
    enum LedgeState
    {
        LedgeState_None,
        LedgeState_JumpInterp,
        LedgeState_Grab,
        LedgeState_Count,
        LedgeState_ForceSize = FORCEENUMSIZEINT
    };

    struct LedgeGrabParams
    {
        LedgeState state;
        struct
        {
            bool hasGrabbedLedge : 1;
            bool inLedgeAnim : 1;
            bool foundValidLedge : 1;
            U32 pad : 27;
        } flags;
        F32 delay;
        xVec3 playerToLedge;
        xVec3 player_bound_pos;
        xVec3 grab_position;
        xVec3 flipUpTrans;
    };
#endif

    struct FootLockInfo
    {
        xVec3 offset;
        S32 bone;
        xVec3 lockPos;
    };

    class StepFX
    {
        friend struct zCommonPlayer;
#if ALLGAMES_SUPPORT
        friend struct in2::zCommonPlayer; // ADDED (evilengine, --allgames)
#endif
#line 123

        struct zFootstepDetect
        {
            xVec3 last_emit_position;
            bool was_lifted;
        };

        class zDecalEmitterList;

        zSurfAssetIN* currentSurface;
        zSurfAssetIN* lastSurface;
        F32 lastSurfaceTime;
        zFootstepDetect footsteps[2];
        zDecalEmitterList* decals;
#if RAT || ROTU
        F32 dust_emit_time_L;
        F32 dust_time_L;
        F32 dust_emit_remaining_L;
        F32 dust_emit_time_R;
        F32 dust_time_R;
        F32 dust_emit_remaining_R;
#endif

    public:
        struct zDecalEmitterWithID;

        void Init_StepFX();
        void Update_StepFXLeaveCurrentSurface();
        zSurfAssetIN* Update_StepFXGetNewSurface(zCommonPlayer* player);
        void Update_StepFXUpdateLastSurface(F32 dt);
        void Update_StepFXSurfaces(F32 dt, zCommonPlayer* player);
        void Update_StepFX(F32 dt, U32 leftAnkleIndex, U32 leftToeIndex, U32 rightAnkleIndex, U32 rightToeIndex, zCommonPlayer* player);
        bool Update_StepFXDetect(F32 dt, zFootstepDetect& footstep, const xVec3& anklePos, const xVec3& toePos, zCommonPlayer* player);
#if RAT || ROTU
        void Update_StepFXDust(F32 dt, const xVec3& unprojAnklePos, const xVec3& unprojToePos, const xPlane& plane, zCommonPlayer* player, F32, F32);
#endif
        void Update_StepFXEmit(F32 dt, const xVec3& unprojAnklePos, const xVec3& unprojToePos, const xPlane& plane, xSndGroupHandle sound, zParEmitter* emitter, zDecalEmitterWithID* decal, zCommonPlayer* player);
    };

    enum HitType
    {
        eHitType_None = -1,
        eHitType_BackGround,
        eHitType_FrontGround,
        eHitType_BackAir,
        eHitType_FrontAir,
        eHitType_BackPlayerHit,
        eHitType_FrontPlayerHit,
        eHitType_InfiniteFall,
        eHitType_FallInGoo,
        eHitType_OffMesh
    };

    struct Point
    {
        F32 value;
        F32 time;
    };

#define MAX_SUPRESS_CURVE_SEGS 2

    struct MoveSupressParams
    {
        Point points[3];
        bool pointsInitialized[3];
        bool verified_init;
        U32 num_segments;
        F32 cur_time;
        F32 cur_supression;
    };

    struct AttackFX
    {
        U32 anim;
        F32 start;
        F32 end;
        U16 flags;
        U8 upgrade;
        U8 bone;
        F32 dt;
        xMat4x3* mat;
        U32 num;
        void* data;
    };

    enum AutoMoveMode
    {
        eAutoMoveOff,
        eAutoMoveMoving,
        eAutoMoveInterp
    };

#if RAT
    struct zPlayerCarryInfo
    {
        zCarryableObject* grabbed;
        U32 grabbedModelID;
        U32 animCode;
        xVec3 targetVelocity;
        U32 lerpedIn;
        xMat4x3 spin;
        xQuat startQuat;
        xQuat endQuat;
        xVec3 objScale;
        xVec3 physicsTranslation;
        F32 radius;
        bool orientToPlayer;
        bool destroyed;
        F32 targetRot;
        F32 startRot;
        U32 grabTarget;
        xVec3 grabOffset;
        F32 grabLerpLast;
        U32 grabYclear;
        F32 grab_emit_remaining;
        F32 grab_dust_time;

        void Reset();
    };
#endif

#if RAT || ROTU
    static U32 NUKE_CAPACITY_START;
#endif
#if DEBUG || RELEASE
    static const S32 MAX_STATES = 16;
#endif

#if RAT
    zContextObjectManager contextManager;
#elif ROTU
    zPlayerActionManager actionManager;
#endif
    bool has_picked_up_incredimeter;
#if IN_JUL19
    bool has_grabbed_ledge;
#else
    bool has_picked_up_health;
#endif
    bool has_grabbed_zipline;
#if DEBUG || RELEASE
    xLight* light;
    bool lightOn;
#endif
#if INCREDIBLES
    zTurret* turret;
    zKaboomMinigame* kaboomMinigame;
    F32 upSpeed;
    F32 upDist;
    xVec3 targUp;
    xVec3 currUp;
    xVec3 lastAxis;
    xMat4x3 rootMat;
#endif
    F32 stickFlickMinTimer;
    F32 stickFlickMaxTimer;
    F32 stickFlickAngle;
    F32 stickFlickUnit[2];
#if RAT || ROTU
    LedgeGrabParams ledge;
#if ROTU
    F32 walkOnTimer; // GUESSED NAME
#endif
#endif
#if IN_JUL19
    F32 ledge_dirt_wait_time;
    F32 ledge_dirt_wait;
    F32 ledge_dirt_time;
    F32 ledge_dirt_drop_time;
    F32 ledge_dirt_emit_remaining1;
    F32 ledge_dirt_emit_remaining2;
    F32 ledge_dirt_offset;
#endif

protected:
#if RAT || ROTU
    zPlayerOneLinerData oneLinerData;
#endif
    F32 collisionMasterRadius;

public:
#if ROTU
    zPlayerJump normal_jump;
    zHelperAIJump helper_ai_jump; // GUESSED NAME
#elif INCREDIBLES
    jump normal_jump;
    jump slide_jump;
    jump swing_jump;
#if IN_JUL19
    // GUESSED NAMES
    jump_ledge ledge_up_jump;
    jump_ledge ledge_away_jump;
#endif
#endif
#if RAT || ROTU
    S32 surfaceDamage;
    zHitSource surfaceSource;
    xVec3 surfaceKnockback;
#endif

protected:
    F32 surfAccelWalk;
    F32 surfAccelRun;
    F32 surfDecelIdle;
    F32 surfDecelSkid;
    F32 surfSlickRatio;
    F32 surfSlickTimer;
    F32 surfPeakRatio;
    F32 surfMaxSpeed;
    F32 surfSlipTimer;
#if INCREDIBLES
    xRumble::effect** damageRumbles;
    xRumble::effect** attackRumbles;
#endif
    F32 dust_emit_time;
    F32 dust_time;
    F32 dust_emit_remaining;
    F32 smoke_emit_increment;
    F32 max_smoke_emit_time;
    F32 smoke_emit_timer;
    F32 smoke_emit_remaining;
    F32 smoke_offset;
    FootLockInfo leftFoot;
    FootLockInfo rightFoot;
#if ROTU
    S32 splashType; // GUESSED NAME
#endif

public:
    StepFX stepfx;
#if INCREDIBLES
    zAttackTableEntry* comboEntries;
    zAttackTableInput comboWorkingInput;
    zAttackTableEntry* comboWaitAnimation;
    zAttackTableTransition* comboTransitions;
    zAttackTableTransition* comboWaitTransition;
    xAnimState* comboCurrentState;
    F32 powerToTake;
    S16 incrediPower;
    U16 comboSectionStart;
    U16 comboSectionCount;
    U16 attackTableStateCount;
#if IN_JUL19
    F32 comboRunDelayTimer;
    F32 jumpAttackDelayTimer;
#endif
    zAttackTableState* attackTableStates;
    zAttackTableSection* comboSections[8];
    S32 comboCount;
#endif

private:
    F32 hangTimer;
    F32 last_dt;
#if INCREDIBLES
#if !IN_JUL19
    F32 comboRunDelayTimer;

protected:
    F32 jumpAttackDelayTimer;
#endif
#endif

public:
    HitType currentHitType;
    xVec3 damageVec;
    F32 hitTimer;
    S32 hitJuggleCount;
#if ROTU
    F32 respawnTimer; // GUESSED NAME
#elif IN_JUL19
    // GUESSED NAMES
    xVec3 ledgeIdleTran;
    F32 ledgeUpForward;
    xVec3 ledgeUpTran[120];
    S32 ledgeUpTranCount;
    F32 ledgeTimer;

    struct
    {
        // GUESSED NAMES, except playerToLedge
        F32 characterHeight;
        F32 characterForward;
        xVec3 playerToLedge;
        S32 shimmyDir;
        F32 shimmySpeed;
        xVec3 flipUpStart;
        F32 turnTime;
        F32 flipUpTime;

        // GUESSED NAMES, except delay, grab_position
        F32 delay;
        F32 flipUpForward;
        xVec3 startPos;
        xVec3 grab_position;
        xVec3 landPos;
        F32 startYaw;
        F32 endYaw;
        xVec3 animPos;

        U16 allowedToMove;
        U8 inLedgeAnim;
        U8 landingValid; // GUESSED NAME
        U8 foundValidLedge;
    } ledge;
    F32 ledgeAwayJumpHorizontalSpeed; // GUESSED NAME
    xEnt* ledge_grab_entity;
#endif

private:
    MoveSupressParams move_supress;

public:
    zInteraction* currAction;
#if !IN_JUL19
    F32 walkToActionTimer;
#endif
    F32 autoMoveSpeed;
    AutoMoveMode autoMoveMode;
    F32 autoMoveDist;
    pointer_asset* autoMovePointer;
    xBase* autoMoveSender;
#if INCREDIBLES
    F32 lockTurnTimer;
    xEnt* attackAimTarget;
    F32 extraAttackVel;
#endif
    F32 extraIdleTimer;
#if RAT
    zSpringboard* springboard;
    zNPCBase* interactingNPC;
#elif IN_JUL19
    F32 idleAnimationTimer;
#endif
    F32 walkLerp;
#if RAT || ROTU
    S32 finishingMove;
    zNPC::zNPCCommon* lastHitNPC;

protected:
    U32 powerUpTbl[5];

private:
    U32 expPoints;
    U32 expPointsToUpgrade;
    U32 nukes;
#else
    S16 defaultMaxHitpoints;

private:
#endif
    U8 speed;
#if INCREDIBLES
    static const S32 numTriggeredAnims = 4;
    xAnimState* triggeredAnims[numTriggeredAnims];
    U8 triggeredAnimIndex;
    xBase* triggeredAnimSender;
#endif

public:
#if RAT || ROTU
    U32 upgradeLevel;
#endif
    U32 uCommonPlayerFlags;

private:
    xMat4x3 playerAbsMat;
    xVec3 lastFloorNorm;
    F32 maxVelmag;
    F32 leanLerp;
#if ROTU
    F32 helperAIMoveSpeedNormal[6]; // GUESSED NAME
    F32 helperAIMoveSpeedJump[6]; // GUESSED NAME
    F32 helperAIMoveSpeedSwim[6]; // GUESSED NAME
#endif
    F32 moveSpeedNormal[6];
    F32 moveSpeedJump[6];
#if INCREDIBLES
    F32 moveSpeedCrouch[6];
    F32 moveSpeedCrouchJump[6];
#endif
#if !RAT
    F32 moveSpeedSwim[6];
    F32 moveSpeedSlideStop[6];
    F32 moveSpeedSneak[6];
#endif
    F32 normalTurnFactor;
    F32 attackTurnFactor;
#if INCREDIBLES
    F32 crouchTurnFactor;
#endif
#if !RAT
    F32 swimTurnFactor;
#endif
    F32 airTurnFactor;
    F32 stoppedTurnSpeedUp;
    F32 animWalk[3];
    F32 animRun[3];
#if INCREDIBLES
    F32 animCrouch[3];
#endif
#if !RAT
    F32 animSwim[3];
#endif
#if INCREDIBLES
    U32 landHint;
#endif
#if DEBUG || RELEASE
    xAnimState* lastState;
    xAnimState* stateStack[MAX_STATES];
#endif
    struct
    {
        S16 incrediPower;
    } checkpoint;
    bool shouldTurnToFace;
    bool allowTurnToFaceAbort;
    F32 turnToFaceAngle;
    F32 turnToFaceSpeed;
    F32 lastMag;
    F32 lastAngle;
    F32 moveAcceleration;
    F32 moveDeceleration;
    F32 runTimer;
    F32 minimumRunTime;
    F32 turnInPlaceTimer;
    F32 stickMagnitude;
    F32 stickAngle;
    mutable F32 facingAngle;
    mutable bool facingAngleValid;
    bool useThrowTarget;
    xVec3 throwTarget;
    F32 skidStopDeceleration;
    F32 skidStopDecelTime;
    F32 skidStopLerpTime;
#if RAT || ROTU
    zPlayerConstrainer constrainer;
    bool pushedPlayerLastFrame;
    xVec3 pushedPlayerEnemyPos;
#elif IN_JUL19

protected:
    S32 left_hand_bone_index;
    xEnt* npc_to_grab;
#endif

public:
#if RAT
    zPlayerCarryInfo carry;
#endif

#if RAT || ROTU
    zCommonPlayer();
#endif
    virtual void Init(xEntAsset* asset);
#if RAT || ROTU
    void LoadSetupUpgrades();
    void LoadINIUpgrades(U32* upgrades);
#else
    virtual void SceneSetup();
#endif
    virtual void Reset();
#if RAT || ROTU
    virtual void Exit() { zPlayer::Exit(); }
#else
    void RumbleForDamage(S32 damage);
#endif
#if IN_JUL19
    virtual void AttackHit();
#else
    virtual void AttackHit(bool);
#endif
#if !RAT
    virtual void Update(F32 dt);
#endif
#if INCREDIBLES
    void SurfDamageCheck(F32 dt);
    void Update_UpVector(F32 dt);
    virtual void EndUpdate(F32 dt);
#endif
#if RAT || ROTU
    virtual void Save(xSerial* serial);
    virtual void Load(xSerial* serial);
#if RAT
    virtual void DefaultUpdate(F32 dt);
#else
    virtual void DefaultMove(xScene* s, F32 dt, xEntFrame* frame);
    virtual void DefaultBeginUpdate(F32 dt);
    virtual void DefaultUpdate(F32 dt, bool);
#endif
    void SetModelAlpha(F32 alpha);
    void SetExternalColorControl(bool set);
    void ResetFade();
    void StartFadeIn();
#if ROTU
    void StartFadeInFromCurrentOpacity();
    void StartFadeOut();
#endif
    void UpdateFade(F32 dt);
#if ROTU
    void UpdateWalkOn(F32 dt);
    void ResetWalkOn();
    static void WalkOnEnable(bool);
    virtual void EndUpdate(F32 dt);
#endif
    virtual void DefaultEndUpdate(F32 dt);
#if RAT
    void UpdateGrabObject(F32 dt);
    void RemoveCarriedObject();
#else
    virtual void PlayGetHitSound() {}
#endif
#endif
    virtual void Render();
    virtual void RenderCustomUI();
    virtual void PostRenderCleanup();
#if RAT
    virtual bool DefaultCollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos);
#else
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
#endif
#if ROTU
    virtual bool CollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos);
#endif
#if RAT || ROTU
    void HandleControl(F32 dt);
    void HandleMovement(xScene*, F32 dt, xEntFrame* frame);
#if RAT
    void HandleCustomWidgetCollisions(xScene*, F32);
    void DoCollision(F32 dt);
    virtual void DefaultMove(xScene* s, F32 dt, xEntFrame* frame);
#else
    void ClearCurrentAction();
#endif
#endif
    bool GotoInteraction(zInteraction* action, pointer_asset* pointer);
#if !IN_JUL19
    void StopInteraction(zInteraction* action);
#endif
#if INCREDIBLES
    void FindAttackAimTarget();
#endif
    virtual void HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
#if INCREDIBLES
    virtual void StoreCheckPoint();
    virtual void LoadCheckPoint();
#if IN_JUL19
    virtual void SetTakeDamage(bool takeDamage);
#else
    virtual F32 get_invincibility_time();
#endif
    virtual S16 GetCurrentIncrediPower() const { return incrediPower; }
    virtual S16 GetMaximumIncrediPower() const { return 100; }
#endif
    virtual S32 EnvCollision(xSweptSphere* sphere, xEnv*);
#if RAT || ROTU
    void DamagedFX(zHitSource source, const xVec3& hitLocation);
    virtual void EnemyKilled(zNPC::zNPCCommon* npc);
#endif
    virtual bool Damage(const zCombatDamageInfo& damageInfo);
#if IN_JUL19
    virtual bool CanTakeDamage() const;
#elif INCREDIBLES
    virtual bool CanTakeDamage() const { return globals.player.g.TakeDamage != 0; }
#else
    virtual bool CanTakeDamage() const { return globals.settings.TakeDamage != 0; }
#endif
    bool IsBadlyHurt() const { return GetCombat()->currentHitPoints <= GetCombat()->maximumHitPoints / 4; }
#if RAT || ROTU
    virtual bool IsDead() const;
    F32 GetHealthPercentage();
#endif
#if IN_JUL19
    virtual bool GiveHealth(S32 hitPoints);
#else
    virtual void GiveHealth(S32 hitPoints, bool from_pickup);
#endif
    virtual void ResetHealth();
#if RAT
    virtual bool IsFloorColliding() const;
    virtual const xVec3* GetFloorPosition() const;
    virtual F32 PredictY(F32 time) const;
    virtual bool IsJumping() const;
#endif
    virtual bool NeedsHealth() const;
#if INCREDIBLES
    virtual bool NeedsIncrediPower() const;
    F32 GetCurrentCharge();
    virtual void GiveIncrediPower(S16 amount, bool from_pickup);
    virtual void TakeIncrediPower(F32 points) { powerToTake -= points; }
#endif
    virtual bool IsVisible() const { return true; }
    virtual void BreakGrab() {}
#if IN_JUL19
    virtual xEnt* Carrying() { return NULL; }
#endif
#if INCREDIBLES
    virtual zTurret* GetTurret() const { return turret; }
#endif
#if ROTU
    virtual bool DefaultCollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos);
    virtual void InitActions() = 0;
#endif
    S32 GetSpeed() const { return speed; }
    void SetSpeed(S32 s) { speed = s; }
    void DisableGravity(bool gravityDisabled) { if (gravityDisabled) Set_gravityDisabled(); else Clear_gravityDisabled(); }
#if RAT
    virtual void BeforeAnimMatrices(xAnimPlay*, xQuat*, xVec3*, S32) {}
    virtual void LoadUpgrades();
#endif
    virtual void ParseIni();
    bool IsSneaking() const;
    U32 MoveInfo() const;
#if DEBUG || RELEASE
    static void ReloadUpgradesCB(const tweak_info& info);
    virtual void SetupTweaks();
#endif
#if ROTU
    virtual bool IsDoingNuke() const;
#endif
    void Update_Motion(F32 dt);
#if RAT || ROTU
    void BoundUpdateBottomSphere(F32 radius);
    xVec3 GetBoundOffset();
    void BoundUpdateMidSphere(U32 chestBone, F32 radius);
    virtual void BoundUpdate(xVec3* _pos);
#else
    bool AdjustIncredimeter(F32 dt);
    void Update_Combo(F32 dt);
    void Update_CriticalCollisionCheck(F32 dt);
#endif
    void Update_CommonTimers(F32);
    void EGenUpdate(F32);
    virtual void BeginUpdate(F32 dt);
#if RAT
    virtual void DefaultBeginUpdate(F32 dt);
#endif
    void Update_Camera(F32);
#if INCREDIBLES
    void Update_TurretState(F32 dt);
#endif
    virtual xVec3 get_target();
#if IN_JUL19
    void Update_MiscDamage(F32 dt);
#endif
    void ApplyAnimPhysics(F32);
#if RAT || ROTU
    void InitCombat(zCombatAttack* attackTableStates, U16 attackTableStateCount);
#else
    void RemoveEntryADEFs(zAttackTableEntry* entry, zAttackTableEntry* entryTable, xAnimState* fromState);
    void RemoveSectionADEFs(zAttackTableSection* section, zAttackTableEntry* entryTable);
    void Init_AttackTable();
    void Init_Combat();
#endif
#if DEBUG || RELEASE
    void DrawBounds() const;
#endif
    void Update_Velocity(F32 dt);
    virtual bool StayOnGround();
    virtual void RegisterCollision(const SphereCollisionResults& sceneCollide);
    void Update_FlyCheatMode(F32);
    F32 GetFacingAngle() const;
    F32 GetAngleCameraSpace(F32 angle);
#if RAT || ROTU
    bool OnLedge() { return ledge.state != LedgeState_None; }
#else
    F32 GetStickCameraAngle() const { return lastAngle; }
    F32 GetStickMagnitude() const { return stickMagnitude; }
#endif
    F32 LerpTableEval(F32 phase, const F32* lerpTable, S32 numLerp);
    void HandleArrive(xBase* sender);
#if INCREDIBLES
    virtual xEnt* get_floor_entity();
#endif
    F32 CalcMag(F32 mag, F32* speeds); // UNUSED
    bool AutoDampenControls(F32* angle, F32* mag, F32);
#if INCREDIBLES
    bool DampenControls(F32* angle, F32* mag, F32 x, F32 y, F32);
#endif
    void InitMoveSupression(U32 num_segments);
    void InitMoveSupression(U32 point_num, F32 time, F32 value);
    void Update_MoveSupression(F32 dt);
    F32 ProcessMovementSupression(F32 unsupressed_magnitude);
    void LeanUpdate(F32 diffAngle, F32 dt);
    xVec3* GetPosVec(xBase* target); // UNUSED
    virtual bool DoCriticalCollisionCheck() const;
#if !RAT
    virtual const char* GetComboSection(S32 section) const;
#endif
    virtual xHierarchyBoundInitData* GetHierarchyBoundInitData() const { return NULL; }
    virtual F32 GetHierarchyMasterRadius() const { return 0.0f; }
#if INCREDIBLES
    bool TryDispatchAttack(zAttackTableInput input);
    void RunAttack(zAttackTableEntry* entry, const zAttackTableTransition* transitionInfo);
    U16 GetAttackFlags() const;
#endif
    void EmitDust() { dust_time = dust_emit_time; }
    F32 GetSurfSlickRatio() { return surfSlickRatio; }
    xMat4x3* GetAbsMat() { return &playerAbsMat; }
    F32 GetLastDT() const { return last_dt; }
    virtual void AbsControl(F32 x, F32 z, F32 dt);
#if INCREDIBLES
    virtual S32 SwingUpdate(F32, F32, F32);
#endif
#if ROTU
    void ResetHelperAISpeeds();
    void TweakHelperAISpeeds();
#endif
    bool IsEnemyNear() const { return Get_nearEnemy(); }
    void Init_Ledge();
    bool LedgeMove(F32 dt);
    void Update_Ledge(F32 dt);
    bool Update_LedgeHandleDetect(xNearFloorPoly& nfpoly, xVec3& centerPos, xVec3&);
#if IN_JUL19
    void LedgeTestEnemyAboveNone();
    void LedgeTestEnemyAbove(xEnt* enemy);
    void Update_LedgeTestEnemyAbove(F32 dt);
    bool LedgeTestLandingPosition(F32 dt);
    void Update_LedgeFlipUp(F32 dt);
    void LedgeMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone);
    void LedgeJumpMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone);
    void LedgeGrabMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone);
    void LedgeDownMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone);
    void LedgeUpMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone);
    U32 LedgeUpCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeJumpAwayCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeDownCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeThrowCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeThrowGrabCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeDownCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeJumpUpCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeJumpAwayCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeThrowCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeThrowDoneCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeGrabUpCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeLeftCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeLeftDoneCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeRightCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeRightDoneCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeJumpUpCheck(xAnimTransition* tran, xAnimSingle* anim);

    static void anLedgeMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone) { ((zCommonPlayer*)play->Object)->LedgeMatrixManipulator(play, quat, tran, bone); }
    static void anLedgeJumpMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone) { ((zCommonPlayer*)play->Object)->LedgeJumpMatrixManipulator(play, quat, tran, bone); }
    static void anLedgeGrabMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone) { ((zCommonPlayer*)play->Object)->LedgeGrabMatrixManipulator(play, quat, tran, bone); }
    static void anLedgeDownMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone) { ((zCommonPlayer*)play->Object)->LedgeDownMatrixManipulator(play, quat, tran, bone); }
    static void anLedgeUpMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone) { ((zCommonPlayer*)play->Object)->LedgeUpMatrixManipulator(play, quat, tran, bone); }
    ANIM_CALLBACK(zCommonPlayer, LedgeUpCheck)
    ANIM_CALLBACK(zCommonPlayer, LedgeJumpAwayCheck)
    ANIM_CALLBACK(zCommonPlayer, LedgeDownCheck)
    ANIM_CALLBACK(zCommonPlayer, LedgeThrowCheck)
    ANIM_CALLBACK(zCommonPlayer, LedgeThrowGrabCheck)
    ANIM_CALLBACK(zCommonPlayer, LedgeDownCB)
    ANIM_CALLBACK(zCommonPlayer, LedgeJumpUpCB)
    ANIM_CALLBACK(zCommonPlayer, LedgeJumpAwayCB)
    ANIM_CALLBACK(zCommonPlayer, LedgeThrowCB)
    ANIM_CALLBACK(zCommonPlayer, LedgeThrowDoneCB)
    ANIM_CALLBACK(zCommonPlayer, LedgeGrabUpCB)
    ANIM_CALLBACK(zCommonPlayer, LedgeLeftCheck)
    ANIM_CALLBACK(zCommonPlayer, LedgeLeftDoneCheck)
    ANIM_CALLBACK(zCommonPlayer, LedgeRightCheck)
    ANIM_CALLBACK(zCommonPlayer, LedgeRightDoneCheck)
    ANIM_CALLBACK(zCommonPlayer, LedgeJumpUpCheck)

    void LedgeThrowHandPos(xVec3& pos);
    xEnt* GetLedgeThrownNPC() { return npc_to_grab; }
    void NPCLedgeThrown() { npc_to_grab = NULL; }
    U32 LedgeGrabCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeGrabCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeFinishCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeJumpAwayDoneCB(xAnimTransition* tran, xAnimSingle* anim);
#endif
#if RAT || ROTU
    virtual void Rumble(U32 rumbleType);
    virtual void SetupRumbles();
    void ResetInvincibilityTimer();
    void SetInvincibilityTimerRespawn(); // UNUSED
#if ROTU
    void ResetRespawnTimer();
#endif
#endif
#if !RAT
    void Update_Control();
#endif
    virtual void HandleFootstepCustom(zSurfAssetIN*) {}
#if INCREDIBLES
    virtual bool AcceptInput(zAttackTableInput) { return true; }
#if IN_JUL19
    void RunAttackFinish(zAttackTableEntry* entry);
#else
    virtual void RunAttackFinish(zAttackTableEntry* entry);
#endif
#else
    virtual void SavedFriend();
#endif
    virtual void AddStates(xAnimTable* table);
    virtual void AddTransitions(xAnimTable* table);
    void SetTurnToFace(F32 angle, F32 speed, bool allowAbort)
    {
        shouldTurnToFace = true;
        turnToFaceAngle = angle;
        turnToFaceSpeed = speed;
        allowTurnToFaceAbort = allowAbort;
    }
    void SetTurnToFace(const xVec3& vector, F32 speed, bool allowAbort); // UNUSED
    bool GetTurnToFace() const; // UNUSED
#if ROTU
    virtual void SetJump(zJump* new_jump);
#elif INCREDIBLES
    virtual void SetJump(jump* new_jump);
#endif
#if IN_JUL19
    virtual void SetEnemyIsNear(bool isNear);
#else
    virtual bool IsInteractioning() { return currAction != NULL; }
#endif
    virtual bool AllowInteraction(zInteraction*) { return true; }
#if RAT || ROTU
    zCommonPlayerUpgradeLevel GetUpgradeLevel(zCommonPlayerUpgradeType forThisType);
    virtual void SetUpgrade(zCommonPlayerUpgradeType forThisType, zCommonPlayerUpgradeLevel level);
#if ROTU
    virtual void LoadUpgrades();
#endif
    virtual void UpdateAttackFX(F32 dt) = 0;
    void InitAttackFX(AttackFX* list, U32 len);
    void MoveJaw(xJawSpeaker speaker, xVec3* jawTranslation, xQuat* jawQuat);
#if RAT
    F32 GetNoiseLevel();
    static F32 GetCarrySphereCorrection();
#else
    bool IsDefinitelyOnScreen() const;
    bool TeleportFadeInOnScreen(const zPlayer* other, zMeshPosition& meshPos, xVec3& pos) const;
#endif
    zCommonPlayer* GetOtherPlayer() const;
#endif
    xModelInstance* GetAtomic(S32 atomic);
#if ROTU
    bool TeleportNearOtherPlayer();
    void UpdatePosToValid();
    bool TeleportSlightlyOffScreen();
    bool TeleportSlightlyOffScreen(const zPlayer* other, zMeshPosition& meshPos, xVec3& pos) const;
    bool TeleportNextToOtherPlayer(const zCommonPlayer* other, zMeshPosition& meshPos, xVec3& pos) const;
    bool TeleportAtOtherPlayer(const zCommonPlayer* other, zMeshPosition& meshPos, xVec3& pos) const;
#endif
    void GetBonePos(xVec3* result, S32 index, const xVec3* offset, xMat4x3* matArray);
    void GetBoneDir(xVec3* result, S32 index, const xVec3* dir, xMat4x3* matArray);
    void GetBoneMat(xMat4x3* result, S32 index, xMat4x3* matArray);
#if INCREDIBLES
    bool IsStaticCarry(xEnt* carried);
#endif
    void setThrowTarget(const xVec3* target)
    {
        useThrowTarget = target != NULL;
        if (useThrowTarget) {
            throwTarget = *target;
        }
    }
#if ROTU
    virtual S32 IsPunching();
    virtual S32 IsIdle();
    virtual S32 IsFalling();
#endif

#if INCREDIBLES
    U32 LandCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 HitFrontCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 HitBackCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LaunchFrontCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LaunchBackCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 HitEitherFrontCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 HitEitherBackCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 HitAnyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 JumpFallCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 HitRunCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 HitDoneCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 HitLandCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 HitCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 DeathCheck(xAnimTransition* tran, xAnimSingle* anim);
#if !IN_JUL19
    U32 InfiniteFallDeathCheck(xAnimTransition* tran, xAnimSingle* anim);
#endif
    U32 DeathCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ControlOffCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 TriggeredAnimCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 TriggeredAnimDoneCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 TurretStartCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 TurretEndCheck(xAnimTransition* tran, xAnimSingle* anim);
    void IdleBeforeHandler12(xAnimPlay* play, xAnimState* state);
    void IdleBeforeHandler3(xAnimPlay* play, xAnimState* state);
    void IdleBeforeHandler4(xAnimPlay* play, xAnimState* state);
    void IdleBeforeHandler(xAnimPlay* play, xAnimState* state, xAnimFile** extras, U32 extraCount);
    U32 IdleAnyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 IdleNormalCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 IdleEnemyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 IdleNormalStopCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 IdleEnemyStopCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 IdleCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 IdleStopCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 InactiveCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 InactiveCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 MoveAnyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 WalkAnyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 WalkNormalCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 WalkEnemyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 RunAnyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 RunNormalCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 RunEnemyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 SlipCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 AnyMoveCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 AnyStopCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 JumpCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 JumpCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LandWalkCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LandRunCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LandDeadCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LandCheck(xAnimTransition* tran, xAnimSingle* anim);
    void LandBeforeEnter(xAnimPlay* play, xAnimState* state);
    U32 FallCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 JumpSpringCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 AttackTableCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 AttackTableCB(xAnimTransition* tran, xAnimSingle* anim);

    ANIM_CALLBACK(zCommonPlayer, AttackTableCB)
    ANIM_CALLBACK(zCommonPlayer, AttackTableCheck)
    ANIM_CALLBACK(zCommonPlayer, HitLandCB)
    ANIM_CALLBACK(zCommonPlayer, LandDeadCheck)
    ANIM_CALLBACK(zCommonPlayer, HitEitherBackCheck)
    ANIM_CALLBACK(zCommonPlayer, HitEitherFrontCheck)
    ANIM_CALLBACK(zCommonPlayer, LaunchBackCheck)
    ANIM_CALLBACK(zCommonPlayer, LaunchFrontCheck)
#if !IN_JUL19
    ANIM_CALLBACK(zCommonPlayer, InfiniteFallDeathCheck)
#endif
    ANIM_CALLBACK(zCommonPlayer, DeathCB)
    ANIM_CALLBACK(zCommonPlayer, DeathCheck)
    ANIM_CALLBACK(zCommonPlayer, HitBackCheck)
    ANIM_CALLBACK(zCommonPlayer, HitFrontCheck)
    ANIM_CALLBACK(zCommonPlayer, HitCB)
    ANIM_CALLBACK(zCommonPlayer, FallCheck)
    ANIM_CALLBACK(zCommonPlayer, LandCheck)
    ANIM_CALLBACK(zCommonPlayer, LandRunCheck)
    ANIM_CALLBACK(zCommonPlayer, LandCB)
    ANIM_CALLBACK(zCommonPlayer, LandWalkCheck)
    ANIM_CALLBACK(zCommonPlayer, ControlOffCheck)
    ANIM_CALLBACK(zCommonPlayer, JumpCB)
    ANIM_CALLBACK(zCommonPlayer, JumpCheck)
    ANIM_BEFORE_ENTER(zCommonPlayer, LandBeforeEnter)
    ANIM_BEFORE_ENTER(zCommonPlayer, IdleBeforeHandler4)
    ANIM_BEFORE_ENTER(zCommonPlayer, IdleBeforeHandler3)
    ANIM_BEFORE_ENTER(zCommonPlayer, IdleBeforeHandler12)
    ANIM_CALLBACK(zCommonPlayer, TurretEndCheck)
    ANIM_CALLBACK(zCommonPlayer, TurretStartCheck)
    ANIM_CALLBACK(zCommonPlayer, TriggeredAnimDoneCB)
    ANIM_CALLBACK(zCommonPlayer, TriggeredAnimCheck)
    ANIM_CALLBACK(zCommonPlayer, RunEnemyCheck)
    ANIM_CALLBACK(zCommonPlayer, RunNormalCheck)
    ANIM_CALLBACK(zCommonPlayer, SlipCheck)
    ANIM_CALLBACK(zCommonPlayer, WalkEnemyCheck)
    ANIM_CALLBACK(zCommonPlayer, WalkNormalCheck)
    ANIM_CALLBACK(zCommonPlayer, IdleEnemyStopCheck)
    ANIM_CALLBACK(zCommonPlayer, IdleStopCB)
    ANIM_CALLBACK(zCommonPlayer, IdleNormalStopCheck)
    ANIM_CALLBACK(zCommonPlayer, IdleEnemyCheck)
    ANIM_CALLBACK(zCommonPlayer, IdleCB)
    ANIM_CALLBACK(zCommonPlayer, IdleNormalCheck)
    ANIM_CALLBACK(zCommonPlayer, InactiveCB)
    ANIM_CALLBACK(zCommonPlayer, InactiveCheck)
    ANIM_CALLBACK(zCommonPlayer, HitAnyCheck)
    ANIM_CALLBACK(zCommonPlayer, HitRunCheck)
#if IN_JUL19
    ANIM_CALLBACK(zCommonPlayer, LedgeGrabCheck)
    ANIM_CALLBACK(zCommonPlayer, LedgeGrabCB)
    ANIM_CALLBACK(zCommonPlayer, LedgeFinishCB)
    ANIM_CALLBACK(zCommonPlayer, LedgeJumpAwayDoneCB)
#endif
    ANIM_CALLBACK(zCommonPlayer, IdleAnyCheck)
    ANIM_CALLBACK(zCommonPlayer, MoveAnyCheck)
    ANIM_CALLBACK(zCommonPlayer, JumpFallCheck)
    ANIM_CALLBACK(zCommonPlayer, HitDoneCheck)
    ANIM_CALLBACK(zCommonPlayer, AnyStopCheck)
    ANIM_CALLBACK(zCommonPlayer, AnyMoveCheck)
    ANIM_CALLBACK(zCommonPlayer, JumpSpringCheck)
#endif

    void Set_upCloseAndPersonal() { uCommonPlayerFlags |= (1 << 0); }
    void Set_turning() { uCommonPlayerFlags |= (1 << 1); }
    void Set_stopping() { uCommonPlayerFlags |= (1 << 4); }
#if INCREDIBLES
    void Set_comboFirst() { uCommonPlayerFlags |= (1 << 3); }
    void Set_stopAiming() { uCommonPlayerFlags |= (1 << 5); }
#if !IN_JUL19
    void Set_buttonHolding() { uCommonPlayerFlags |= (1 << 6); }
    void Set_chargeStarted() { uCommonPlayerFlags |= (1 << 7); }
#endif
    void Set_usingPower() { uCommonPlayerFlags |= (1 << 8); }
#if IN_JUL19
    void Set_upCloseAndPersonal(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 0)) : (uCommonPlayerFlags &= ~(1 << 0)); }
    void Set_turning(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 1)) : (uCommonPlayerFlags &= ~(1 << 1)); }
    void Set_nearEnemy(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 2)) : (uCommonPlayerFlags &= ~(1 << 2)); }
    void Set_nearEnemyPrevious(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 3)) : (uCommonPlayerFlags &= ~(1 << 3)); }
    void Set_comboDispatched(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 4)) : (uCommonPlayerFlags &= ~(1 << 4)); }
    void Set_comboFirst(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 5)) : (uCommonPlayerFlags &= ~(1 << 5)); }
    void Set_stopping(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 6)) : (uCommonPlayerFlags &= ~(1 << 6)); }
    void Set_stopAiming(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 7)) : (uCommonPlayerFlags &= ~(1 << 7)); }
    void Set_buttonHolding(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 8)) : (uCommonPlayerFlags &= ~(1 << 8)); }
    void Set_chargeStarted(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 9)) : (uCommonPlayerFlags &= ~(1 << 9)); }
    void Set_usingPower(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 10)) : (uCommonPlayerFlags &= ~(1 << 10)); }
    void Set_turretTime(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 11)) : (uCommonPlayerFlags &= ~(1 << 11)); }
    void Set_needStandUpSpeed(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 12)) : (uCommonPlayerFlags &= ~(1 << 12)); }
#else
    void Set_turretTime() { uCommonPlayerFlags |= (1 << 9); }
#endif
    void Set_needStandUpSpeed() { uCommonPlayerFlags |= (1 << 10); }
#if !IN_JUL19
    void Set_ForceDeltaPos() { uCommonPlayerFlags |= (1 << 11); }
#endif
#endif
    void Set_FadeIn() { uCommonPlayerFlags |= (1 << 12); }
#if RAT
    void Set_Invincibility() { uCommonPlayerFlags |= (1 << 13); }
    void Set_UseMidSphere() { uCommonPlayerFlags |= (1 << 14); }
    void Set_Hidden() { uCommonPlayerFlags |= (1 << 15); }
#else
    void Set_FadeOut() { uCommonPlayerFlags |= (1 << 13); }
    void Set_Invincibility() { uCommonPlayerFlags |= (1 << 14); }
#endif

#if INCREDIBLES
    void Clear_upCloseAndPersonal() { uCommonPlayerFlags &= ~(1 << 0); }
#endif
    void Clear_turning() { uCommonPlayerFlags &= ~(1 << 1); }
#if INCREDIBLES
    void Clear_comboDispatched() { uCommonPlayerFlags &= ~(1 << 2); }
    void Clear_comboFirst() { uCommonPlayerFlags &= ~(1 << 3); }
#endif
    void Clear_stopping() { uCommonPlayerFlags &= ~(1 << 4); }
    void Clear_stopAiming() { uCommonPlayerFlags &= ~(1 << 5); }
#if INCREDIBLES
    void Clear_buttonHolding() { uCommonPlayerFlags &= ~(1 << 6); }
    void Clear_chargeStarted() { uCommonPlayerFlags &= ~(1 << 7); }
    void Clear_usingPower() { uCommonPlayerFlags &= ~(1 << 8); }
#if !IN_JUL19
    void Clear_turretTime() { uCommonPlayerFlags &= ~(1 << 9); }
#endif
    void Clear_needStandUpSpeed() { uCommonPlayerFlags &= ~(1 << 10); }
#endif
#if !IN_JUL19
    void Clear_ForceDeltaPos() { uCommonPlayerFlags &= ~(1 << 11); }
#endif
    void Clear_FadeIn() { uCommonPlayerFlags &= ~(1 << 12); }
#if RAT
    void Clear_Invincibility() { uCommonPlayerFlags &= ~(1 << 13); }
    void Clear_UseMidSphere() { uCommonPlayerFlags &= ~(1 << 14); }
    void Clear_Hidden() { uCommonPlayerFlags &= ~(1 << 15); }
#else
    void Clear_FadeOut() { uCommonPlayerFlags &= ~(1 << 13); }
    void Clear_Invincibility() { uCommonPlayerFlags &= ~(1 << 14); }
#endif

#if INCREDIBLES
    bool Get_upCloseAndPersonal() const { return (uCommonPlayerFlags >> 0) & 0x1; }
#endif
    bool Get_turning() const { return (uCommonPlayerFlags >> 1) & 0x1; }
#if IN_JUL19
    bool Get_nearEnemy() const { return (uCommonPlayerFlags >> 2) & 0x1; }
    bool Get_nearEnemyPrevious() const { return (uCommonPlayerFlags >> 3) & 0x1; }
    bool Get_comboFirst() const { return (uCommonPlayerFlags >> 5) & 0x1; }
    bool Get_stopping() const { return (uCommonPlayerFlags >> 6) & 0x1; }
    bool Get_stopAiming() const { return (uCommonPlayerFlags >> 7) & 0x1; }
    bool Get_buttonHolding() const { return (uCommonPlayerFlags >> 8) & 0x1; }
    bool Get_chargeStarted() const { return (uCommonPlayerFlags >> 9) & 0x1; }
    bool Get_usingPower() const { return (uCommonPlayerFlags >> 10) & 0x1; }
    bool Get_turretTime() const { return (uCommonPlayerFlags >> 11) & 0x1; }
    bool Get_needStandUpSpeed() const { return (uCommonPlayerFlags >> 12) & 0x1; }
#else
#if INCREDIBLES
    bool Get_comboFirst() const { return (uCommonPlayerFlags >> 3) & 0x1; }
#endif
    bool Get_stopping() const { return (uCommonPlayerFlags >> 4) & 0x1; }
#if INCREDIBLES
    bool Get_stopAiming() const { return (uCommonPlayerFlags >> 5) & 0x1; }
    bool Get_buttonHolding() const { return (uCommonPlayerFlags >> 6) & 0x1; }
    bool Get_chargeStarted() const { return (uCommonPlayerFlags >> 7) & 0x1; }
#endif
    bool Get_usingPower() const { return (uCommonPlayerFlags >> 8) & 0x1; }
    bool Get_turretTime() const { return (uCommonPlayerFlags >> 9) & 0x1; }
#if INCREDIBLES
    bool Get_needStandUpSpeed() const { return (uCommonPlayerFlags >> 10) & 0x1; }
#endif
    bool Get_ForceDeltaPos() const { return (uCommonPlayerFlags >> 11) & 0x1; }
#endif
    bool Get_FadeIn() const { return (uCommonPlayerFlags >> 12) & 0x1; }
#if RAT
    bool Get_Invincibility() const { return (uCommonPlayerFlags >> 13) & 0x1; }
    bool Get_UseMidSphere() const { return (uCommonPlayerFlags >> 14) & 0x1; }
    bool Get_Hidden() const { return (uCommonPlayerFlags >> 15) & 0x1; }
#else
    bool Get_FadeOut() const { return (uCommonPlayerFlags >> 13) & 0x1; }
    bool Get_Invincibility() const { return (uCommonPlayerFlags >> 14) & 0x1; }
#endif

    F32 GetRunTimer() { return runTimer; }
    F32 GetMinimumRunTime() { return minimumRunTime; }

#if RAT || ROTU
    U32 GetExperiencePoints() { return expPoints; }
    void ClearExperiencePoints() { expPoints = 0; }
    U32 GetExperiencePointsToUpgrade();
    void SetExperiencePointsToUpgrade(U32 points) { expPointsToUpgrade = points; }
    void GiveExperiencePoints(U32 points);
    S32 TakeExperiencePoints(U32 points); // UNUSED
    S32 GetAvailableUpgradePoints();
    U32 GetNukes() { return nukes; }
    U32 GetNukeCapacity() { return powerUpTbl[ezCommonPlayerUpgradeType_NukeCnt] + 1; }
    void GiveNuke(U32 num);
    S32 TakeNuke(U32 num);
    void ClearNukes() { nukes = 0; }
#endif
};

#if RAT
inline void zCommonPlayer::zPlayerCarryInfo::Reset()
{
    grabbed = NULL;
    animCode = 0;
    grabTarget = 0;
    destroyed = false;
}
#endif

extern F32 CENTER_OF_MASS_HEIGHT;
#if IN_JUL19
extern bool gInfinitePower;
#endif

#if DEBUG
void wp_add(const xVec3& pt); // UNUSED
void wp_check(const xVec3& pt, F32 radius); // UNUSED
#endif

#endif
#line 1263
