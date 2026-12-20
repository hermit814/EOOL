#ifndef ZGLOBALS_H
#define ZGLOBALS_H

#include "xGlobals.h"
#include "xSndMgr.h"
#include "zConfiguration.h"
#if RAT
#include "zBrainTypes.h"
#include "zMiniGameManager.h"
#elif ROTU
#include "zNPCTypes.h"
#else
#include "zCutsceneMgr.h"
#endif

struct zGlobalSettings
{
    U16 AnalogMin;
    U16 AnalogMax;
    U32 TakeDamage;
#if !RAT && !ROTU
    U32 Initial_Specials;
#endif
    F32 DamageInvincibility;
    F32 Gravity;
    U8 AttractModeDuringGameplay;
#if DEBUG || RELEASE
    U32 AccelScripts;
#endif
#if RAT || ROTU
    F32 CameraFOV;
#endif
};

struct zCheckPoint
{
#if !RAT && !ROTU
    xVec3 pos;
    F32 rot;
#endif
    U32 initCamID;
    U8* jsp_active;
    xSndEffect currentEffect;
};

#if !RAT && !ROTU
struct zGrapplePoint;

struct zPlayerGlobals
{
    zGlobalSettings g;
    S32 Teeter;
    F32 SlipFadeTimer;
    S32 Slide;
    F32 SlideTimer;
    S32 Stepping;
    S32 JumpState;
    S32 LastJumpState;
    F32 JumpTimer;
    U32 LastProjectile;
    F32 ControlOffTimer;
#if !IN_JUL19
    F32 ControlOnTime;
#endif
    F32 ForceSlipperyTimer;
    F32 ForceSlipperyFriction;
    F32 ShockRadius;
    F32 ShockRadiusOld;
    U32 ControlOff;
    U32 ControlOnEvent;
    zCheckPoint checkpoint;
#if IN_JUL19
    U32 SlideTrackSliding;
#endif
    xVec3 turnToFace;
    zGrapplePoint* Grapple;
    U8 bCheatMode;
    U8 bHasBeenHit;

    static bool ENABLE_HUD;
};
#endif

enum zGlobalDemoType
{
    zDT_NONE,
    zDT_E3,
    zDT_PUBLICITY,
    zDT_OPM,
    zDT_LAST
};

struct zAssetPickupTable;
struct zCutsceneMgr;
class zEconomics;

struct zGlobals : xGlobals
{
#if RAT || ROTU
    zGlobalSettings settings;
    zCheckPoint checkPoint;
    U32 playerTag[PLAYER_COUNT];
#else
    U32 playerTag;
#endif
    bool playerLoaded;
    bool invertJoystick;
#if !RAT && !ROTU
    bool invertCameraX;
    bool invertCameraY;
#endif
#if !IN_JUL19
    F32 timeMultiplier;
#endif
#if RAT || ROTU
    F32 timeMultiplierTarget;
    F32 XPMultiplier;
#else
    zPlayerGlobals player;
#endif
    zAssetPickupTable* pickupTable;
    zCutsceneMgr* cmgr;
    char startDebugMode[32];
    U32 noMovies;
    U32 boundUpdateTime;
    bool draw_player_after_fx;
    bool bAllowMasterCheats;
#if RAT || ROTU
    bool enableFriendlyFly;
    bool stopCurrentConversation;
#endif
    zGlobalDemoType demoType;
    zCutsceneMgr* DisabledCutsceneDoneMgr;
#if RAT || ROTU
    xVec3 cameraPlayersMidpoint;
    xVec3 cameraLookAt;
    S32 cameraAIFocus;
#if RAT
    eBrainType firstPlayerBrainID;
#else
    en_npctyp firstPlayerBrainID;
#endif
    zEconomics* economics;
#if RAT
    zMiniGameManager* mgManager;
#endif
    bool fmvJustFinished;
#endif
#if DEBUG || RELEASE
    U32 initialRemyPowerUp[5];
#endif
};

extern zGlobals globals;

#if !RAT && !ROTU
inline void zPlayerControlOff(zControlOwner owner)
{
    globals.player.ControlOff |= owner;
}

inline void zPlayerControlOn(zControlOwner owner)
{
    globals.player.ControlOff &= ~owner;
}
#endif

#endif
