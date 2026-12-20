#include "xCommon.h"
#include "zMenu.h"

#include "i2dQuadBuffer.h"
#include "iCamera.h"
#include "iDebug.h"
#include "iFile.h"
#include "iPad.h"
#include "iTime.h"
#include "iTRC.h"
#include "screenshot.h"
#include "xAnim.h"
#include "xColor.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEntMotion.h"
#include "xEvent.h"
#include "xFile.h"
#include "xHud.h"
#include "xOutputMgr.h"
#include "xPad.h"
#include "xRand.h"
#include "xRenderState.h"
#include "xRumbleManager.h"
#include "xScrFx.h"
#include "xSkyDome.h"
#include "xSndMgr.h"
#include "xstransvc.h"
#include "xTRC.h"
#include "xUpdateCull.h"
#include "xutil.h"
#include "zCam.h"
#include "zCommonPlayer.h"
#include "zEnt.h"
#include "zEvent.h"
#include "zFMV.h"
#include "zGame.h"
#include "zGameExtras.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zMusic.h"
#include "zPad.h"
#include "zPlayerContainer.h"
#include "zSaveLoad.h"
#include "zScene.h"
#include "zUITextAsset.h"
#if !RAT
#include "isavegame.h"
#include "xsavegame.h"
#endif
#if ROTU
#include "xSpacePartitionTree.h"
#endif
#if !RAT && !ROTU
#include "xCM.h"
#endif

#include "decomp.h"

#include <rwcore.h>
#include <stdlib.h>
#include <string.h>

#if DEBUG || RELEASE
#define ZMENU_PRINT DBprintf // GUESSED NAME
#else
#define ZMENU_PRINT // GUESSED NAME
#endif

#if DEBUG
#define ATTRACTMODE_WAITTIME 5.0f // GUESSED NAME
#else
#define ATTRACTMODE_WAITTIME 45.0f // GUESSED NAME
#endif

S32 sFirstBoot = TRUE;
static F32 time_elapsed = 0.01f;
static F32 time_last;
static F32 time_current;
static F32 sAttractMode_timer;
static F32 sOneLiner_timer;
static xSndHandle frozone_speaks = XSNDMGR_INVALID_SND_HANDLE;
static S32 card;
static S32 sInMenu;
static S32 corruptFileCount;
#if IN_JUL19
static char corruptFile[3][64];
static const F32 ONELINER_WAITTIME = 46.0f;
#else
static char corruptFiles[3][64];
static F32 ONELINER_WAITTIME = 10.0f;
#endif
static F32 holdTmr = 10.0f;
static bool sAllowAttract;
#if RAT || ROTU
eFMVFile attractMovies[] = {
    eFMVFile_AttractMode1, eFMVFile_AttractMode1, eFMVFile_AttractMode1, eFMVFile_AttractMode1, eFMVFile_AttractMode1
};
#endif

static S32 zMenuLoopContinue();
static U32 zMenuUpdateMode();

static void zMenuDecrementIdleTimer()
{
    sAttractMode_timer -= time_elapsed;
    sOneLiner_timer -= time_elapsed;
}

static void zMenuResetIdleTimer()
{
    sAttractMode_timer = ATTRACTMODE_WAITTIME;
#if IN_JUL19
    sOneLiner_timer = xrand_RandomFloatRange(ONELINER_WAITTIME, ATTRACTMODE_WAITTIME * 2.0f);
#else
    sOneLiner_timer = ONELINER_WAITTIME;
#endif
}

S32 zMenuRunning()
{
    return sInMenu;
}

#if IN_JUL19
void zMenuInit(U32 theSceneID)
{
    sInMenu = TRUE;
    ZMENU_PRINT(DBML_DBG, "zMenuInit: xTimeGet() returns %d.\n", iTimeGet());
    ZMENU_PRINT(DBML_DBG, "zMenuInit: first random number is %d.\n", xrand_RandomInt32());

    zSceneInit(theSceneID, 0);
    zCamSceneEnter(*globals.sceneCur, g_I3);
    zMusicInit();

    if (sFirstBoot) {
        zGameModeSwitch(eGameMode_Intro);
        zGameStateSwitch(eIntroState_Sony);
    } else {
        zGameModeSwitch(eGameMode_Title);
        zGameStateSwitch(eTitleState_Start);
    }
}
#endif

