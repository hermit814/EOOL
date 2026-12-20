#ifndef ZINTERACTION_H
#define ZINTERACTION_H

#include "xBase.h"
#include "xCollide.h"
#include "xMath3.h"
#include "zInteractionAsset.h"
#include "zOtherAsset.h"
#if ROTU || ALLGAMES_SUPPORT
#include "zFrozoneIce.h"
#endif

struct xAnimSingle;
struct xAnimTable;
struct xAnimTransition;
struct xEnt;
struct xLight;
struct zCommonPlayer;
struct zEntTrigger;
struct zProgressScript;
struct zScene;
#if ROTU || ALLGAMES_SUPPORT
class xNurbs;
#endif

enum zInteractionType
{
#if RAT
    eInteractionTypeSwitchLever,
    eInteractionTypeLaunch,
    eInteractionTypeLookoutPoint,
    eInteractionTypeDistractionPoint,
#if ALLGAMES_SUPPORT
    eInteractionTypeLift, // ADDED (evilengine, --allgames): Rise of the Underminer's (zLift, zIceBridge: not ported yet)
    eInteractionTypeIceBridge,
#endif
#elif ROTU
#line 34
    // GUESSED NAMES, except eInteractionTypeCount
    eInteractionTypeLift,
    eInteractionTypeIceBridge,
    eInteractionTypeSwitchLever,
#else
    eInteractionTypeTurn,
    eInteractionTypeLaunch,
    eInteractionTypeLift,
#endif
#line 43
    eInteractionTypeCount
};

#if RAT || ROTU
class zInteraction : public xBase
{
protected:
#if RAT
    zCommonPlayer* interactingPlayer;
    zInteractionAsset* asset;
    zInteractionType type;
    xEnt* object;
#else
    xEnt* object;
    zEntTrigger* trigger;
    zCommonPlayer* interactingPlayer;
    zInteractionType type;
    zInteractionAsset* asset;
    F32 logoAlpha;
#endif
    bool activated;
    bool available;

public:
    zInteraction(zInteractionAsset* theAsset);
    void Reset();
#if ROTU
    bool CheckTrigger(zCommonPlayer* player);
    bool StartInteracting(zCommonPlayer* player);
    void DisplayHud(zCommonPlayer* player);
    void Update(F32 dt);
    void RenderIcon();
#endif

    virtual void Start(zCommonPlayer* player) { interactingPlayer = player; }
    virtual void Stop();
    virtual void Ready() {}
    zInteractionType GetType() const { return type; }
    xEnt* GetObject() { return object; }
#if RAT
    bool IsInteractionable() const { return activated && available; }
#endif
};
#else
struct zInteraction : xBase
{
    xEnt* object;
    xMat4x3 playerMat;
    zInteractionType type;
};

enum zTurnState
{
    eTurnStateReleased,
    eTurnStateIdle,
    eTurnStateTurnLeft,
    eTurnStateTurnRight,
    eTurnStateCount,
    eTurnStateForceSize = FORCEENUMSIZEINT
};

struct zTurn : zInteraction
{
    zTurnAsset* turnAsset;
    zTurnState turnState;
    zProgressScript* forward;
    zProgressScript* backward;
    F32 currIncrement;
    F32 initObjYaw;
    F32 playerYaw;
    U32 runFlags;
};
#endif

#if ROTU
#define zTriggerInteraction zInteraction // ALIAS (evilengine)
#endif

#if RAT
class zTriggerInteraction : public zInteraction
{
public:
    zTriggerInteraction(zTriggerInteractionAsset* theAsset);
#if ALLGAMES_SUPPORT
    // ADDED (evilengine, --allgames): for Rise of the Underminer's interactions, whose assets have its layout
    zTriggerInteraction(zInteractionAsset* theAsset, zEntTrigger* theTrigger) : zInteraction(theAsset)
    {
        trigger = theTrigger;
        logoAlpha = 0.0f;
    }
#endif
#line 126
    void Reset();
    void Update(F32 dt); // UNUSED
    void Render();
    bool CheckTrigger(zCommonPlayer* player);
    bool StartInteracting(zCommonPlayer* player);

protected:
    F32 logoAlpha;
    zEntTrigger* trigger;
};
#else
enum zLiftState
{
    eLiftStateIdle,
    eLiftStateStruggle,
    eLiftStateDrop,
    eLiftStateToss,
    eLiftStateCount,
    eLiftStateForceSize = FORCEENUMSIZEINT
};

struct zLiftTranslate
{
    F32 origHeight;
};

struct zLiftRotate
{
    xVec3 rotVec;
    xMat3x3 origMat;
    F32 currAngle;
};

