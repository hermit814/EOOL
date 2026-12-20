#ifndef XGLOBALS_H
#define XGLOBALS_H

#include "xMath3.h"
#include "xUpdateCull.h"
#include "iFog.h"
#include "iTime.h"
#include "xPlaybackBuffers.h"
#include "zPlayerContainer.h"
#if !RAT && !ROTU
#include "xPad.h"
#include "zPlayer.h"
#endif

#include <rpworld.h>

struct xCamGroup;
struct xCamScreen;
struct zScene;
class xDebugLink;

enum sceDemoEndReason
{
    SCE_DEMO_ENDREASON_ATTRACT_INTERRUPTED,
    SCE_DEMO_ENDREASON_ATTRACT_COMPLETE,
    SCE_DEMO_ENDREASON_PLAYABLE_INACTIVITY_TIMEOUT,
    SCE_DEMO_ENDREASON_PLAYABLE_GAMEPLAY_TIMEOUT,
    SCE_DEMO_ENDREASON_PLAYABLE_COMPLETE,
    SCE_DEMO_ENDREASON_PLAYABLE_QUIT
};

struct PS2DemoGlobals
{
    U16 language;
    U16 aspect;
    U16 play_mode;
    U16 inactive_timeout;
    U16 gameplay_timeout;
    sceDemoEndReason exit_code;
    U32 FMV_playing : 1;
    U32 more_padding : 31;
    F32 bail_timer;
#if RAT || ROTU
    S32 inactive_detect;
#endif
    F32 inactive_timer;
    F32 gameplay_timer;
    char subdir[16];
    U16 quit;
    U16 vmode;
};

struct xGlobals
{
    xCamGroup* cam;
    xCamScreen* screen;
    xVec4 frustplane[12];
#if !RAT && !ROTU
    union
    {
        struct
        {
            xPad* pad0;
            xPad* pad1;
            xPad* pad2;
            xPad* pad3;
        };
        xPad* pad[4];
    };
#endif
    S32 profile;
    char profFunc[6][128];
    xUpdateCullMgr* updateMgr;
    S32 sceneFirst;
    char sceneStart[32];
    RpWorld* currWorld;
    iFogParams fog;
    iFogParams fogA;
    iFogParams fogB;
    iTime fog_t0;
    iTime fog_t1;
#if RAT || ROTU
    S32 option_vibration_p1;
    S32 option_vibration_p2;
    S32 option_vibration_p1_menu;
    S32 option_vibration_p2_menu;
#else
    S32 option_vibration;
#endif
    S32 option_subtitles;
    U32 slowdown;
    F32 update_dt;
#if RAT || ROTU || DEBUG || RELEASE
    U32 dumpCutscene;
#endif
#if DEBUG || RELEASE
    U32 PlaybackMode;
    PlaybackBuffers PlaybackFrames[MAX_PLAYERS_PER_SCENE];
    char PlaybackFile[128];
    U32 PlaybackStartFrame;
    U32 PlaybackEndFrame;
    U32 PlaybackResolution;
    S32 MemTrackingLvl;
    char MemTrackLogFileName[128];
#endif
    S16 ForceCutscene;
    S32 useHIPHOP;
    bool NoMusic;
    bool NoCutscenes;
    bool NoPadCheck;
#if !RAT && !ROTU
    S8 currentActivePad;
#endif
    bool firstStartPressed;
    bool fromLauncher;
#if !IN_JUL19
    bool skipAssertWithController;
#endif
#if RAT || ROTU
    bool enableHelperAI;
    bool enableHelperAIAttack;
    bool enableDebugControls;
#endif
#if RAT || ROTU || RELEASE
    bool showReleaseMemInfo;
#endif
#if DEBUG || RELEASE
    bool PlaybackFlashDemo;
#endif
    bool FlashWIP;
    bool inLoadingScreen;
    bool LoadingScene;
    bool InitializingLoadingScreen;
    bool ForceMono;
#if RAT || ROTU
    bool UnlimitedNukes;
#endif
    U32 minVSyncCnt;
    bool dontShowPadMessageDuringLoadingOrCutScene;
    bool autoSaveFeature;
    bool skipAsserts;
    bool beforeFirstFrame;
    S32 asyncLoadingScreen;
    S32 asyncLoadingFlags;
    char fromLauncherUser[32];
#if RAT || ROTU
    zPlayerContainer players;
#else
    zPlayer* ___player_ent_dont_use_directly;
#endif
    zScene* sceneCur;
    zScene* scenePreload;
    PS2DemoGlobals* PS2demo;
    char watermark[127];
    U8 watermarkAlpha;
    F32 watermarkSize;
#if DEBUG || RELEASE
    xDebugLink* debugLink;
    bool enableRealTimeUpdate;
#endif
#if RAT || ROTU
    bool showMenuOnBoot;
    bool enableHUD;
    bool skipAnimViewer;
#endif
};

extern xGlobals* xglobals;

inline bool IsPS2Demo() { return false; }

extern U32 FB_XRES;
extern U32 FB_YRES;

#define CURPLAYERS (xglobals->players)

#endif