void zMenuInitLoad(U32 theSceneID)
{
    xTRACE_FUNCTION_TIME_L(161, __FILE__);
    sInMenu = TRUE;
    ZMENU_PRINT(DBML_DBG, "zMenuInit: xTimeGet() returns %d.\n", iTimeGet());
    ZMENU_PRINT(DBML_DBG, "zMenuInit: first random number is %d.\n", xrand_RandomInt32());

    zSceneInit(theSceneID, 0);
}

void zMenuInitSetMode(U32)
{
#if RAT || ROTU
    zCamSceneEnter(*globals.sceneCur);
#else
    zCamSceneEnter(*globals.sceneCur, g_I3);
#endif
    zMusicInit();

    if (sFirstBoot) {
        zGameModeSwitch(eGameMode_Intro);
        zGameStateSwitch(eIntroState_Sony);
    } else {
        zGameModeSwitch(eGameMode_Title);
        zGameStateSwitch(eTitleState_Start);
    }
}

void zMenuExit()
{
    xTRACE_FUNCTION_TIME_L(200, __FILE__);

#if RAT || ROTU
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        zEntEvent(CURPLAYERS[i], eEventVisible, 0.0f);
    }

    zMusicKill();
    xSndMgrStopSounds(xSndCat_ALL, false);
#else
    zEntEvent(ZPLAYER, eEventVisible, 0.0f);

    zMusicKill();
    xSndMgrStopSounds(xSndCat_ALL);
#endif

    zCamSceneExit();

    zSceneExit(0);
    sInMenu = FALSE;
}

void zMenuSetup()
{
    xTRACE_FUNCTION_TIME_L(225, __FILE__);
    S32 i;

    zMenuResetIdleTimer();

    sAllowAttract = false;
#if !RAT && !ROTU && !IN_JUL19
    sOneLiner_timer = 0.0f;
#endif

#if RAT
    zGameInitPlayer(0);
#else
    zGameInitPlayer();
#endif
    zSceneSetup();
    zGameSetupPlayer();

#if RAT || ROTU
    for (i = 0; i < CURPLAYERS.size(); i++) {
        xAnimPlaySetState(CURPLAYERS[i]->model->Anim->Single, xAnimTableGetState(CURPLAYERS[i]->model->Anim->Table, "Menu01"));
        zEntEvent(CURPLAYERS[i], eEventInvisible, 0.0f);
    }
#else
    xAnimPlaySetState(ZPLAYER->model->Anim->Single, xAnimTableGetState(ZPLAYER->model->Anim->Table, "Menu01"));
    zEntEvent(ZPLAYER, eEventInvisible, 0.0f);
#endif

    xASSERT_L(248, gCurEnv);
    zEnvStartingCamera(gCurEnv);

    xSkyDome_Setup();

    zEntEventAll(NULL, 0, eEventSceneBegin);

    zEntEventAll(NULL, 0, eEventRoomBegin);

    if (globals.updateMgr) {
        xUpdateCull_Update(globals.updateMgr);
    }

#if RAT || ROTU
    for (i = 0; i < CURPLAYERS.size(); i++) {
        zEntEvent(CURPLAYERS[i], eEventControlOff);
        ((zCommonPlayer*)CURPLAYERS[i])->DisableGravity(true);
    }
#else
    zEntEvent(ZPLAYER, eEventControlOff);
    ((zCommonPlayer*)ZPLAYER)->DisableGravity(true);
#endif

#if !IN2_SEP15 && !IN_SEP12 && !IN_JUL19
    if (xSTGetLocalizationEnum() == eRegionKR) {
        zUITextAsset* asset = (zUITextAsset*)xSTFindAsset(xStrHash("UI CREATESAVE TEXT"));
        if (asset && asset->fontSizeW == 16) {
            asset->fontSizeW = 21;
            asset->fontSizeH = 21;
            asset->fontSpacingX = 21;
            asset->fontSpacingY = 21;
        }
    }
#endif
}