struct zLiftInfo
{
    union
    {
        zLiftTranslate lift;
        zLiftRotate tilt;
    };
};

// zLift::runFlags
#define k_ZLIFT_COMPLETED 0x1 // GUESSED NAME

#if ROTU
class zLift : public zInteraction
{
public:
    static void SceneInit(zScene* zsc);
    static void SceneReset(zScene* zsc);
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                        U32 toParamWidgetID);

    zLift(zLiftAsset* theAsset);
    void ResetLift();
    void ResetTilt();
    void Reset();
    virtual void Start(zCommonPlayer* player);
    virtual void Stop();
    void Completed();
    virtual void Ready();
    void EvaluateContact();
    void Update(F32 dt);
    void MoveLift();
    void CalcTilt();
    void MoveTilt();
    void EventCB(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

    zLiftAsset* GetAsset() { return (zLiftAsset*)asset; }
    zLiftState GetState() const { return liftState; }

protected:
    zLiftState liftState;
    zProgressScript* forward;
    pointer_asset* stand;
    F32 speed;
    xVec3 contactOffset;
    xVec3 contactPoint;
    zLiftInfo info;
    U32 runFlags;
};

// GUESSED NAMES
enum zIceBridgeState
{
    eIceBridgeStateIdle,
    eIceBridgeStateBuild
};

class zIceBridge : public zInteraction
{
public:
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                        U32 toParamWidgetID);
    static void SceneReset(zScene* zsc);

    zIceBridge(zIceBridgeAsset* theAsset);
    virtual void Start(zCommonPlayer* player);
    virtual void Stop();
    void Completed();
    void Update(F32 dt);
    void PostUpdate(F32 dt);
    virtual void Ready();
    void EventCB(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

    zIceBridgeAsset* GetAsset() { return (zIceBridgeAsset*)asset; }
    zIceBridgeState GetState() { return bridgeState; }
    xVec3 GetCurrentPos() { return endPos; }

protected:
    // GUESSED NAMES
    zIceBridgeState bridgeState;
    xNurbs* path;
    pointer_asset* stand;
    F32 time;
    zFrozoneIceConfig config;
    xVec3 endPos;
    bool collisionPending;
};
#else
struct zLift : zInteraction
{
    zLiftAsset* liftAsset;
    zLiftState liftState;
    zProgressScript* forward;
    zProgressScript* backward;
    pointer_asset* stand;
    F32 buttonTimer;
    F32 speed;
    xVec3 contactOffset;
    xVec3 contactPoint;
    zLiftInfo info;
    U32 runFlags;
};
#endif
#endif
#line 265

#if RAT && ALLGAMES_SUPPORT
// ADDED (evilengine, --allgames): Rise of the Underminer's lifts (Mr. Incredible) and ice bridges (Frozone)
// (docs/allgames.md, stage 3). They're Ratatouille trigger interactions, so its interaction code and players treat
// them like its own; zIN2Interaction reads their assets, which have Rise of the Underminer's layout, and starts as
// Rise of the Underminer's interactions do. Defined in allgames/zAllGamesInteractions.cpp.
struct zIN2InteractionAsset : xDynAsset
{
    U32 triggerID;
    bool initiallyActive;
};

// zLiftAsset::liftFlags
#define k_ZLIFT_TILT 0x1

struct zLiftAsset : zIN2InteractionAsset
{
    U32 forwardScript;
    U32 liftObject;
    U32 standPointer;
    F32 progressSpeed;
    F32 finalPos;
    F32 tossSpeed;
    F32 dropGravity;
    U32 liftFlags;
};

struct zIceBridgeAsset : zIN2InteractionAsset
{
    U32 pathID;
    U32 bridgeObject;
    U32 standPointer;
    F32 buildTime;
    F32 pathWidth;
};

class zIN2Interaction : public zTriggerInteraction
{
public:
    zIN2Interaction(zIN2InteractionAsset* theAsset);
    void Reset();
    bool StartInteracting(zCommonPlayer* player); // shows the prompt; the interact button starts it
    void DisplayHud(zCommonPlayer* player);
    zIN2InteractionAsset* GetIN2Asset() { return (zIN2InteractionAsset*)asset; }
};

enum zLiftState
{
    eLiftStateIdle,
    eLiftStateStruggle,
    eLiftStateDrop,
    eLiftStateToss,
    eLiftStateCount,
    eLiftStateForceSize = FORCEENUMSIZEINT
};

struct zLiftTranslate
{
    F32 origHeight;
};

struct zLiftRotate
{
    xVec3 rotVec;
    xMat3x3 origMat;
    F32 currAngle;
};