#if IN_JUL19
U32 zMenuLoop()
#else
U32 zMenuLoop(S32 force_draw_black)
#endif
{
    if (IsPS2Demo()) {
        xglobals->PS2demo->inactive_timer = xglobals->PS2demo->inactive_timeout;
        xglobals->PS2demo->gameplay_timer = xglobals->PS2demo->gameplay_timeout;
    }

    xTRACE_FUNCTION_TIME_L(298, __FILE__);

    time_last = (1.0f / OS_TIMER_CLOCK) * iTimeGet() - SECS_PER_VBLANK;

    zGameExtras_NewGameReset();

    xScrFxFade(&g_BLACK, &g_CLEAR, 0.0f, 1);

    S32 ostrich_delay = 10;
    U32 nextSceneID = 0;
    iprintf("========= BEGIN MENU LOOP (zMenuLoop) ==========\n");

    U32 attractsPlayed = 0, FMVreturn;

    do {
#if RAT || ROTU
        zPad::CheckPadTriggers();
#endif

        S32 draw_black = FALSE;
#if !IN_JUL19
        if (force_draw_black) {
            force_draw_black = FALSE;
            draw_black = TRUE;
        }
#endif

        if (zGameModeGet() == eGameMode_Intro) {
            S32 ss = zGameStateGet();
            switch (ss) {
            case eIntroState_Sony:
                draw_black = TRUE;
                zGameStateSwitch(eIntroState_License);
                xScrFxFade(&g_CLEAR, &g_BLACK, 0.0f, 1);
                break;
            case eIntroState_License:
                if (IsPS2Demo()) {
                    draw_black = TRUE;
                    zFMVPlay(zFMVFileGetName(eFMVFile_PixarLOGO), k_XPAD_A | k_XPAD_START, 0.1f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_DisneyLOGO), k_XPAD_A | k_XPAD_START, 0.1f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_THQLOGO), k_XPAD_A | k_XPAD_START, 0.1f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_HeavyIronLOGO), k_XPAD_A | k_XPAD_START, 0.1f);
#if RAT || ROTU
                    zFMVPlay(zFMVFileGetName(eFMVFile_Title), k_XPAD_A | k_XPAD_START, 0.1f);
#endif
                    xglobals->PS2demo->inactive_timer = xglobals->PS2demo->inactive_timeout;
                    xglobals->PS2demo->gameplay_timer = xglobals->PS2demo->gameplay_timeout;
                } else {
                    draw_black = TRUE;
                    zFMVPlay(zFMVFileGetName(eFMVFile_PixarLOGO), k_XPAD_A | k_XPAD_START, 0.0f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_DisneyLOGO), k_XPAD_A | k_XPAD_START, 0.0f);
#if !IN_JUL19
                    if (xSTGetLocalizationEnum() == eRegionJP)
                        zFMVPlay(zFMVFileGetName(eFMVFile_D3), k_XPAD_A | k_XPAD_START, 0.0f);
#endif
                    zFMVPlay(zFMVFileGetName(eFMVFile_THQLOGO), k_XPAD_A | k_XPAD_START, 0.0f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_HeavyIronLOGO), k_XPAD_A | k_XPAD_START, 0.0f);
#if RAT || ROTU
                    zFMVPlay(zFMVFileGetName(eFMVFile_Title), k_XPAD_A | k_XPAD_START, 0.0f);
#endif
                }
                holdTmr = 10.0f;
                zGameModeSwitch(eGameMode_Title);
                zGameStateSwitch(eTitleState_Attract);
                xScrFxFade(&g_BLACK, &g_CLEAR, 0.1f, 1);
                break;
            }
        }

#if DEBUG || RELEASE
        gStats = gPendingStats;
        memset(&gPendingStats, 0, sizeof(gPendingStats));
#endif

        time_current = (1.0f / OS_TIMER_CLOCK) * iTimeGet();
        time_elapsed = time_current - time_last;

        if (time_elapsed < 0.0f) {
            time_elapsed = SECS_PER_VBLANK;
            DBprintf(DBML_DBG, "zGameLoop: WAY jacked up time_elapsed! (%f)\n", time_elapsed);
        }
        else if (time_elapsed > 0.1f) {
            DBprintf(DBML_DBG, "zGameLoop: jacked up time_elapsed (%f) ... DMA? IRQ?\n", time_elapsed);
        }

#if !RAT && !ROTU
        xCMupdate(time_elapsed);
#endif

        if (zGameModeGet() == eGameMode_Title) {
            zMenuDecrementIdleTimer();
            if (sAllowAttract && !globals.noMovies && sAttractMode_timer < 0.0f) {
#if !IN_JUL19
                xSndMgrStop(frozone_speaks);
#endif
                zGameStateSwitch(eTitleState_Attract);
#if RAT || ROTU
                zMenuResetIdleTimer();
#endif
            }
            if (sOneLiner_timer < 0.0f) {
#if IN_JUL19
                xSndMgrPlay(xSndMgrGetSoundGroup("FROZONE_START_MENU_IDLE_GRP"), 0, NULL);
                sOneLiner_timer = ONELINER_WAITTIME;
#else
                frozone_speaks = xSndMgrPlay(xSndMgrGetSoundGroup("FROZONE_START_MENU_IDLE_GRP"), 0, NULL);
                sOneLiner_timer = ONELINER_WAITTIME;
                ONELINER_WAITTIME = xrand_RandomFloatRange(ATTRACTMODE_WAITTIME * 0.5f, ATTRACTMODE_WAITTIME - 12.0f);
                ONELINER_WAITTIME = CLAMP(ONELINER_WAITTIME, 10.0f, ATTRACTMODE_WAITTIME);
#endif
            }

#if RAT || ROTU
            if (zGameStateGet() == eTitleState_Attract && !globals.firstStartPressed) {
#else
            if (zGameStateGet() == eTitleState_Attract) {
#endif
                if (sFirstBoot) {
                    zMenuFirstBootSet(FALSE);
                } else {
#if RAT || ROTU
                    const char* fname = zFMVFileGetName(attractMovies[attractsPlayed]);
                    FMVreturn = zMenuFMVPlay(fname, k_XPAD_ANY, 0.1f, 0, true, globals.firstStartPressed, true);
                    attractsPlayed++;
#else
                    const char* fname = zFMVFileGetName(eFMVFile_AttractMode);
#if IN_JUL19
                    zMenuFMVPlay(fname, k_XPAD_ANY, 0.1f, 0, true, globals.firstStartPressed);
#else
                    zMenuFMVPlay(fname, k_XPAD_ANY, 0.1f, 0, true, globals.firstStartPressed, true);
#endif
#endif
                }

#if RAT || ROTU
                if (attractsPlayed >= ARRAY_LENGTH(attractMovies)) {
                    attractsPlayed = 0;
                    zGameStateSwitch(eTitleState_Start);
                } else {
                    zGameStateSwitch(eTitleState_Start);
                }
#else
                zGameStateSwitch(eTitleState_Start);
#endif

                sAttractMode_timer = ATTRACTMODE_WAITTIME;
            } else {
                zMusicUpdate(time_elapsed);
#if RAT || ROTU
                for (U32 i = 0; i < 4; i++) {
                }
#else
                for (U32 i = 0; i < k_XPAD_MAX; i++) {
                    xRumble::Manager::Get().Update(globals.pad[i], xVec3::m_Null, time_elapsed, true);
                }
#endif
            }

#if RAT || ROTU
            S32 startidx = 0;
            while (xTRCPadFindFirst(startidx, TRC_PadActive)) {
                S32 port = xTRCPadGetPadPort(startidx);
                if (mPad[port].pressed) {
                    zMenuResetIdleTimer();
                    break;
                }
                startidx++;
            }
#else
            if (mPad[globals.currentActivePad].pressed) {
                zMenuResetIdleTimer();
            }
#endif
        }
        time_last = time_current;

        xSTATS_BEGIN_CPU();
#if RAT || ROTU
        xPadUpdateAllPads(time_elapsed);
        xTRCUpdate(0);
#else
        xPadUpdate(globals.currentActivePad, time_elapsed);
        if (!globals.firstStartPressed) {
            xPadUpdate(1, time_elapsed);
            xPadUpdate(2, time_elapsed);
            xPadUpdate(3, time_elapsed);
        }
#endif

#if DEBUG || RELEASE
        if (xDebugModeGet() == 2)
            xDebugTweakUpdate(time_elapsed);
#endif
        xDrawBegin();

        S32 isPaused = zGameIsPaused();
        zSceneUpdate(time_elapsed);

#if RAT || ROTU
        xSndMgrUpdate(0.0f);
        for (U32 i = 0; i < 4; i++) {
            for (S32 i = 0; i < k_XPAD_MAX; i++) {
                if (xTRCPadIsPort(i, TRC_PadActive))
                    xRumble::Manager::Get().Update(&mPad[i], CURPLAYERS[0]->frame->mat.pos, time_elapsed, false);
            }
        }
#else
        if (!isPaused) {
            ZPLAYER->update(ZPLAYER, globals.sceneCur, time_elapsed);
        }

        xSndMgrUpdate();
#if !IN_JUL19
        for (U32 i = 0; i < k_XPAD_MAX; i++) {
            xRumble::Manager::Get().Update(globals.pad[i], ZPLAYER->frame->mat.pos, time_elapsed, true);
        }
#endif
#endif

        iTRC_CHECK_L(581);

        if (!isPaused) {
            zCamUpdate(time_elapsed);
        }

        zCamPrepareRender();
        zCamBeginRender();

        zSceneRender();

        xDebugUpdate();

#if DEBUG || RELEASE
        if (xDebugModeGet() == 2) {
            xDebugTweakRender();
        }
#endif
        if (draw_black) {
#if RAT || ROTU
            xRenderStateBlendAndZModesSet(rwBLENDZERO, rwBLENDZERO, FALSE, FALSE);
#else
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
            RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDZERO);
            RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDZERO);