struct zLiftInfo
{
    union
    {
        zLiftTranslate lift;
        zLiftRotate tilt;
    };
};

// zLift::runFlags
#define k_ZLIFT_COMPLETED 0x1

class zLift : public zIN2Interaction
{
public:
    static void SceneInit(zScene* zsc);
    static void SceneReset(zScene* zsc);
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                        U32 toParamWidgetID);

    zLift(zLiftAsset* theAsset);
    void ResetLift();
    void ResetTilt();
    void Reset();
    virtual void Start(zCommonPlayer* player);
    virtual void Stop();
    void Completed();
    virtual void Ready();
    void EvaluateContact();
    void Update(F32 dt);
    void MoveLift();
    void CalcTilt();
    void MoveTilt();
    void EventCB(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

    zLiftAsset* GetAsset() { return (zLiftAsset*)asset; }
    zLiftState GetState() const { return liftState; }

protected:
    zLiftState liftState;
    zProgressScript* forward;
    pointer_asset* stand;
    F32 speed;
    xVec3 contactOffset;
    xVec3 contactPoint;
    zLiftInfo info;
    U32 runFlags;
};

enum zIceBridgeState
{
    eIceBridgeStateIdle,
    eIceBridgeStateBuild
};

class zIceBridge : public zIN2Interaction
{
public:
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                        U32 toParamWidgetID);
    static void SceneReset(zScene* zsc);

    zIceBridge(zIceBridgeAsset* theAsset);
    virtual void Start(zCommonPlayer* player);
    virtual void Stop();
    void Completed();
    void Update(F32 dt);
    void PostUpdate(F32 dt);
    virtual void Ready();
    void EventCB(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

    zIceBridgeAsset* GetAsset() { return (zIceBridgeAsset*)asset; }
    zIceBridgeState GetState() { return bridgeState; }
    xVec3 GetCurrentPos() { return endPos; }

protected:
    zIceBridgeState bridgeState;
    xNurbs* path;
    pointer_asset* stand;
    F32 time;
    zFrozoneIceConfig config;
    xVec3 endPos;
    bool collisionPending;
};

// The lifts' and ice bridges' part of the interaction manager (zInteraction.cpp)
void zAllGames_InteractionSceneInit(zScene* zsc);
void zAllGames_InteractionSceneReset(zScene* zsc);
void zAllGames_InteractionUpdate(F32 dt);
void zAllGames_InteractionRender();
#endif

#line 266
enum zSwitchLeverState
{
    eSwitchLeverOff,
    eSwitchLeverOn,
    eSwitchLeverSwitchingOff,
    eSwitchLeverSwitchingOn,
    eSwitchLeverCount
};

#if RAT || ROTU
class zSwitchLever : public zTriggerInteraction
{
public:
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                        U32 toParamWidgetID);
    static void SceneReset(zScene* zsc);

    zSwitchLever(zSwitchLeverAsset* theAsset);
#if RAT
    void SwitchedOn();
    void SwitchedOff();
#else
    void SwitchedOn(bool sendEvent);
    void SwitchedOff(bool sendEvent);
#endif
    void SwitchChangeCB(xAnimTransition*, xAnimSingle* anim);
    void Reset();
    void CollisionOn();
    void CollisionOff();
    void EventCB(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    void Activate(bool active);
    virtual void Start(zCommonPlayer* thePlayer);
    virtual void Stop();
    void Update(F32 dt);
#if RAT
    void Render();
#else
    void RenderModels();
#endif
    virtual void Ready();
    bool Available();
    bool Lock(xEnt* ent);
    void Unlock(xEnt* ent);

    bool Switching() { return state == eSwitchLeverSwitchingOff || state == eSwitchLeverSwitchingOn; }
    zSwitchLeverAsset* GetAsset() { return (zSwitchLeverAsset*)asset; }
    zSwitchLeverState GetState() { return state; }
#if ROTU || ALLGAMES_SUPPORT
    xVec3* GetLocation() { return &((zSwitchLeverAsset*)asset)->location; }
#endif

protected:
    pointer_asset playerLocation;
    xLight* light;
    zSwitchLeverState state;
    F32 animPercent;
    xEnt* lockedEntity;
    xBase* sparksOff;
    xBase* sparksOn;
#if RAT
    F32 collisionTempOffTimer;
#endif
};
#endif

#if !ROTU
struct LeavesState
{
    bool have_bone_pos;
    xVec3 last_bone_pos;
    F32 num_leaves;
};