#endif
            xScrFxDrawScreenSizeRectangle();
        }

        xSTATS_END_CPU();
        xDrawEnd();

        if (IsPS2Demo() && xglobals->PS2demo->quit) {
            zMusicKill();
#if RAT || ROTU
            xSndMgrStopSounds(xSndCat_ALL, false);
            xSndMgrUpdate(0.0f);
            for (S32 j = 0; j < k_XPAD_MAX; j++) {
                if (xTRCPadIsPort(j, TRC_PadActive))
                    iPadStopRumble(&mPad[j]);
            }
#else
            xSndMgrStopSounds(xSndCat_ALL);
            xSndMgrUpdate();
            iPadStopRumble(globals.pad[0]);
#endif
        }

        zCamEndRender();

#if DEBUG || RELEASE
        void* disp, *copy;
        RwGameCubeGetXFBs(&disp, &copy);
        SCREENSHOTService(disp, malloc, free);

        if (gScreenDump == exSD_NATIVE) {
            iDebugScreenDump(globals.screen->icam);
        }
#endif

        iCameraShowRaster(globals.screen->icam);

        nextSceneID = zMenuUpdateMode();

#if RAT || ROTU || IN_JUL19
        if (globals.sceneCur->pendingPortal) {
#else
        if (globals.sceneCur->pendingPortal && gTrcPad[0].state == TRC_PadInserted) {
#endif
            if (gGameMode != eGameMode_Game)
                zGameModeSwitch(eGameMode_Game);
            zGameStateSwitch(eGameState_FirstTime);
            nextSceneID = globals.sceneCur->pendingPortal->passet->sceneID;
#if !RAT && !ROTU && !IN_JUL19
            if (GCN_DEMO_PARAM) {
                nextSceneID = IDTAG('N','I','0','1');
            }
#endif
        }
        gFrameCount++;

        if (ostrich_delay > 0)
            ostrich_delay--;
#if RAT || ROTU
        else
            zGameSetOstrich(eGameOstrich_InScene);
#else
        else {
            zGameSetOstrich(eGameOstrich_InScene);
            if (gTrcPad[0].state != TRC_PadInserted) {
                globals.dontShowPadMessageDuringLoadingOrCutScene = true;
                xTRCPad(gTrcPad[0].id, TRC_PadMissing);
            }
        }
#endif

        iFileAsyncService();
    } while (zMenuLoopContinue());

    zGameExtras_NewGameReset();

    xASSERT_L(702, nextSceneID);
#if RAT || ROTU
    if (nextSceneID == IDTAG('U','T','0','1')) {
        F32 fmvTime = 0.0f;
        if (IsPS2Demo()) {
            fmvTime = 0.1f;
        }

        U32 retval = zFMVPlay(zFMVFileGetName(eFMVFile_IntroText), k_XPAD_A | k_XPAD_START, fmvTime);
        if (!retval) {
            zFMVPlay(zFMVFileGetName(eFMVFile_Intro), k_XPAD_A | k_XPAD_START, fmvTime);
        }
    }
#endif

    iprintf("========= END MENU LOOP (zMenuLoop) ==========\n");

    return nextSceneID;
}

static S32 zMenuLoopContinue()
{
    if (IsPS2Demo() && xglobals->PS2demo->quit)
        return FALSE;
    return gGameMode != eGameMode_Game;
}

static U32 zMenuUpdateMode()
{
    U32 retVal = 0;

    if (gGameMode == eGameMode_Load) {
        F32 elapsed1 = iTimeGet() - time_last;
#if !IN_JUL19
        sTimeLast = iTimeGet();
#endif

#if RAT || ROTU
        if (gGameMode == eGameMode_Load) {
#endif
            retVal = zSaveLoad_LoadLoop();
            if (retVal == IDTAG('0','0','0','0')) {
                retVal = 0;
            }
            else if (retVal == SCENE_ID_MNU_START) {
                retVal = IDTAG(globals.sceneStart[0], globals.sceneStart[1], globals.sceneStart[2],
                               globals.sceneStart[3]);
            }
#if RAT || ROTU
        }
#endif
        time_last = elapsed1 + iTimeGet();
    }
    else if (gGameMode == eGameMode_Save) {
#if !IN_JUL19
        sTimeLast = iTimeGet();
#endif
        retVal = zSaveLoad_SaveLoop();
#if !IN_JUL19
        if (retVal) {
#endif
            globals.autoSaveFeature = true;
            retVal = IDTAG(globals.sceneStart[0], globals.sceneStart[1], globals.sceneStart[2], globals.sceneStart[3]);
#if !IN_JUL19
        }
#endif
    }
#if RAT || ROTU
    else {
        retVal = IDTAG(globals.sceneStart[0], globals.sceneStart[1], globals.sceneStart[2], globals.sceneStart[3]);
    }
#endif
    return retVal;
}

#if DEBUG
DECOMP_FORCEACTIVE("%s(%d) : (ldinst) in '%s'\n", "%s(%d) : (rc) in '%s'\n", "*always*")
#elif RELEASE
DECOMP_FORCEACTIVE("*always*")
#endif

S32 zMenuGetCorruptFile(char (*fileName)[64])
{
    for (S32 i = 0; i < corruptFileCount; i++) {
#if IN_JUL19
        strcpy(fileName[i], corruptFile[i]);
#else
        strcpy(fileName[i], corruptFiles[i]);
#endif
    }

    return corruptFileCount;
}