enum zLaunchState
{
    eLaunchStateReleased,
    eLaunchStateIntro,
    eLaunchStateWindupGrab,
    eLaunchStateWindupReelIn,
    eLaunchStateWindupFlingWait,
    eLaunchStateFlingBegin,
    eLaunchStateFlungLift,
    eLaunchStateFlungFall,
    eLaunchStateFlungLand,
    eLaunchStateCount,
    eLaunchStateForceSize = FORCEENUMSIZEINT
};

#if RAT
class zLaunch : public zInteraction
{
public:
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                        U32 toParamWidgetID);
    static xAnimTable* CreateAnimTable();

    void SceneInit();
    zLaunch(zLaunchAsset* theAsset);
    void Reset();
    void StartBlur();
    void StopBlur();
    bool CheckPlayer(zCommonPlayer* player, F32& maxAlpha, F32& yaw, F32& yawDiff);
    void WindupGrab();
    void Update(F32 dt);
    void Render();
    void EarlyQuit();
    void GotoLiftState();
    void EventCB(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

    zLaunchAsset* GetAsset() const { return (zLaunchAsset*)asset; }
    zLaunchState GetState() const { return launchState; }
    F32 GetJumpYaw() const { return jumpYaw; }
    void Release() { launchState = eLaunchStateReleased; }

protected:
    F32 jumpYaw;
    xVec3* target;
    F32 initYaw;
    F32 deltaYaw;
    xVec3 initPos;
    F32 currAlpha;
    xParabola path;
    F32 param;
    zLaunchState launchState;

public:
    xMat4x3 playerMat;
    LeavesState leaves;
};
#else
struct zLaunch : zInteraction
{
    zLaunchAsset* launchAsset;
    zLaunchState launchState;
    F32 jumpYaw;
    xVec3* target;
    F32 initYaw;
    F32 deltaYaw;
    xVec3 initPos;
    F32 currAlpha;
    xParabola path;
    F32 param;
    U32 runFlags;
    LeavesState leaves;
};
#endif
#endif

void zInteraction_SceneInit(zScene* zsc);
void zInteraction_SceneReset(zScene* zsc);
void zInteraction_Update(F32 dt);
#if !ROTU
void zInteraction_Render();
#if RAT
void zInteraction_AddTweaks();
#endif
void zLaunch_SceneInit(zScene* zsc);
void zLaunch_SceneReset(zScene* zsc);
#if INCREDIBLES
S32 zTurn_IntFloor(F32 x);
void zInteraction_Ready(zInteraction* action);

void zTurn_SceneInit(zScene* zsc);
void zTurn_SceneReset(zScene* zsc);
void zTurn_Init(xBase& data, xDynAsset& asset, size_t asset_size);
void zTurn_Init(zTurn* turn, zTurnAsset* asset);
void zTurn_Reset(zTurn* turn);
void zTurn_SetPointer(zTurn* turn);
void zTurn_Start(zTurn* turn);
void zTurn_Stop(zTurn* turn);
void zTurn_Ready(zTurn* turn);
void zTurn_EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                   U32 toParamWidgetID);
void zTurn_UpdateOrientation(zTurn* turn, F32 deltaYaw);
F32 zTurn_GetTurnDirection();
bool zTurn_Update(zTurn* turn, F32 dt);

void zLaunch_Init(xBase& data, xDynAsset& asset, size_t asset_size);
void zLaunch_Init(zLaunch* launch, zLaunchAsset* asset);
void zLaunch_Reset(zLaunch* launch);
bool zLaunch_Update(zLaunch* launch, F32 dt);
void zLaunch_Render(zLaunch* launch);
void zLaunch_EarlyQuit(zLaunch* launch);
void zLaunch_GotoLiftState(zLaunch* launch);
void zLaunch_EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                     U32 toParamWidgetID);
xAnimTable* zLaunch_CreateAnimTable();

void zLift_SceneInit(zScene* zsc);
void zLift_SceneReset(zScene* zsc);
void zLift_Init(xBase& data, xDynAsset& asset, size_t asset_size);
void zLift_Init(zLift* lift, zLiftAsset* asset);
void zLift_ResetLift(zLift* lift);
void zLift_ResetTilt(zLift* lift);
void zLift_Reset(zLift* lift);
void zLift_Start(zLift* lift);
void zLift_Stop(zLift* lift);
void zLift_Ready(zLift* lift);
bool zLift_Update(zLift* lift, F32 dt);
void zLift_Render(zLift* lift);
void zLift_MoveLift(zLift* lift);
void zLift_CalcTilt(zLift* lift);
void zLift_MoveTilt(zLift* lift);
void zLift_EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                   U32 toParamWidgetID);
#endif
#else
void zInteraction_PostUpdate(F32 dt);
void zInteraction_RenderIcons();
void zInteraction_RenderModels();
#endif

#endif
#line 481