#if !RAT
S32 zMenuCardCheckStartup(S32* bytesNeeded, S32* availOnDisk, S32* neededFiles)
{
    st_XSAVEGAME_DATA* ldinst = xSGInit(XSG_MODE_SAVE);
#if IN_SEP13
    printf("In zMenuCardCheckStartup\n");
#endif
    S32 tgtcnt, tgtmax, rc, tgtslot, cardWithSpace = FALSE;

    tgtcnt = xSGTgtCount(ldinst, &tgtmax);

    switch (tgtcnt) {
    case 2:
        card = -1;
#if !IN_JUL19
        tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
#endif
        xSGTgtSelect(ldinst, 0);
        rc = xSGTgtIsFormat(ldinst, 0);
        if (rc == 0) {
            *bytesNeeded = -1;
            *availOnDisk = -1;
            *neededFiles = -1;
#if IN_JUL19
            card = 0;
#else
            card = xSGTgtPhysSlotIdx(ldinst, 0);
#endif
            cardWithSpace = TRUE;
        } else if (rc < 0) {
            *bytesNeeded = -5;
            *availOnDisk = -5;
            *neededFiles = -5;
#if IN_JUL19
            card = 0;
#else
            card = xSGTgtPhysSlotIdx(ldinst, 0);
#endif
            cardWithSpace = TRUE;
        } else {
#if IN_JUL19
            corruptFileCount = xSGCheckForCorruptFiles(ldinst, corruptFile);
#else
            corruptFileCount = xSGCheckForCorruptFiles(ldinst, corruptFiles);
#endif
            if (corruptFileCount) {
                *bytesNeeded = -4;
                *availOnDisk = -4;
                *neededFiles = -4;
#if IN_JUL19
                card = 0;
#else
                card = xSGTgtPhysSlotIdx(ldinst, 0);
#endif
                cardWithSpace = TRUE;
            } else {
#if IN_JUL19
                cardWithSpace = xSGTgtHaveRoom(ldinst, 0, 0xCC00, -1, bytesNeeded, availOnDisk, neededFiles);
#else
                cardWithSpace = xSGTgtHaveRoomStartup(ldinst, 0, 0xCC00, -1, bytesNeeded, availOnDisk, neededFiles);
#endif
                if (!cardWithSpace) {
#if IN_JUL19
                    card = 0;
#else
                    card = xSGTgtPhysSlotIdx(ldinst, 0);
#endif
                    cardWithSpace = FALSE;
                }
#if IN_JUL19
                xSGTgtSelect(ldinst, 1);
                rc = xSGTgtIsFormat(ldinst, 1);
                if (rc == 0) {
                    *bytesNeeded = -1;
                    *availOnDisk = -1;
                    *neededFiles = -1;
                    card = (card == -1) ? 1 : 0;
                    cardWithSpace = TRUE;
                } else if (rc < 0) {
                    *bytesNeeded = -5;
                    *availOnDisk = -5;
                    *neededFiles = -5;
                    card = (card == -1) ? 1 : 0;
                    cardWithSpace = TRUE;
                } else {
                    corruptFileCount = xSGCheckForCorruptFiles(ldinst, corruptFile);
                    if (corruptFileCount) {
                        *bytesNeeded = -4;
                        *availOnDisk = -4;
                        *neededFiles = -4;
                        card = (card == -1) ? 1 : 0;
                        cardWithSpace = TRUE;
                    } else {
                        cardWithSpace = xSGTgtHaveRoom(ldinst, 1, 0xCC00, -1, bytesNeeded, availOnDisk, neededFiles);
                        if (!cardWithSpace) {
                            card = (card == -1) ? 1 : 0;
                        }
                    }
                }
#endif
            }
        }
        break;
    case 1:
        tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        if (tgtslot == 1) {
            card = iSGCheckForWrongDevice();
            if (card >= 0) {
                cardWithSpace = TRUE;
                *bytesNeeded = -2;
                *availOnDisk = -2;
                *neededFiles = -2;
                break;
            }
        }

        xSGTgtSelect(ldinst, 0);
        rc = xSGTgtIsFormat(ldinst, 0);
        if (rc == 0) {
            *bytesNeeded = -1;
            *availOnDisk = -1;
            *neededFiles = -1;
            card = xSGTgtPhysSlotIdx(ldinst, 0);
            cardWithSpace = TRUE;
        } else if (rc < 0) {
            *bytesNeeded = -5;
            *availOnDisk = -5;
            *neededFiles = -5;
            card = xSGTgtPhysSlotIdx(ldinst, 0);
            cardWithSpace = TRUE;
        } else {
#if IN_JUL19
            corruptFileCount = xSGCheckForCorruptFiles(ldinst, corruptFile);
#else
            corruptFileCount = xSGCheckForCorruptFiles(ldinst, corruptFiles);
#endif
            if (corruptFileCount) {
                *bytesNeeded = -4;
                *availOnDisk = -4;
                *neededFiles = -4;
                card = xSGTgtPhysSlotIdx(ldinst, 0);
                cardWithSpace = TRUE;
            } else {
#if IN_SEP13
                printf("Calling the same xSGTgtHaveRoomStartup it calls on the dev kit\n");
#endif
#if IN_JUL19
                cardWithSpace = xSGTgtHaveRoom(ldinst, 0, 0xCC00, -1, bytesNeeded, availOnDisk, neededFiles);
#else
                cardWithSpace = xSGTgtHaveRoomStartup(ldinst, 1, 0xCC00, -1, bytesNeeded, availOnDisk, neededFiles);
#endif
                if (!cardWithSpace) {
                    card = xSGTgtPhysSlotIdx(ldinst, 0);
                }
            }
        }
        break;
    case 0:
        cardWithSpace = TRUE;
        card = iSGCheckForWrongDevice();
        if (card >= 0) {
            *bytesNeeded = -2;
            *availOnDisk = -2;
            *neededFiles = -2;
        } else {
            *bytesNeeded = -3;
            *availOnDisk = -3;
            *neededFiles = -3;
        }
        break;
    }

    xSGDone(ldinst);
    return cardWithSpace ? FALSE : TRUE;
}
#endif

U32 zMenuGetBadCard()
{
    return card + 1;
}
#if RAT || ROTU
U32 zMenuFMVPlay(const char* filename, U32 buttons, F32 time, U32 uSubtitlesAID, bool skippable,
                 bool lockController, bool displayDemoBlink)
#elif IN_JUL19
void zMenuFMVPlay(const char* filename, U32 buttons, F32 time, U32 uSubtitlesAID, bool skippable,
                  bool lockController)
#else
void zMenuFMVPlay(const char* filename, U32 buttons, F32 time, U32 uSubtitlesAID, bool skippable,
                  bool lockController, bool displayDemoBlink)
#endif
{
    if (!filename) {
#if RAT || ROTU
        return 1;
#else
        return;
#endif
    }
#if RAT || ROTU
    U32 rval = zFMVPlay(filename, buttons, time, uSubtitlesAID, skippable, lockController, displayDemoBlink);
    if (rval == 1) {
        iprintf("ERROR: zFMVPlay error playing %s\n", filename);
    }
#elif IN_JUL19
    zFMVPlay(filename, buttons, time, uSubtitlesAID, skippable, lockController);
#else
    zFMVPlay(filename, buttons, time, uSubtitlesAID, skippable, lockController, displayDemoBlink);
#endif

    time_last = iTimeGet();
    time_current = time_last;
    sAttractMode_timer = ATTRACTMODE_WAITTIME;

#if RAT || ROTU
    return rval;
#endif
}

S32 zMenuIsFirstBoot()
{
    return sFirstBoot;
}

void zMenuFirstBootSet(S32 val)
{
    sFirstBoot = val;
}
void zMenuPause(bool bPause)
{
    if (!bPause) {
        time_last = (1.0f / OS_TIMER_CLOCK) * iTimeGet() - SECS_PER_VBLANK;
        sTimeLast = iTimeGet();
    }
}

void zMenuAllowAtract(bool allowAttract)
{
    sAllowAttract = allowAttract;
}
