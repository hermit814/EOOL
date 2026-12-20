#include "xCommon.h"
#include "zSaveLoad.h"

#include "iCamera.h"
#include "isavegame.h"
#include "iTime.h"
#include "iTRC.h"
#include "xDraw.h"
#include "xEnt.h"
#include "xHudText.h"
#include "xPad.h"
#include "xRenderBuffer.h"
#include "xsavegame.h"
#include "xsavegamepv.h"
#include "xserializer.h"
#include "xSnd.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xstransvc.h"
#include "xTextAsset.h"
#include "zCam.h"
#include "zEvent.h"
#include "zGame.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zPlayer.h"
#include "zScene.h"
#include "zUI.h"
#include "zUIIncredibles.h"
#include "zUIText.h"
#if RAT || ROTU
#include "xParMgr.h"
#include "xTRC.h"
#include "zUICustomJoinScreenManager.h"
#include "zUICustomSaveLoad.h"
#include "zUICustomSysMessage.h"
#else
#include "zHud.h"
#endif
#if ROTU
#include "xSpacePartitionTree.h"
#endif

#include "decomp.h"

#include <stdio.h>
#include <string.h>

#define MAX_GAMESLOTS 3

enum
{
    SL_FALSE,
    SL_TRUE, // GUESSED NAME
    SL_CANCEL
};

// GUESSED NAMES
enum
{
    SL_UI_LD_GAMESLOT_GROUP,
    SL_UI_LD_MC_GROUP,
    SL_UI_LOADSAVE_FORMATPROMPT_GROUP,
    SL_UI_LOADSAVE_MCMISSING_GROUP,
    SL_UI_LD_MC_1,
    SL_UI_LD_MC_2,
    SL_UI_LD_SLOT0,
    SL_UI_LD_SLOT1,
    SL_UI_LD_SLOT2,
    SL_UI_LD_GAMESLOT_3,
    SL_UI_LD_GAMESLOT_4,
    SL_UI_LD_GAMESLOT_5,
    SL_UI_LD_GAMESLOT_6,
    SL_UI_LD_GAMESLOT_7,
    SL_UI_LOAD_FORMATPROMPT,
    SL_UI_SAVE_FORMATYES,
    SL_UI_SAVE_FORMATNO,
    SL_UI_SAVE_MCMISSING,
    SL_UI_LOAD_NOGAMES,
    SL_UI_LOAD_NOGAME,
    SL_UI_START_GROUP,
    SL_UI_SV_GAMESLOT_GROUP,
    SL_UI_SV_MC_GROUP,
    SL_UI_SV_MC_1,
    SL_UI_SV_MC_2,
    SL_UI_SV_SLOT0,
    SL_UI_SV_SLOT1,
    SL_UI_SV_SLOT2,
    SL_UI_SV_GAMESLOT_3,
    SL_UI_SV_GAMESLOT_4,
    SL_UI_SV_GAMESLOT_5,
    SL_UI_SV_GAMESLOT_6,
    SL_UI_SV_GAMESLOT_7,
    SL_UI_SAVE_FORMATPROMPT,
    SL_UI_SAVE_OVERWRITE,
#if IN_RETAIL && !IN_SEP16
    SL_UI_OVERWRITE_DAMAGED, // GUESSED NAME
#else
    SL_UI_SAVE_MCDAMAGED, // GUESSED NAME
#endif
    // GUESSED NAMES
    SL_UI_LOADSAVE_MCMISSING_GROUP_2,
    SL_UI_SAVE_NOSPACE,
    SL_UI_SAVE_NOSPACEGAME,
    SL_UI_LOAD_DONTREMOVE,
    SL_UI_SAVE_DONTREMOVE,
    SL_UI_SAVE_DONTREMOVE_2,
    SL_UI_LOAD_BADLOAD,
    SL_UI_SAVE_BADSAVE,
    SL_UI_LOAD_BADFORMAT,
    SL_UI_LOAD_BADFORMATNOMC,
    SL_UI_SAVE_BADFORMAT,
    SL_UI_SAVE_BADFORMATNOMC,
    SL_UI_LOAD_FORMATCONFIRM,
    SL_UI_SAVE_FORMATCONFIRM,
    SL_UI_SAVE_FORMATGROUP,
    SL_UI_SAVE_DISKFREE,
    SL_UI_SAVE_DISKFREE_2,
    SL_UI_SAVE_DAMAGEDMC,
    SL_UI_SAVE_CARDYANKED,
    SL_UI_LOAD_MCDAMAGED,
    SL_UI_SAVE_MCDAMAGED_2,
    SL_UI_SAVE_CARDWRONGDEVICE,
    SL_UI_SAVE_CARDWRONGDEVICE_2,
    SL_UI_LOAD_DAMAGEDSAVE,
    SL_UI_LOAD_DAMAGEDSAVE_2,
    SL_UI_SAVE_OVERWRITE_GROUP,
    SL_UI_SAVE_OVERWRITE_NO,
    SL_UI_PREV_SCREEN_HANDLER,
    SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER,
    SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER,
    SL_UI_LOADSAVE_PROMPT_CONTROLLER,
    SL_UI_SAVE_COMPLETED,
#if !IN_JUL19
    // GUESSED NAMES
    SL_UI_LOADSAVE_YESNO_PROMPT_CONTROLLER,
    SL_UI_LOAD_COMPLETED,
#endif
#if RAT || ROTU || IN_RETAIL
    // GUESSED NAMES
    SL_UI_MC_NOW_CHECKING,
    SL_UI_LOAD_NOFORMAT,
#endif
    SL_UI_COUNT // GUESSED NAME
};

struct zSaveLoadUI
{
    U32 entry;
    U32 nameID;
    char* name;
};

static U32 saveSuccess;
static F32 saveload_time_elapsed = 0.01f;
static F32 saveload_time_last;
static F32 saveload_time_current;
static S32 currentCard = -1;
static S32 currentGame = -1;
static S32 saveLoadPromptSel;
static S32 badCard;
#if !IN_JUL19
static U32 startSceneID;
#endif
static S32 sAvailable;
static S32 sNeeded;
static S32 sAccessType;
static F32 dontPoll = 1.0f;
S32 autoSaveCard = -1;
#if !IN_JUL19
S32 prevSelectCard = -1;
S32 prevSelectGame = -1;
#endif

namespace {
bool sIsLoading = true;
S32 loadState;
S32 saveState;
} // namespace

static char currSceneStr[32] = "TEMP";
static char sceneRead[32] = "0000";
S32 g_promptUserSelection = -1;

zSaveLoadUI zSaveLoadUITable[SL_UI_COUNT + 1] = {
    { SL_UI_LD_GAMESLOT_GROUP, 0, "UI SAVE GAMESLOT GROUP" },
    { SL_UI_LD_MC_GROUP, 0, "UI SAVE MC GROUP" },
    { SL_UI_LOADSAVE_FORMATPROMPT_GROUP, 0, "UI LOADSAVE FORMATPROMPT GROUP" },
    { SL_UI_LOADSAVE_MCMISSING_GROUP, 0, "UI LOADSAVE MCMISSING GROUP" },
    { SL_UI_LD_MC_1, 0, "UI SAVE MC 1 TEXT" },
    { SL_UI_LD_MC_2, 0, "UI SAVE MC 2 TEXT" },
    { SL_UI_LD_SLOT0, 0, "UI SAVE SLOT0 TEXT" },
    { SL_UI_LD_SLOT1, 0, "UI SAVE SLOT1 TEXT" },
    { SL_UI_LD_SLOT2, 0, "UI SAVE SLOT2 TEXT" },
    { SL_UI_LD_GAMESLOT_3, 0, "ld gameslot 3" },
    { SL_UI_LD_GAMESLOT_4, 0, "ld gameslot 4" },
    { SL_UI_LD_GAMESLOT_5, 0, "ld gameslot 5" },
    { SL_UI_LD_GAMESLOT_6, 0, "ld gameslot 6" },
    { SL_UI_LD_GAMESLOT_7, 0, "ld gameslot 7" },
    { SL_UI_LOAD_FORMATPROMPT, 0, "UI TXT LOAD FORMATPROMPT" },
    { SL_UI_SAVE_FORMATYES, 0, "UI SAVE FORMATYES TEXT" },
    { SL_UI_SAVE_FORMATNO, 0, "UI SAVE FORMATNO TEXT" },
    { SL_UI_SAVE_MCMISSING, 0, "UI TXT SAVE MCMISSING" },
    { SL_UI_LOAD_NOGAMES, 0, "UI TXT LOAD NOGAMES" },
    { SL_UI_LOAD_NOGAME, 0, "UI TXT LOAD NOGAME" },
    { SL_UI_START_GROUP, 0, "start group" },
    { SL_UI_SV_GAMESLOT_GROUP, 0, "UI SAVE GAMESLOT GROUP" },
    { SL_UI_SV_MC_GROUP, 0, "UI SAVE MC GROUP" },
    { SL_UI_SV_MC_1, 0, "UI SAVE MC 1 TEXT" },
    { SL_UI_SV_MC_2, 0, "UI SAVE MC 2 TEXT" },
    { SL_UI_SV_SLOT0, 0, "UI SAVE SLOT0 TEXT" },
    { SL_UI_SV_SLOT1, 0, "UI SAVE SLOT1 TEXT" },
    { SL_UI_SV_SLOT2, 0, "UI SAVE SLOT2 TEXT" },
    { SL_UI_SV_GAMESLOT_3, 0, "sv gameslot 3" },
    { SL_UI_SV_GAMESLOT_4, 0, "sv gameslot 4" },
    { SL_UI_SV_GAMESLOT_5, 0, "sv gameslot 5" },
    { SL_UI_SV_GAMESLOT_6, 0, "sv gameslot 6" },
    { SL_UI_SV_GAMESLOT_7, 0, "sv gameslot 7" },
    { SL_UI_SAVE_FORMATPROMPT, 0, "UI TXT SAVE FORMATPROMPT" },
    { SL_UI_SAVE_OVERWRITE, 0, "UI TXT SAVE OVERWRITE" },
#if IN_RETAIL && !IN_SEP16
    { SL_UI_OVERWRITE_DAMAGED, 0, "UI TXT OVERWRITE DAMAGED" },
#else
    { SL_UI_SAVE_MCDAMAGED, 0, "UI TXT SAVE MCDAMAGED" },
#endif
    { SL_UI_LOADSAVE_MCMISSING_GROUP_2, 0, "UI LOADSAVE MCMISSING GROUP" },
    { SL_UI_SAVE_NOSPACE, 0, "UI TXT SAVE NOSPACE" },
    { SL_UI_SAVE_NOSPACEGAME, 0, "UI TXT SAVE NOSPACEGAME" },
    { SL_UI_LOAD_DONTREMOVE, 0, "UI TXT LOAD DONTREMOVE" },
    { SL_UI_SAVE_DONTREMOVE, 0, "UI TXT SAVE DONTREMOVE" },
    { SL_UI_SAVE_DONTREMOVE_2, 0, "UI TXT SAVE DONTREMOVE" },
    { SL_UI_LOAD_BADLOAD, 0, "UI TXT LOAD BADLOAD" },
    { SL_UI_SAVE_BADSAVE, 0, "UI TXT SAVE BADSAVE" },
    { SL_UI_LOAD_BADFORMAT, 0, "UI TXT LOAD BADFORMAT" },
    { SL_UI_LOAD_BADFORMATNOMC, 0, "UI TXT LOAD BADFORMATNOMC" },
    { SL_UI_SAVE_BADFORMAT, 0, "UI TXT SAVE BADFORMAT" },
    { SL_UI_SAVE_BADFORMATNOMC, 0, "UI TXT SAVE BADFORMATNOMC" },
    { SL_UI_LOAD_FORMATCONFIRM, 0, "UI LOAD FORMATCONFIRM TEXT" },
    { SL_UI_SAVE_FORMATCONFIRM, 0, "UI SAVE FORMATCONFIRM TEXT" },
    { SL_UI_SAVE_FORMATGROUP, 0, "UI SAVE FORMATGROUP" },
    { SL_UI_SAVE_DISKFREE, 0, "UI SAVE DISKFREE TEXT" },
    { SL_UI_SAVE_DISKFREE_2, 0, "UI SAVE DISKFREE TEXT" },
    { SL_UI_SAVE_DAMAGEDMC, 0, "UI TXT SAVE DAMAGEDMC" },
    { SL_UI_SAVE_CARDYANKED, 0, "UI TXT SAVE CARDYANKED" },
#if IN_JUL19
    { SL_UI_LOAD_MCDAMAGED, 0, "UI TXT SAVE MCDAMAGED" },
#else
    { SL_UI_LOAD_MCDAMAGED, 0, "UI TXT LOAD MCDAMAGED" },
#endif
    { SL_UI_SAVE_MCDAMAGED_2, 0, "UI TXT SAVE MCDAMAGED" },
    { SL_UI_SAVE_CARDWRONGDEVICE, 0, "UI TXT SAVE CARDWRONGDEVICE" },
    { SL_UI_SAVE_CARDWRONGDEVICE_2, 0, "UI TXT SAVE CARDWRONGDEVICE" },
#if IN_JUL19
    { SL_UI_LOAD_DAMAGEDSAVE, 0, "UI TXT LOAD BADLOAD" },
    { SL_UI_LOAD_DAMAGEDSAVE_2, 0, "UI TXT LOAD BADLOAD" },
#else
    { SL_UI_LOAD_DAMAGEDSAVE, 0, "UI TXT LOAD DAMAGEDSAVE" },
    { SL_UI_LOAD_DAMAGEDSAVE_2, 0, "UI TXT LOAD DAMAGEDSAVE" },
#endif
    { SL_UI_SAVE_OVERWRITE_GROUP, 0, "UI SAVE OVERWRITE GROUP" },
    { SL_UI_SAVE_OVERWRITE_NO, 0, "UI SAVE OVERWRITE NO TEXT" },
    { SL_UI_PREV_SCREEN_HANDLER, 0, "UI PREV SCREEN HANDLER" },
    { SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, 0, "UI LOADSAVE OKBACK PROMPT CONTROLLER" },
    { SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, 0, "UI LOADSAVE BACK PROMPT CONTROLLER" },
    { SL_UI_LOADSAVE_PROMPT_CONTROLLER, 0, "UI LOADSAVE PROMPT CONTROLLER" },
    { SL_UI_SAVE_COMPLETED, 0, "UI TXT SAVE COMPLETED" },
#if !IN_JUL19
    { SL_UI_LOADSAVE_YESNO_PROMPT_CONTROLLER, 0, "UI LOADSAVE YESNO PROMPT CONTROLLER" },
    { SL_UI_LOAD_COMPLETED, 0, "UI TXT LOAD COMPLETED" },
#endif
#if RAT || ROTU || IN_RETAIL
    { SL_UI_MC_NOW_CHECKING, 0, "UI TXT MC NOW CHECKING" },
    { SL_UI_LOAD_NOFORMAT, 0, "UI TXT LOAD NOFORMAT" },
#endif
    { 0, 0, NULL },
};

zSaveLoadGame zSaveLoadGameTable[MAX_GAMESLOTS];

#if !RAT && !ROTU
static bool IsValidName(char* name);
#endif

namespace {

#if !RAT && !ROTU
S64 promptStartTime;
#if IN_JUL19
void EnablePSH()
{
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventUIFocusOn);
}

void DisablePSH()
{
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventUIFocusOff);
}
#else
bool promptActive;
bool promptExiting;

void WaitForPreviousPrompt(bool replace)
{
    if (replace) {
        g_promptUserSelection = -1;
    }
    while ((!replace || promptExiting) && promptActive) {
        zSaveLoad_Tick();
    }
    promptActive = true;
}
#endif

void DisplayPrompt(S32 prompt, U32 textID, bool replace)
{
#if IN_JUL19
    zUIText* uiText = (zUIText*)zSceneFindObject(xStrHash("UI LOADSAVE PROMPT TEXT"));
#else
    WaitForPreviousPrompt(replace);

    zUIText* uiText = NULL;
    switch (prompt) {
    case SL_UI_LOADSAVE_PROMPT_CONTROLLER:
        uiText = (zUIText*)zSceneFindObject(xStrHash("UI LOADSAVE PROMPT TEXT"));
        break;
    case SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER:
        uiText = (zUIText*)zSceneFindObject(xStrHash("UI LOADSAVE BACKPROMPT TEXT"));
        break;
    case SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER:
        uiText = (zUIText*)zSceneFindObject(xStrHash("UI LOADSAVE OKBACKPROMPT TEXT"));
        break;
    case SL_UI_LOADSAVE_YESNO_PROMPT_CONTROLLER:
        uiText = (zUIText*)zSceneFindObject(xStrHash("UI LOADSAVE YESNOPROMPT TEXT"));
        break;
    }

    if (xSTGetLocalizationEnum() == eRegionKR) {
        zUITextAsset* asset = uiText->GetAsset();
        if (asset->fontSizeW == 16) {
            asset->fontSizeW = 21;
            asset->fontSizeH = 21;
            asset->fontSpacingX = 21;
            asset->fontSpacingY = 21;
        }
    }
#endif

    uiText->SetText(xTextFindString(zSaveLoadUITable[textID].nameID));
    zSaveLoad_UIEvent(prompt, eEventUISignalActivateScreen);
#if IN_JUL19
    if (replace) {
        DisablePSH();
    }
#endif
    if (prompt == SL_UI_LOADSAVE_PROMPT_CONTROLLER) {
        promptStartTime = iTimeGet();
    }
}

void HidePrompt(S32 prompt, bool wait)
{
#if IN_JUL19
    if (prompt == SL_UI_LOADSAVE_PROMPT_CONTROLLER) {
        S64 now = iTimeGet();
        U32 spins = 0;
        while (iTimeDiffSec(promptStartTime, now) < 3.0f) {
            if (spins % 200 == 0) {
                zSaveLoad_Tick();
                now = iTimeGet();
            }
            spins++;
        }
    } else {
        return;
    }
    zSaveLoad_UIEvent(prompt, eEventUISignalDeactivateScreen);
#else
    if (promptActive) {
        if (prompt == SL_UI_LOADSAVE_PROMPT_CONTROLLER && wait) {
            S64 now = iTimeGet();
#if IN_OCT05
            while (iTimeDiffSec(promptStartTime, now) < 2.0f) {
#else
            while (iTimeDiffSec(promptStartTime, now) < 3.0f) {
#endif
                zSaveLoad_Tick();
                now = iTimeGet();
            }
        }
        zSaveLoad_UIEvent(prompt, eEventUISignalDeactivateScreen);
    }
#endif
}
#endif

void WaitAndSpin(F32 sec)
{
    S64 startTime = iTimeGet();
    S64 now = startTime;
    while (iTimeDiffSec(startTime, now) < sec) {
#if RAT || ROTU
        if (globals.autoSaveFeature) {
            XSGAutoData* autodata = xSGAutoSave_GetCache();
            if (autodata) {
                autodata->Refresh();
            }
        }
#endif
        zSaveLoad_Tick();
        now = iTimeGet();
    }
}

#if RAT || ROTU
void zUI_SysMessage(S32 msgType, U32 event, bool delay)
{
    F32 toParams[4] = { 0.0f, msgType, 0.0f, 0.0f };
    *(U32*)&toParams[0] = zSaveLoadUITable[event].nameID;
    pUICustomSaveLoadManager->HandleEvent(NULL, eEventVisible, toParams, NULL, 0);

    if (delay)
        WaitAndSpin(3.02f);
}

void zUI_SysMessageID(S32 msgType, U32 msgID, bool delay)
{
    F32 toParams[4] = { 0.0f, msgType, 0.0f, 0.0f };
    *(U32*)&toParams[0] = msgID;
    pUICustomSaveLoadManager->HandleEvent(NULL, eEventVisible, toParams, NULL, 0);
    if (delay)
        WaitAndSpin(3.02f);
}
#endif

void UnselectGameSlot(bool resetMotion)
{
    zUI* gc0 = (zUI*)zSceneFindObject(xStrHash("UI SAVE SLOT0 TEXT"));
    zUI* gc1 = (zUI*)zSceneFindObject(xStrHash("UI SAVE SLOT1 TEXT"));
    zUI* gc2 = (zUI*)zSceneFindObject(xStrHash("UI SAVE SLOT2 TEXT"));
    if (gc0 && gc0->selected)
        zSaveLoad_UIEvent(SL_UI_LD_SLOT0, eEventUIUnselect);
    if (gc1 && gc1->selected) {
        zSaveLoad_UIEvent(SL_UI_LD_SLOT1, eEventUIUnselect);
        if (resetMotion)
            zSaveLoad_UIEvent(SL_UI_LD_SLOT1, eEventUIResetMotion);
    }
    if (gc2 && gc2->selected) {
        zSaveLoad_UIEvent(SL_UI_LD_SLOT2, eEventUIUnselect);
        if (resetMotion)
            zSaveLoad_UIEvent(SL_UI_LD_SLOT2, eEventUIResetMotion);
    }
}

} // namespace

#if !RAT && !ROTU
void zUpdateThumbIcon()
{
    S32 i, start, end;
    if (gGameMode == eGameMode_Load) {
        start = SL_UI_LD_SLOT0;
        end = SL_UI_LD_GAMESLOT_3;
    } else {
        start = SL_UI_SV_SLOT0;
        end = SL_UI_SV_GAMESLOT_3;
    }
    for (i = start; i <= end; i++) {
    }
}
#endif

void zSaveLoad_Tick()
{
    saveload_time_current = (1.0f / OS_TIMER_CLOCK) * iTimeGet();
    saveload_time_elapsed = saveload_time_current - saveload_time_last;
    if (saveload_time_elapsed < 0.0f) {
        saveload_time_elapsed = SECS_PER_VBLANK;
        DBprintf(DBML_DBG, "zGameLoop: WAY jacked up saveload_time_elapsed! (%f)\n", saveload_time_elapsed);
    }
    else if (saveload_time_elapsed > 0.1f) {
        saveload_time_elapsed = SECS_PER_VBLANK;
        DBprintf(DBML_DBG, "zGameLoop: jacked up time_elapsed (%f) ... DMA? IRQ?\n", saveload_time_elapsed);
    }

    dontPoll -= saveload_time_elapsed;

    saveload_time_last = saveload_time_current;

    sTimeCurrent = iTimeGet();
    sTimeElapsed = iTimeDiffSec(sTimeLast, sTimeCurrent);
    sTimeLast = sTimeCurrent;

    xSTATS_BEGIN_CPU();

#if RAT || ROTU
    if (saveState != 10 && loadState != 9) {
        xPadUpdateAllPads(saveload_time_elapsed);
        xTRCUpdate(0);

        bool showTRCMessage = true;
        S32 startidx = 0;
        showTRCMessage = showTRCMessage && false && !globals.NoPadCheck;

        if (showTRCMessage) {
            S32 trccount = zUIGetActivePlayersAtInitiatedPause();
            if (trccount)
                ((zUICustomJoinScreenManager*)pUICustomDropJoinSceneManager)->SetDropJoinText(trccount);
            xTRCPadDisplayMessage(startidx, TRC_PadMissing);
        }
    }
#else
    xPadUpdate(globals.currentActivePad, saveload_time_elapsed);
#endif

    iTRC_CHECK_L(517);

    xDrawBegin();

#if RAT || ROTU
    xParMgrUpdate(saveload_time_elapsed);

    zSceneUpdate(saveload_time_elapsed);

    xMat4x3 playerMat = *xEntGetFrame(CURPLAYERS[0]);
#else
    zSceneUpdate(saveload_time_elapsed);

    xMat4x3 playerMat = *xEntGetFrame(ZPLAYER);
#endif
    playerMat.pos.y += 0.6f;
    xSndSetListenerData(xSndListener_CAMERA, &globals.cam->mat, globals.cam->vel);
#if RAT || ROTU
    xVec3 playerVel;
    playerVel.ScaleDiff(CURPLAYERS[0]->frame->mat.pos, CURPLAYERS[0]->frame->oldmat.pos, 1.0f / sTimeElapsed);
    xSndSetListenerData(xSndListener_PLAYER, &playerMat, playerVel);
    xSndMgrUpdate(0.0f);
#else
    xVec3 playerVel = (ZPLAYER->frame->mat.pos - ZPLAYER->frame->oldmat.pos) / sTimeElapsed;
    xSndSetListenerData(xSndListener_PLAYER, &playerMat, playerVel);
    xSndMgrUpdate();

    if (gGameMode == eGameMode_Save && gGameState) {
        zHud::hud_system::instance().update(sTimeElapsed);
    }
#endif

    zCamUpdate(saveload_time_elapsed);
    zCamPrepareRender();
    zCamBeginRender();
#if !RAT && !ROTU
    zUpdateThumbIcon();
#endif
    zSceneRender();
    xDebugUpdate();
    xSTATS_END_CPU();
    xDrawEnd();
    zCamEndRender();

#if DEBUG || RELEASE
    if (gScreenDump == exSD_NATIVE) {
        iDebugScreenDump(globals.screen->icam);
    }
#endif
    iCameraShowRaster(globals.screen->icam);
    gFrameCount++;
}

U32 zSaveLoad_poll(S32 retValue)
{
    if (dontPoll < 0.0f) {
        dontPoll = 1.0f;
        S32 val = zSaveLoad_CardCheckSingle(currentCard);
        if (!val) {
            saveLoadPromptSel = retValue;
            currentGame = 0;
#if RAT || ROTU || IN_RETAIL
            XSGAutoData* autodata = xSGAutoSave_GetCache();
            if (autodata) {
                autodata->Discard();
            }
#endif
        }
        return 1;
    }
#if IN_JUL19
    return 1;
#else
    return 0;
#endif
}

#if !RAT && !ROTU
// UNUSED: needed to match (code from BFBB GC)
void zSendEventToThumbIcon(U32 toEvent)
{
    zEntEvent(zSceneFindObject(xStrHash(gGameMode == eGameMode_Load ? "MNU3 THUMBICON" : "MNU4 THUMBICON")), toEvent);
}
#endif

void zSaveLoadInit()
{
    zSaveLoadUITableInit(zSaveLoadUITable);
    zSaveLoadGameTableInit(zSaveLoadGameTable);
}

void zSaveLoadGameTableInit(zSaveLoadGame* table)
{
    for (S32 i = 0; i < MAX_GAMESLOTS; i++) {
        table[i].label[0] = '\0';
        table[i].date[0] = '\0';
        table[i].progress = 0;
        table[i].size = 0;
        table[i].thumbIconIndex = 0;
    }
}

void zSaveLoadUITableInit(zSaveLoadUI* table)
{
    for (S32 i = 0; i < SL_UI_COUNT; i++) {
        table[i].nameID = xStrHash(table[i].name);
    }
}

void zSaveLoad_UIEvent(S32 ui, U32 event)
{
    U32 id = zSaveLoadUITable[ui].nameID;
    xBase* sendTo = zSceneFindObject(id);
    xASSERT_L(616, sendTo);
    zEntEvent(sendTo, event);
#if IN_JUL19
    if (ui == SL_UI_LD_MC_GROUP || ui == SL_UI_SV_MC_GROUP) {
        if (event == eEventUIFocusOn_Select || event == eEventUIFocusOn || event == eEventVisible) {
            EnablePSH();
        } else if (event == eEventUIFocusOff_Unselect || event == eEventUIFocusOff ||
                   event == eEventUIFocusOff_Unselect_Invisible || event == eEventInvisible) {
            DisablePSH();
        }
    }
#endif
}

st_XSAVEGAME_DATA* zSaveLoadSGInit(en_SAVEGAME_MODE mode)
{
#if RAT || ROTU
    if (mode == XSG_MODE_LOAD)
        zUI_SysMessage(1, SL_UI_LOAD_DONTREMOVE, false);
    else
        zUI_SysMessage(1, SL_UI_SAVE_DONTREMOVE, false);
    WaitAndSpin(1.0f);
#elif IN_JUL19
    if (mode == XSG_MODE_LOAD)
        DisplayPrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, SL_UI_LOAD_DONTREMOVE, true);
    else
        DisplayPrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, SL_UI_SAVE_DONTREMOVE, true);
    for (S32 i = 0; i < 801; i++) {
        if (i % 200 == 0) {
            zSaveLoad_Tick();
        }
    }
#else
    zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(false);
    if (mode == XSG_MODE_LOAD)
        DisplayPrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, SL_UI_LOAD_DONTREMOVE, false);
    else
        DisplayPrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, SL_UI_SAVE_DONTREMOVE, false);
    WaitAndSpin(1.0f);
#endif
    return xSGInit(mode);
}

S32 zSaveLoadSGDone(st_XSAVEGAME_DATA* xsgdata)
{
#if !RAT && !ROTU
    HidePrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, false);
#endif
    return xSGDone(xsgdata);
}
S32 zSaveLoad_getgame()
{
    return currentGame;
}
S32 zSaveLoad_getcard()
{
    return currentCard;
}
S32 zSaveLoad_getMCavailable()
{
    return sAvailable;
}
S32 zSaveLoad_getMCneeded()
{
    return sNeeded;
}
S32 zSaveLoad_getMCAccessType()
{
    return sAccessType;
}
S32 zSaveLoadGetAutoSaveCard()
{
    return autoSaveCard;
}

S32 format(S32 num, S32 mode)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = zSaveLoadSGInit(mode == 1 ? XSG_MODE_LOAD : XSG_MODE_SAVE);
    xVALIDATE_L(674, ldinst);
    S32 tgtcnt, tgtmax, rc = 0;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    switch (tgtcnt) {
    case 2:
        xSGTgtSelect(ldinst, num);
        rc = xSGTgtFormatTgt(ldinst, num);
        DBprintf(DBML_TEST, "Target %d %s formatted\n", num, rc ? "is" : "is not");
        zSaveLoadSGDone(ldinst);
        if (rc == -1) {
            zSaveLoad_ErrorFormatCardYankedPrompt(mode);
            rc = 5;
            break;
        }
        if (rc == 0) {
            DECOMP_FORCEVREGS(mode);
            zSaveLoad_ErrorFormatPrompt(mode);
        }
        if (rc) {
            rc = 1;
        }
        break;
    case 1:
    {
        S32 tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        if (tgtslot != num) {
            zSaveLoadSGDone(ldinst);
            rc = 5;
            break;
        }
        if (tgtslot ^ num) { zSaveLoadSGDone(ldinst); break; }
        xSGTgtSelect(ldinst, 0);
        rc = xSGTgtFormatTgt(ldinst, 0);
        DBprintf(DBML_TEST, "Target %d %s formatted\n", num, rc ? "is" : "is not");
        zSaveLoadSGDone(ldinst);
#if IN_SEP12 || IN_SEP13 || IN_JUL19
        if (rc == 0) {
            zSaveLoad_ErrorFormatPrompt(mode);
        }
#else
        if (rc == -1) {
            zSaveLoad_ErrorFormatCardYankedPrompt(mode);
            rc = 5;
            break;
        } else if (rc == 0) {
            zSaveLoad_ErrorFormatPrompt(mode);
        }
#endif
        break;
    }
    case 0:
        rc = 5;
        zSaveLoadSGDone(ldinst);
        break;
    }
    return rc;
}

S32 CardtoTgt(S32 card)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_LOAD);
    xVALIDATE_L(793, ldinst);
    S32 tgtcnt, tgtmax;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    switch (tgtcnt) {
    case 2:
        xSGDone(ldinst);
        return card;
    case 1:
        xSGDone(ldinst);
        return 0;
    case 0:
        xSGDone(ldinst);
        return -1;
    }
    return -1;
}

S32 zSaveLoad_CardCount()
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_LOAD);
    xVALIDATE_L(834, ldinst);
    S32 tgtcnt, tgtmax;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    xSGDone(ldinst);
    if (tgtcnt) {
        return 1;
    }
    return 0;
}

#if RAT || ROTU
S32 zSaveLoad_Loop(bool freeInv, S32 returnEvent, S32 pollEvent)
{
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
        if (pollEvent > -1)
            zSaveLoad_poll(pollEvent);
    }
    if (freeInv) {
        zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
    }
    if (returnEvent > -1) {
        return returnEvent;
    }
    return saveLoadPromptSel;
}
#endif

S32 zSaveLoad_CardPrompt(S32 mode)
{
#if RAT || ROTU
    zUI_SysMessage(mode == 1 ? 3 : 4, SL_UI_SAVE_MCMISSING, false);
    return zSaveLoad_Loop(false);
#else
    if ((mode == 1 && loadState == 0) || (mode == 0 && saveState == 0)) {
#if IN_JUL19
        DisplayPrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, SL_UI_SAVE_MCMISSING, false);
#else
        DisplayPrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, SL_UI_SAVE_MCMISSING, true);
        zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);
        zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff);
#endif
#if IN_RETAIL
        UnselectGameSlot(false);
#endif
    } else {
        DisplayPrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, SL_UI_SAVE_MCMISSING, true);
        zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);
#if !IN_JUL19
        zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff);
#endif
#if IN_RETAIL
        UnselectGameSlot(false);
#endif
    }
#if IN_OCT05
    zSaveLoad_UIEvent(SL_UI_LOADSAVE_PROMPT_CONTROLLER, eEventInvisible);
    HidePrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
    }
    if ((mode == 1 && loadState == 0) || (mode == 0 && saveState == 0)) {
#if IN_JUL19
        HidePrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, false);
#else
        HidePrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, true);
#endif
    } else {
        HidePrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, true);
#if !IN_RETAIL
        zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOn);
#endif
    }
    return saveLoadPromptSel;
#endif
}

S32 zSaveLoad_CardPromptFormat(S32 mode)
{
#if RAT || ROTU
    zUI_SysMessage(mode == 1 ? 5 : 6, SL_UI_SAVE_FORMATPROMPT, false);
#else
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);
#if IN_JUL19
    DisplayPrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, SL_UI_SAVE_FORMATPROMPT, true);
#else
    DisplayPrompt(SL_UI_LOADSAVE_YESNO_PROMPT_CONTROLLER, SL_UI_SAVE_FORMATPROMPT, false);
#endif
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
#if IN_JUL19
        zSaveLoad_poll(3);
#elif IN_OCT05
        zSaveLoad_poll(4);
#elif !RAT && !ROTU
        if (zSaveLoad_poll(4)) {
            g_promptUserSelection = 2;
        }
#endif
    }
#if !RAT && !ROTU
#if IN_JUL19
    HidePrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, true);
#else
    HidePrompt(SL_UI_LOADSAVE_YESNO_PROMPT_CONTROLLER, true);
#endif
#if !IN_OCT05
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOn);
#endif
#endif
    return saveLoadPromptSel;
}

S32 zSaveLoad_CardPromptSpace(S32 mode)
{
#if RAT || ROTU
    zUI_SysMessage(mode == 1 ? 3 : 4, SL_UI_SAVE_NOSPACE, false);
    return zSaveLoad_Loop(false);
#else
#if IN_JUL19
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_SAVE_NOSPACE, true);
#elif !IN_OCT05
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_SAVE_NOSPACE, false);
#endif
#if !IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
#endif
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);
#if IN_OCT05
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_SAVE_NOSPACE, false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
#if IN_JUL19 || IN_OCT05
        zSaveLoad_poll(3);
#endif
    }
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
#if IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOn);
#else
    if (currentGame >= 0) {
        zSaveLoad_UIEvent(currentGame + SL_UI_SV_SLOT0, eEventUIFocusOn);
    }
#endif
    return saveLoadPromptSel;
#endif
}

S32 zSaveLoad_CardPromptGames(S32 mode)
{
#if RAT || ROTU
    zUI_SysMessage(mode == 1 ? 3 : 4, SL_UI_LOAD_NOGAMES, false);
    return zSaveLoad_Loop(false);
#else
#if IN_JUL19
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_LOAD_NOGAMES, true);
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff_Unselect);
#else
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_LOAD_NOGAMES, false);
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
        zSaveLoad_poll(3);
    }
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
#if IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOn_Select);
#else
    zSaveLoad_UIEvent(currentCard + SL_UI_LD_MC_1, eEventUIFocusOn);
#endif
    return saveLoadPromptSel;
#endif
}

#if RAT || ROTU
S32 zSaveLoad_CardPromptGameSlotEmpty(S32 mode)
{
    zUI_SysMessage(mode == 1 ? 3 : 4, SL_UI_LOAD_NOGAME, false);
    return zSaveLoad_Loop(false, -1, 5);
}
#else
S32 zSaveLoad_CardPromptGameSlotEmpty()
{
#if IN_JUL19
    DisplayPrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, SL_UI_LOAD_NOGAME, true);
#else
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_LOAD_NOGAME, false);
    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
#if IN_RETAIL
        zSaveLoad_poll(5);
#endif
    }
#if IN_JUL19
    HidePrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, true);
#else
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
    zSaveLoad_UIEvent(currentGame + SL_UI_SV_SLOT0, eEventUIFocusOn);
#endif
    return saveLoadPromptSel;
}
#endif

S32 zSaveLoad_CardPromptOverwrite()
{
#if RAT || ROTU
    zUI_SysMessage(0, SL_UI_SAVE_OVERWRITE, false);
    return zSaveLoad_Loop(false, -1, 5);
#else
#if IN_JUL19
    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff_Unselect);
    DisplayPrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, SL_UI_SAVE_OVERWRITE, true);
#else
    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(false);
    DisplayPrompt(SL_UI_LOADSAVE_YESNO_PROMPT_CONTROLLER, SL_UI_SAVE_OVERWRITE, false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
        zSaveLoad_poll(5);
    }
#if IN_JUL19
    HidePrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, true);
    switch (currentGame) {
    case 0:
        zSaveLoad_UIEvent(SL_UI_SV_SLOT0, eEventUIFocusOn_Select);
        break;
    case 1:
        zSaveLoad_UIEvent(SL_UI_SV_SLOT1, eEventUIFocusOn_Select);
        break;
    case 2:
        zSaveLoad_UIEvent(SL_UI_SV_SLOT2, eEventUIFocusOn_Select);
        break;
    }
#else
    HidePrompt(SL_UI_LOADSAVE_YESNO_PROMPT_CONTROLLER, true);
    zSaveLoad_UIEvent(currentGame + SL_UI_SV_SLOT0, eEventUIFocusOn_Select);
#endif
    return saveLoadPromptSel;
#endif
}

#if !RAT && !ROTU
S32 zSaveLoad_CardPromptOverwriteDamaged()
{
#if IN_JUL19
    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff_Unselect);
#else
    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(false);
#endif
#if !IN_RETAIL || IN_SEP16
    zSaveLoad_UIEvent(SL_UI_SAVE_MCDAMAGED, eEventUIFocusOn_Select);
#else
    DisplayPrompt(SL_UI_LOADSAVE_YESNO_PROMPT_CONTROLLER, SL_UI_OVERWRITE_DAMAGED, false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
        zSaveLoad_poll(5);
    }
#if !IN_RETAIL || IN_SEP16
    zSaveLoad_UIEvent(SL_UI_SAVE_MCDAMAGED, eEventUIFocusOff_Unselect);
#else
    HidePrompt(SL_UI_LOADSAVE_YESNO_PROMPT_CONTROLLER, true);
    zSaveLoad_UIEvent(currentGame + SL_UI_SV_SLOT0, eEventUIFocusOn_Select);
#endif
    return saveLoadPromptSel;
}
#endif

S32 zSaveLoad_ErrorPrompt(S32 mode)
{
#if RAT || ROTU
    zUI_SysMessage(mode == 1 ? 3 : 4, mode == 1 ? SL_UI_LOAD_BADLOAD : SL_UI_SAVE_BADSAVE, false);
#elif IN_JUL19
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, mode == 1 ? SL_UI_LOAD_BADLOAD : SL_UI_SAVE_BADSAVE, true);
#else
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, mode == 1 ? SL_UI_LOAD_BADLOAD : SL_UI_SAVE_BADSAVE, false);
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(false);
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
#endif
#if !IN_JUL19
    if (mode == 0) {
        zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
    }
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1)
        zSaveLoad_Tick();
#if !RAT && !ROTU
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
#endif
    return saveLoadPromptSel;
}

#if RAT || ROTU
S32 zSaveLoad_DamagedSaveGameErrorPrompt(S32)
{
    zUI_SysMessage(2, SL_UI_LOAD_DAMAGEDSAVE, false);
    return zSaveLoad_Loop(true);
}
#else
S32 zSaveLoad_DamagedSaveGameErrorPrompt(S32 mode)
{
#if IN_JUL19
    zSaveLoad_UIEvent(SL_UI_LOAD_DAMAGEDSAVE_2, eEventUIFocusOn_Select);
#else
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_LOAD_DAMAGEDSAVE, false);
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
    }
#if IN_JUL19
    zSaveLoad_UIEvent(SL_UI_LOAD_DAMAGEDSAVE_2, eEventUIFocusOff_Unselect);
#else
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
    zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
#endif
    return saveLoadPromptSel;
}
#endif

S32 zSaveLoad_CardWrongDeviceErrorPrompt(S32 mode)
{
#if RAT || ROTU
    zUI_SysMessage(mode == 1 ? 3 : 4, mode == 1 ? SL_UI_SAVE_CARDWRONGDEVICE : SL_UI_SAVE_CARDWRONGDEVICE_2, false);
    return zSaveLoad_Loop(true);
#else
#if IN_JUL19
    DisplayPrompt(
        SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, mode == 1 ? SL_UI_SAVE_CARDWRONGDEVICE : SL_UI_SAVE_CARDWRONGDEVICE_2, true);
#else
    DisplayPrompt(
        SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, mode == 1 ? SL_UI_SAVE_CARDWRONGDEVICE : SL_UI_SAVE_CARDWRONGDEVICE_2, false);
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
    }
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
#if !IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
    zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
#endif
    return saveLoadPromptSel;
#endif
}

S32 zSaveLoad_CardDamagedErrorPrompt(S32 mode)
{
#if RAT || ROTU
    zUI_SysMessage(mode == 1 ? 3 : 4, mode == 1 ? SL_UI_LOAD_MCDAMAGED : SL_UI_SAVE_MCDAMAGED_2, false);
    return zSaveLoad_Loop(true);
#else
#if IN_JUL19
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, mode == 1 ? SL_UI_LOAD_MCDAMAGED : SL_UI_SAVE_MCDAMAGED_2, true);
#else
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(false);
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, mode == 1 ? SL_UI_LOAD_MCDAMAGED : SL_UI_SAVE_MCDAMAGED_2, false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
    }
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
#if !IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
    zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
#endif
    return saveLoadPromptSel;
#endif
}

S32 zSaveLoad_SaveDamagedErrorPrompt(S32 mode)
{
#if RAT || ROTU
    zUI_SysMessage(mode == 1 ? 3 : 4, SL_UI_SAVE_DAMAGEDMC, false);
    return zSaveLoad_Loop(true);
#else
#if IN_JUL19
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_SAVE_DAMAGEDMC, true);
#else
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(false);
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_SAVE_DAMAGEDMC, false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
    }
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
#if !IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
    zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
#endif
    return saveLoadPromptSel;
#endif
}

S32 zSaveLoad_CardYankedErrorPrompt(S32 mode)
{
#if RAT || ROTU
    zUI_SysMessage(mode == 1 ? 3 : 4, SL_UI_SAVE_CARDYANKED, false);
    return zSaveLoad_Loop(true);
#else
#if IN_JUL19
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_SAVE_CARDYANKED, true);
#else
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_SAVE_CARDYANKED, false);
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
    }
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
#if !IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
    zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
#endif
    return saveLoadPromptSel;
#endif
}

S32 zSaveLoad_ErrorFormatPrompt(S32 mode)
{
#if RAT || ROTU
    zUI_SysMessage(mode == 1 ? 3 : 4, mode == 1 ? SL_UI_LOAD_BADFORMAT : SL_UI_SAVE_BADFORMAT, false);
    return zSaveLoad_Loop(true, 6);
#else
#if IN_JUL19
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, mode == 1 ? SL_UI_LOAD_BADFORMAT : SL_UI_SAVE_BADFORMAT, true);
#else
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, mode == 1 ? SL_UI_LOAD_BADFORMAT : SL_UI_SAVE_BADFORMAT, false);
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
    }
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
#if IN_OCT05
    // BUG: SL_UI_LD_GAMESLOT_GROUP, not SL_UI_LD_MC_GROUP
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_MC_GROUP, eEventInvisible);
#endif
#if !IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
    zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
#endif
    return 6;
#endif
}

S32 zSaveLoad_ErrorFormatCardYankedPrompt(S32 mode)
{
#if RAT || ROTU
    zUI_SysMessage(mode == 1 ? 3 : 4, mode == 1 ? SL_UI_LOAD_BADFORMATNOMC : SL_UI_SAVE_BADFORMATNOMC, false);
    return zSaveLoad_Loop(true, 6);
#else
#if IN_JUL19
    DisplayPrompt(
        SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, mode == 1 ? SL_UI_LOAD_BADFORMATNOMC : SL_UI_SAVE_BADFORMATNOMC, true);
#else
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);
    DisplayPrompt(
        SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, mode == 1 ? SL_UI_LOAD_BADFORMATNOMC : SL_UI_SAVE_BADFORMATNOMC, false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
    }
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
#if !IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
#if IN_OCT05
    // BUG: SL_UI_LD_GAMESLOT_GROUP, not SL_UI_LD_MC_GROUP
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_MC_GROUP, eEventInvisible);
#endif
    zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
#endif
    return 6;
#endif
}

S32 zSaveLoad_CardCheckSingle(S32 num)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_LOAD);
    xVALIDATE_L(1063, ldinst);
    S32 tgtcnt, tgtmax;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    S32 tgtslot, card;
    switch (tgtcnt) {
    case 2:
        xSGDone(ldinst);
        return 1;
    case 1:
        tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        xSGDone(ldinst);
        card = iSGCheckForWrongDevice();
        if (card >= 0) {
            if (card == num) {
                return 9;
            }
        }
        if (tgtslot == num) {
            return 1;
        }
        return 0;
    case 0:
        card = iSGCheckForWrongDevice();
        if (card >= 0) {
            xSGDone(ldinst);
            return card == num ? 9 : 0;
        }
        xSGDone(ldinst);
        return 0;
    }
    return -1;
}

S32 zSaveLoad_CardCheckFormattedSingle(S32 num)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_LOAD);
    xVALIDATE_L(1142, ldinst);
    S32 tgtcnt, tgtmax, rc = 0;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    switch (tgtcnt) {
    case 2:
        rc = xSGTgtIsFormat(ldinst, num);
        DBprintf(DBML_TEST, "Target %d %s formatted\n", num, rc ? "is" : "is not");
        switch (rc) {
        case -1:
            rc = 7;
            break;
        case 1:
            rc = 1;
            break;
        default:
            rc = 0;
            break;
        }
        break;
    case 1:
    {
        S32 tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        if (tgtslot != num) {
            rc = -1;
            break;
        }
        if (tgtslot ^ num) { DECOMP_FORCEVREGS(0); break; }
        rc = xSGTgtIsFormat(ldinst, 0);
        DBprintf(DBML_TEST, "Target %d %s formatted\n", num, rc ? "is" : "is not");
        switch (rc) {
        case -1:
            rc = 7;
            break;
        case 1:
            rc = 1;
            break;
        default:
            rc = 0;
            break;
        }
        break;
    }
    case 0:
        rc = -1;
        break;
    }
    xSGDone(ldinst);
    return rc;
}

S32 zSaveLoad_CardCheckSpaceSingle_doCheck(st_XSAVEGAME_DATA* xsgdata, S32 num)
{
    S32 rc = 0;
    rc = xSGTgtIsFormat(xsgdata, num);
    xVALIDATE_L(1246, rc);
    if (rc <= 0) {
        return 6;
    }
    rc = xSGTgtSelect(xsgdata, num);
    xVALIDATE_L(1251, rc);
    rc = xSGTgtHasGameDir(xsgdata, num);
    DBprintf(DBML_VDBG, "MemCard idx %d %s SD game directory\n", num, rc ? "has" : "does not have");
    if (rc == 1) {
        rc = xSGTgtHaveRoom(xsgdata, num, 0xCC00, -1, &sNeeded, &sAvailable);
    } else {
        rc = xSGTgtHaveRoom(xsgdata, num, 0xCC00, -1, &sNeeded, &sAvailable);
    }
    if (rc == 0) rc = 0;
    return rc;
}

S32 zSaveLoad_CardCheckSpaceSingle(S32 num)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_SAVE);
    xVALIDATE_L(1296, ldinst);
    S32 tgtcnt, tgtmax, rc = 0;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    switch (tgtcnt) {
    case 2:
        rc = zSaveLoad_CardCheckSpaceSingle_doCheck(ldinst, num);
        if (rc) {
            rc = 1;
        }
        break;
    case 1:
    {
        S32 tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        if (tgtslot != num) {
            rc = 5;
        }
        if (tgtslot ^ num) { DECOMP_FORCEVREGS(0); break; }
        rc = zSaveLoad_CardCheckSpaceSingle_doCheck(ldinst, 0);
        break;
    }
    case 0:
        rc = 5;
        break;
    }
    xSGDone(ldinst);
    return rc;
}

S32 zSaveLoad_CardCheckGamesSingle_doCheck(st_XSAVEGAME_DATA* xsgdata, S32 num)
{
    S32 rc = 0;
    rc = xSGTgtIsFormat(xsgdata, num);
    xVALIDATE_L(1352, rc);
    if (rc <= 0) {
        return 6;
    }
    rc = xSGTgtSelect(xsgdata, num);
    xVALIDATE_L(1357, rc);
    rc = xSGTgtHasGameDir(xsgdata, num);
    xVALIDATE_L(1359, rc);
    if (rc == 0) {
        return 0;
    }
    rc = xSGTgtHaveRoom(xsgdata, num, 0xCC00, -1, &sNeeded, &sAvailable);
    if (rc == 0) {
        rc = 0;
    }
    return rc;
}

S32 zSaveLoad_CardCheckGamesSingle(S32 num)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_LOAD);
    xVALIDATE_L(1386, ldinst);
    S32 tgtcnt, tgtmax, rc = 0;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    switch (tgtcnt) {
    case 2:
        rc = zSaveLoad_CardCheckGamesSingle_doCheck(ldinst, num);
        if (rc) {
            rc = 1;
        }
        break;
    case 1:
    {
        S32 tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        if (tgtslot != num) {
            rc = 5;
        }
        if (tgtslot ^ num) { DECOMP_FORCEVREGS(0); break; }
        rc = zSaveLoad_CardCheckGamesSingle_doCheck(ldinst, 0);
        break;
    }
    case 0:
        rc = 5;
        break;
    }
    xSGDone(ldinst);
    return rc;
}

S32 zSaveLoad_CardCheckSlotEmpty_hasGame_doCheck(st_XSAVEGAME_DATA* xsgdata, S32 num, S32 game)
{
    S32 rc = 0;
    rc = xSGTgtIsFormat(xsgdata, num);
    xVALIDATE_L(1449, rc);
    if (rc <= 0) {
        return -1;
    }
    rc = xSGTgtSelect(xsgdata, num);
    xVALIDATE_L(1460, rc);
    rc = xSGGameIsEmpty(xsgdata, game);
    xVALIDATE_L(1462, rc);
    if (rc) {
#if IN_OCT05
        S32 bytesNeeded, availOnDisk, neededFiles;
        if (!xSGTgtHaveRoomStartup(xsgdata, num, 0xCC00, game, &bytesNeeded, &availOnDisk, &neededFiles)) {
            rc = 10;
        } else {
            rc = 0;
        }
#else
        rc = 0;
#endif
    }
    else if (rc == 0) {
        rc = 1;
    }
    return rc;
}

S32 zSaveLoad_CardCheckSlotEmpty_hasGame(S32 num, S32 game)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_LOAD);
    xVALIDATE_L(1522, ldinst);
    S32 tgtcnt, tgtmax, rc = 0;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    switch (tgtcnt) {
    case 2:
        rc = zSaveLoad_CardCheckSlotEmpty_hasGame_doCheck(ldinst, num, game);
        if (rc == 10) {
            break;
        }
        if (rc == 0) break;
        rc = 1;
        break;
    case 1:
    {
        S32 tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        if (tgtslot != num) {
            rc = -1;
        }
        if (tgtslot ^ num) { DECOMP_FORCEVREGS(0); break; }
        rc = zSaveLoad_CardCheckSlotEmpty_hasGame_doCheck(ldinst, 0, game);
        break;
    }
    case 0:
        rc = -1;
        break;
    }
    xSGDone(ldinst);
    return rc;
}

S32 zSaveLoad_CardCheckSlotOverwrite_Free(S32 num, S32 game)
{
    S32 result = zSaveLoad_CardCheckSlotEmpty_hasGame(num, game);
    switch (result) {
    case -1:
        return result;
    case 0:
        return 1;
    case 1:
        return 0;
    case 10:
        return 10;
    default:
        xFAIL_L(1610);
        return 0;
    }
}

S32 zSaveLoad_CardCheck(S32 cardNumber, S32 mode)
{
    xASSERT_L(1620, cardNumber != -1);
    S32 result, cardResult = zSaveLoad_CardCheckSingle(cardNumber);
#if RAT || ROTU
    if (zSaveLoad_CardCount() == 0)
        currentCard = -1;
    else
        currentCard = cardNumber;
#endif
#if IN2_OCT21
    if (cardResult == 9)
        currentCard = cardNumber;
#endif
    while (cardResult == 0) {
        badCard = TRUE;
        result = zSaveLoad_CardPrompt(mode);
#if RAT || ROTU
        if (result == 2 || result == 4 || result == 3 || result == 14) {
            return result;
        }
#else
        if (result == 2 || result == 4) {
            return 2;
        }
#endif
        xASSERT_L(1640, cardNumber != -1);
        cardResult = zSaveLoad_CardCheckSingle(cardNumber);
        xASSERT_L(1642, cardNumber != -1);
#if RAT || ROTU
        if (zSaveLoad_CardCount() == 0)
            currentCard = -1;
        else {
            if (cardResult == 0)
                cardResult = zSaveLoad_CardCheckSingle(cardNumber);
            currentCard = cardNumber;
        }
#endif
#if IN2_OCT21
        if (cardResult == 9 && zSaveLoad_CardCount() == 0)
            currentCard = cardNumber;
#endif
    }
    if (cardResult == 9) {
        return 9;
    }
#if RAT || ROTU
    if (result == 13) {
        if (cardResult == 1) {
            return 1;
        }
        return result;
    }
#endif
    return 1;
}

S32 zSaveLoad_CardCheckFormatted(S32 cardNumber, S32 mode)
{
    S32 result;
#if RAT || ROTU
    while ((result = zSaveLoad_CardCheckFormattedSingle(cardNumber)) != 1) {
        badCard = TRUE;
        if (result == -1 || result == 7) {
            return result;
        }
        result = zSaveLoad_CardPromptFormat(mode);
        if (result == 2 || result == 4 || result == 14 || result == 13) {
            return result;
        }
#else
    while (zSaveLoad_CardCheckFormattedSingle(cardNumber) != 1) {
        badCard = TRUE;
        result = zSaveLoad_CardCheckFormattedSingle(cardNumber);
        if (result == -1) {
            return -1;
        }
        if (result == 7) {
            return 7;
        }
        result = zSaveLoad_CardPromptFormat(mode);
        if (result == 2 || result == 4) {
            return 2;
        }
#endif
        sAccessType = 3;
        result = format(cardNumber, mode);
#if !RAT && !ROTU && !IN_OCT05
        sAccessType = 2;
#endif
        if (result != 1) {
            return result;
        }
        return 11;
    }
    return 1;
}

S32 zSaveLoad_CardCheckValid(S32 cardNumber, S32 mode)
{
    if (mode == 1) {
        return zSaveLoad_CardCheckGames(cardNumber, mode);
    }
    return zSaveLoad_CardCheckSpace(cardNumber, mode);
}

S32 zSaveLoad_CardCheckSpace(S32 cardNumber, S32 mode)
{
#if RAT || ROTU
    S32 result = zSaveLoad_CardCheckSpaceSingle(cardNumber);
    while (result != 1 && result != 3) {
#elif IN_JUL19
    S32 result;
    while (zSaveLoad_CardCheckSpaceSingle(cardNumber) != 1) {
#else
    S32 result = zSaveLoad_CardCheckSpaceSingle(cardNumber);
    while (result != 1) {
#endif
        badCard = TRUE;
        S32 tmp = zSaveLoad_CardCheckSpaceSingle(cardNumber);
        if (tmp == -1 || tmp == 6 || tmp == 5) {
            return tmp;
        }
        result = zSaveLoad_CardPromptSpace(mode);
        xASSERT_L(1749, cardNumber != -1);
#if RAT || ROTU
        if (result == 13) {
            result = zSaveLoad_CardCheckSpaceSingle(cardNumber);
        }
        if (result == 2 || result == 4 || result == 14) {
            return result;
        }
#else
        if (result == 2 || result == 4) {
            return 2;
        }
#endif
    }
#if RAT || ROTU
    return result;
#else
    return 1;
#endif
}

S32 zSaveLoad_CardCheckGames(S32 cardNumber, S32 mode)
{
    S32 result = zSaveLoad_CardCheckGamesSingle(cardNumber);
#if RAT || ROTU
    while (result != 1 && result != 3) {
#else
    while (result != 1) {
#endif
        badCard = TRUE;
        S32 tmp = zSaveLoad_CardCheckGamesSingle(cardNumber);
        if (tmp == -1 || tmp == 6 || tmp == 5) {
            return tmp;
        }
        result = zSaveLoad_CardPromptGames(mode);
        xASSERT_L(1774, cardNumber != -1);
#if RAT || ROTU
        if (result == 13) {
            result = zSaveLoad_CardCheckGamesSingle(cardNumber);
        }
        if (result == 2 || result == 4 || result == 14) {
            return result;
        }
#else
        if (result == 2 || result == 4) {
            return 2;
        }
#endif
    }
#if RAT || ROTU
    return result;
#else
    return 1;
#endif
}

S32 zSaveLoad_CardCheckGameSlot(S32 cardNumber, S32 gameNumber, S32 mode)
{
    if (mode == 1) {
#if RAT || ROTU
        return zSaveLoad_CardCheckSlotEmpty(cardNumber, gameNumber, mode);
#else
        return zSaveLoad_CardCheckSlotEmpty(cardNumber, gameNumber);
#endif
    }
    return zSaveLoad_CardCheckSlotOverwrite(cardNumber, gameNumber);
}

#if RAT || ROTU
S32 zSaveLoad_CardCheckSlotEmpty(S32 cardNumber, S32 gameNumber, S32 mode)
#else
S32 zSaveLoad_CardCheckSlotEmpty(S32 cardNumber, S32 gameNumber)
#endif
{
#if RAT || ROTU
    S32 result = zSaveLoad_CardCheckSlotEmpty_hasGame(cardNumber, gameNumber);
    while (result != 1 && result != 3) {
#elif IN_JUL19
    S32 result;
    while (zSaveLoad_CardCheckSlotEmpty_hasGame(cardNumber, gameNumber) != 1) {
#else
    S32 result = zSaveLoad_CardCheckSlotEmpty_hasGame(cardNumber, gameNumber);
    while (result != 1) {
#endif
        result = zSaveLoad_CardCheckSlotEmpty_hasGame(cardNumber, gameNumber);
#if IN_JUL19
        if (result == -1) {
            return -1;
        }
#else
        if (result == -1 || result == 6) {
            return result;
        }
#endif
#if RAT || ROTU
        result = zSaveLoad_CardPromptGameSlotEmpty(mode);
        if (result == 2 || result == 4 || result == 14) {
            return result;
        }
#else
        result = zSaveLoad_CardPromptGameSlotEmpty();
        if (result == 2 || result == 4) {
            return 2;
        }
#endif
    }
#if RAT || ROTU
    return result;
#else
    return 1;
#endif
}

S32 zSaveLoad_CardCheckSlotOverwrite(S32 cardNumber, S32 gameNumber)
{
    S32 result = zSaveLoad_CardCheckSlotOverwrite_Free(cardNumber, gameNumber);
    DECOMP_FORCEREGISTER(cardNumber);
    DECOMP_FORCEREGISTER(gameNumber);
    while (result != 1 || result == 10) {
        if (result == -1 || result == 10) {
#if IN_OCT05
            if (result == 10) {
                zSaveLoad_CardPromptSpace(0);
            }
#endif
            return result;
        }
#if RAT || ROTU
        result = zSaveLoad_CardPromptOverwrite();
#else
        if (IsValidName(zSaveLoadGameTable[gameNumber].label)) {
            result = zSaveLoad_CardPromptOverwrite();
        } else {
            result = zSaveLoad_CardPromptOverwriteDamaged();
        }
#endif
        if (result == 5)
            return result;
        if (result != 2 && result != 4)
            break;
        return 2;
    }
    return 1;
}

S32 zSaveLoad_CardPick(S32 mode)
{
    S32 result = 0, done;
    bool formatDone;
    currentCard = -1; saveLoadPromptSel = -1; done = SL_FALSE;

    formatDone = false;
#if IN_OCT05
    zSaveLoad_UIEvent(SL_UI_SV_MC_1, eEventUIFocusOff);
    zSaveLoad_UIEvent(SL_UI_SV_MC_2, eEventUIFocusOff);
#endif
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventVisible);
#if IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_1 : SL_UI_SV_MC_1, eEventUIFocusOn_Select);
#else
    if (prevSelectCard >= 0) {
        zSaveLoad_UIEvent(prevSelectCard + SL_UI_SV_MC_1, eEventUIFocusOn_Select);
        prevSelectCard = -1;
    } else {
        zSaveLoad_UIEvent(SL_UI_SV_MC_1, eEventUIFocusOn_Select);
    }
#endif

    while (done == SL_FALSE && saveLoadPromptSel == -1) {
        if (currentCard != -1) {
#if IN_JUL19
            zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff_Unselect);
#else
            zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);
            zSaveLoad_UIEvent(currentCard + SL_UI_LD_MC_1, eEventUIUnselect);
            prevSelectCard = currentCard;
#endif

            S32 oldCurrentCard = currentCard;
            done = zSaveLoad_CardCheck(currentCard, mode);
            switch (done) {
            case 2:
#if RAT || ROTU
            case 3:
            case 4:
            case 13:
            case 14:
#endif
                currentCard = -1;
                saveLoadPromptSel = -1;
                continue;
            case -1:
                saveLoadPromptSel = -1; done = SL_FALSE;
                continue;
            case 9:
#if RAT || ROTU
                done = zSaveLoad_CardWrongDeviceErrorPrompt(mode);
                xASSERT_L(1951, currentCard != -1);
                currentCard = oldCurrentCard;
#else
                zSaveLoad_CardWrongDeviceErrorPrompt(mode);
                done = SL_FALSE;
#if IN_JUL19
                currentCard = -1;
                EnablePSH();
                zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_1 : SL_UI_SV_MC_1, eEventUIFocusOn_Select);
#elif IN_OCT05
                zSaveLoad_UIEvent(SL_UI_SV_MC_1, eEventUIFocusOff);
                zSaveLoad_UIEvent(SL_UI_SV_MC_2, eEventUIFocusOff);
#endif
#endif
#if !IN_JUL19
                if (currentCard >= 0)
                    zSaveLoad_UIEvent(currentCard + SL_UI_SV_MC_1, eEventUIFocusOn_Select);
                else
                    zSaveLoad_UIEvent(SL_UI_SV_MC_1, eEventUIFocusOn_Select);
#if !RAT && !ROTU
                currentCard = -1;
#endif
#endif
                saveLoadPromptSel = -1;
#if RAT || ROTU
                if (done != 13) {
                    currentCard = -1;
                }
                if (done != 14 && done != 4) {
                    done = SL_FALSE;
                }
#endif
                xASSERT_L(1970, !(done == SL_FALSE && currentCard == -1 && saveLoadPromptSel == -1));
                continue;
#if RAT || ROTU
            case 0:
                xASSERT_L(1973, !(done == SL_FALSE && currentCard == -1 && saveLoadPromptSel == -1));
                break;
#endif
            }

            if (!(mode == 1 && false)) {
                done = zSaveLoad_CardCheckFormatted(currentCard, mode);
                switch (done) {
                case 5:
#if RAT || ROTU
                case 13:
                    done = SL_FALSE;
                    if (saveLoadPromptSel == 3 || saveLoadPromptSel == 13) {
                        saveLoadPromptSel = -1;
                        continue;
                    }
#else
                    done = SL_FALSE;
                    if (saveLoadPromptSel == 3) {
                        saveLoadPromptSel = -1;
                        continue;
                    }
#endif
                    if (saveLoadPromptSel == 4) {
                        currentCard = -1;
                        return -1;
                    }
                    xASSERT_L(2003, !(done == SL_FALSE && currentCard == -1 && saveLoadPromptSel == -1));
                    break;
                case 6:
#if IN_SEP12 || IN_SEP13 || IN_JUL19
                    saveLoadPromptSel = -1; done = SL_FALSE;
#else
                    saveLoadPromptSel = -1; done = 6;
                    currentCard = -1;
#endif
                    continue;
                case 7:
#if RAT || ROTU
                    done = zSaveLoad_CardDamagedErrorPrompt(mode);
                    if (done == 13) {
                        done = SL_FALSE;
                    }
                    saveLoadPromptSel = -1;
#else
                    zSaveLoad_CardDamagedErrorPrompt(mode);
                    saveLoadPromptSel = -1;
                    done = -1;
#endif
                    xASSERT_L(2022, !(done == SL_FALSE && currentCard == -1 && saveLoadPromptSel == -1));
                    continue;
#if RAT || ROTU
                case 2:
                case 3:
                case 4:
                case 14:
                    saveLoadPromptSel = -1;
                    if (done == 2 && gSysMessageManager_active)
                        done = SL_FALSE;
                    else
                        currentCard = -1;
#else
                case 2:
                case 4:
                    currentCard = -1;
                    saveLoadPromptSel = -1;
#endif
                    xASSERT_L(2040, !(done == SL_FALSE && currentCard == -1 && saveLoadPromptSel == -1));
                    continue;
                case -1:
                    saveLoadPromptSel = -1;
                    done = SL_FALSE;
#if RAT || ROTU
                    if (currentCard == -1)
                        currentCard = oldCurrentCard;
#endif
                    xASSERT_L(2050, !(done == SL_FALSE && currentCard == -1 && saveLoadPromptSel == -1));
                    continue;
                case 11:
#if RAT || ROTU
                    saveLoadPromptSel = -1; formatDone = true;
#endif
                    break;
                }
            }

            done = zSaveLoad_CardCheckValid(currentCard, mode);
            switch (done) {
            case 5:
            case 6:
                done = SL_FALSE;
                saveLoadPromptSel = -1;
                xASSERT_L(2113, !(done == SL_FALSE && currentCard == -1 && saveLoadPromptSel == -1));
                continue;
            case 2:
#if RAT || ROTU
            case 3:
#endif
            case 4:
#if RAT || ROTU
            case 14:
#endif
                saveLoadPromptSel = -1;
                currentGame = -1;
                xASSERT_L(2126, !(done == SL_FALSE && currentCard == -1 && saveLoadPromptSel == -1));
                break;
#if !RAT && !ROTU
            case 3:
                break;
#endif
            case -1:
                done = SL_FALSE;
                saveLoadPromptSel = -1;
                xASSERT_L(2133, !(done == SL_FALSE && currentCard == -1 && saveLoadPromptSel == -1));
                continue;
            }
        }
        zSaveLoad_Tick();
    }

    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventInvisible);
#if IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff_Unselect);
#else
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);

    zUI* mc1 = (zUI*)zSceneFindObject(xStrHash("UI SAVE MC 1 TEXT"));
    zUI* mc2 = (zUI*)zSceneFindObject(xStrHash("UI SAVE MC 2 TEXT"));
    if (mc1 && mc1->selected)
        zSaveLoad_UIEvent(SL_UI_LD_MC_1, eEventUIUnselect);
    if (mc2 && mc2->selected) {
        zSaveLoad_UIEvent(SL_UI_LD_MC_2, eEventUIUnselect);
        zSaveLoad_UIEvent(SL_UI_LD_MC_2, eEventUIResetMotion);
    }
#endif

    if (formatDone && done == 1) {
        return 11;
    }
    if (done == 1) {
        return done;
    }
    if (saveLoadPromptSel != -1) {
        return saveLoadPromptSel;
    }
    return done;
}

static bool IsValidName(char* name)
{
#if IN_RETAIL && !IN_SEP16
    if (strcmp(name, "") == 0 || strcmp(name, xTextFindString(xStrHash("UI TXT SAVE DAMAGED SAVE NAME"))) == 0) {
        return false;
    }
#else
    if (strcmp(name, "") == 0) {
        return false;
    }
#endif
#if RAT || ROTU
    if (strcmp(name, xTextFindString(xStrHash("UI TXT SAVE DAMAGED SAVE NAME"))) == 0) {
        return false;
    }
#elif IN_JUL19
    for (S32 i = 0; name[i] != '\0'; i++) {
        if (name[i] >= 'A' && name[i] <= 'z') {
            continue;
        }
        if (name[i] >= '0' && name[i] <= '9') {
            continue;
        }
        if (name[i] == ' ') {
            continue;
        }
        if (name[i] == '!') {
            continue;
        }
        if (name[i] == '.') {
            continue;
        }
        if (name[i] == '\'') {
            continue;
        }
        if (name[i] == ',') {
            continue;
        }
        if (name[i] == '-') {
            continue;
        }
        if (name[i] == '&') {
            continue;
        }
        return false;
    }
#endif
    return true;
}

static void BuildIt(char* build_txt, S32 i)
{
    char date1[32] = {};
    char date2[32];
    char biggerbuf[256] = {};
    char displaySizeUnit[32];

    const char* damaged_save_name = xTextFindString(xStrHash("UI TXT SAVE DAMAGED SAVE NAME"));
#if RAT || ROTU
    const char* empty_save_name = xTextFindString(xStrHash("UI TXT SAVE EMPTY SAVE NAME"));
#endif

    if (!IsValidName(zSaveLoadGameTable[i].label)) {
        strcpy(build_txt, damaged_save_name);
        return;
    }

    strncpy(date1, zSaveLoadGameTable[i].date, 5);
    date1[2] = '/';
    sprintf(biggerbuf, "%s/%c%c", date1, zSaveLoadGameTable[i].date[8], zSaveLoadGameTable[i].date[9]);
    strncpy(date2, biggerbuf, sizeof(date2));
    date2[sizeof(date2) - 1] = '\0';

    memset(displaySizeUnit, 0, sizeof(displaySizeUnit));

#if IN2_SEP15 || (IN_RETAIL && !IN_SEP16)
    xRegion region = xSTGetLocalizationEnum();
    if (zSaveLoadGameTable[i].size == 1) {
        switch (region) {
        case eRegionDE:
#if IN2_SEP15 || IN_OCT05
            strcpy(displaySizeUnit, "BL\201\326CKE");
#else
            strcpy(displaySizeUnit, "BL\326CKE");
#endif
            break;
        case eRegionFR:
            strcpy(displaySizeUnit, "bloc");
            break;
        case eRegionNL:
            strcpy(displaySizeUnit, "blok");
            break;
        default:
            strcpy(displaySizeUnit, "block");
            break;
        }
    } else {
        switch (region) {
        case eRegionDE:
#if IN2_SEP15 || (INCREDIBLES && FRENCH) || (INCREDIBLES && GERMAN) || (INCREDIBLES && JAPANESE)
            strcpy(displaySizeUnit, "BL\201\326CKE");
#else
            strcpy(displaySizeUnit, "BL\326CKE");
#endif
            break;
        case eRegionFR:
            strcpy(displaySizeUnit, "blocs");
            break;
        case eRegionNL:
            strcpy(displaySizeUnit, "blokken");
            break;
#if IN2_SEP15 || (INCREDIBLES && JAPANESE)
        case eRegionJP:
        {
            const char* diskfree = xTextFindString(xStrHash("UI TXT LOAD DISKFREE"));
            if (diskfree) {
                strncpy(displaySizeUnit, diskfree + strlen(diskfree) - 10, 10);
                break;
            }
        }
#endif
        default:
            strcpy(displaySizeUnit, "blocks");
            break;
        }
    }
#elif RAT || ROTU
    if (zMainIsPAL()) {
        if (zSaveLoadGameTable[i].size == 1)
            strcpy(displaySizeUnit, "bloc");
        else
            strcpy(displaySizeUnit, "blocs");
    } else {
        if (zSaveLoadGameTable[i].size == 1)
            strcpy(displaySizeUnit, "block");
        else
            strcpy(displaySizeUnit, "blocks");
    }
#else
    if (zSaveLoadGameTable[i].size == 1)
        strcpy(displaySizeUnit, "block");
    else
        strcpy(displaySizeUnit, "blocks");
#endif

    sprintf(biggerbuf, "%d%%  %s    (%d %s)\n%s", zSaveLoadGameTable[i].progress, date2,
            zSaveLoadGameTable[i].size, displaySizeUnit, zSaveLoadGameTable[i].label);

    strncpy(build_txt, biggerbuf, 128);

    date1[31] = '\0';
}

#if IN_JUL19
void zSaveLoad_BuildName(char* name_txt, S32 idx)
#else
void zSaveLoad_BuildName(char* name_txt, size_t max_len, S32 idx)
#endif
{
    char desired[128], current_name[128];

    xASSERT_L(2331, idx < MAX_GAMESLOTS);

    BuildIt(desired, idx);

    const char* damaged_save_name = xTextFindString(xStrHash("UI TXT SAVE DAMAGED SAVE NAME"));

    S32 counter = 0;
    for (S32 i = 0; i < idx; i++) {
        BuildIt(current_name, i);

        if (strcmp(zSaveLoadGameTable[i].label, zSaveLoadGameTable[idx].label) == 0 &&
            strcmp(current_name, damaged_save_name) != 0) {
            counter++;
        }
    }

    if (counter > 0) {
#if IN_JUL19
        sprintf(name_txt, "%s (%d)", desired, counter);
        name_txt[63] = '\0';
#else
        xASSERT_L(2365, strlen(desired) < max_len-4);
        sprintf(name_txt, "%s (%d)", desired, counter);
        name_txt[max_len] = '\0';
#endif
    } else {
        strcpy(name_txt, desired);
    }
}

#if IN2_SEP15
namespace {

void zSaveLoad_ClearCache()
{
    zUIText* uiTxtSavedGame1 = (zUIText*)zSceneFindObject(xStrHash("UI SAVE SLOT0 TEXT"));
    zUIText* uiTxtSavedGame2 = (zUIText*)zSceneFindObject(xStrHash("UI SAVE SLOT1 TEXT"));
    zUIText* uiTxtSavedGame3 = (zUIText*)zSceneFindObject(xStrHash("UI SAVE SLOT2 TEXT"));

    uiTxtSavedGame1->SetClearLayoutCache(true);
    uiTxtSavedGame2->SetClearLayoutCache(true);
    uiTxtSavedGame3->SetClearLayoutCache(true);
}

} // namespace
#endif

#if RAT || ROTU
S32 zSaveLoad_GameSelect(S32 mode, bool waitInput)
#else
S32 zSaveLoad_GameSelect(S32 mode)
#endif
{
    S32 done = 0;
    badCard = TRUE;

#if IN2_SEP15
    zSaveLoad_ClearCache();
#elif RAT || ROTU
    zUIText* uiTxtSavedGame1 = (zUIText*)zSceneFindObject(xStrHash("UI SAVE SLOT0 TEXT"));
    zUIText* uiTxtSavedGame2 = (zUIText*)zSceneFindObject(xStrHash("UI SAVE SLOT1 TEXT"));
    zUIText* uiTxtSavedGame3 = (zUIText*)zSceneFindObject(xStrHash("UI SAVE SLOT2 TEXT"));

    xASSERT_L(2391, uiTxtSavedGame1);
    xASSERT_L(2392, uiTxtSavedGame2);
    xASSERT_L(2393, uiTxtSavedGame3);

    uiTxtSavedGame1->SetClearLayoutCache(true);
    uiTxtSavedGame2->SetClearLayoutCache(true);
    uiTxtSavedGame3->SetClearLayoutCache(true);
#endif

    while (badCard) {
        currentGame = -1;
        saveLoadPromptSel = -1;

        S32 rc;
        st_XSAVEGAME_DATA* svinst;

        S32 use_tgt = CardtoTgt(currentCard);
#if RAT || ROTU || IN_RETAIL
        if (use_tgt == -1) {
            return 5;
        }
#endif

        S32 emptyCount = 0;

        for (S32 i = 0; i < MAX_GAMESLOTS; i++) {
            svinst = xSGInit(XSG_MODE_LOAD);
            xVALIDATE_L(2421, svinst);

            rc = xSGTgtSelect(svinst, use_tgt);
            xVALIDATE_L(2424, rc);

            if (xSGGameIsEmpty(svinst, i)) {
                const char* empty_string = xTextFindString(xStrHash("UI TXT SAVE EMPTY SAVE NAME"));
                strcpy(zSaveLoadGameTable[i].label, empty_string);
                strcpy(zSaveLoadGameTable[i].date, empty_string);
                zSaveLoadGameTable[i].progress = 0;
                zSaveLoadGameTable[i].size = 0;
                zSaveLoadGameTable[i].thumbIconIndex = -1;
                emptyCount++;
            }

#if !IN_JUL19
            else if (iSGIsGameCorrupt(svinst->isgsess, i)) {
                const char* damaged_string = xTextFindString(xStrHash("UI TXT SAVE DAMAGED SAVE NAME"));
                strcpy(zSaveLoadGameTable[i].label, damaged_string);
                strcpy(zSaveLoadGameTable[i].date, damaged_string);
                zSaveLoadGameTable[i].progress = 0;
                zSaveLoadGameTable[i].size = 0;
                zSaveLoadGameTable[i].thumbIconIndex = -1;
            }
#endif
            else {
                strcpy(zSaveLoadGameTable[i].label, xSGGameLabel(svinst, i));

                if (strcmpi(zSaveLoadGameTable[i].label, zSceneGetLevelName(SCENE_ID_MNU_START)) == 0) {
                    strcpy(zSaveLoadGameTable[i].label,
                           zSceneGetLevelName(IDTAG(globals.sceneStart[0], globals.sceneStart[1], globals.sceneStart[2], globals.sceneStart[3])));
                }

                strcpy(zSaveLoadGameTable[i].date, xSGGameModDate(svinst, i));
                zSaveLoadGameTable[i].progress = xSGGameProgress(svinst, i);
                zSaveLoadGameTable[i].size = xSGGameSize(svinst, i);

                zSaveLoadGameTable[i].size = (zSaveLoadGameTable[i].size + 8191) & ~8191;
                zSaveLoadGameTable[i].size /= 8192;
                zSaveLoadGameTable[i].size += 3;

                zSaveLoadGameTable[i].thumbIconIndex = xSGGameThumbIndex(svinst, i);
                if (strcmpi(zSaveLoadGameTable[i].label, "") == 0) {
                    zSaveLoadGameTable[i].thumbIconIndex = -1;
                }
            }

            rc = xSGDone(svinst);
            xVALIDATE_L(2539, rc);
        }

        zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventVisible);
#if IN_JUL19
        zSaveLoad_UIEvent(SL_UI_SV_SLOT0, eEventUIFocusOn_Select);
#else
        if (prevSelectGame >= 0) {
            zSaveLoad_UIEvent(prevSelectGame + SL_UI_SV_SLOT0, eEventUIFocusOn_Select);
            prevSelectGame = -1;
        } else
            zSaveLoad_UIEvent(SL_UI_SV_SLOT0, eEventUIFocusOn_Select);
#endif
        if (mode == 0) {
            zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE, eEventVisible);
        }
        badCard = FALSE;

#if RAT || ROTU
        if (!waitInput) {
            return 1;
        }
#endif

        while (done == 0 && saveLoadPromptSel == -1) {
            zSaveLoad_Tick();
#if IN_OCT05
            zSaveLoad_poll(4);
#else
            zSaveLoad_poll(3);
#endif

            if (saveLoadPromptSel == 4) {
                done = saveLoadPromptSel;
#if IN_OCT05
                currentGame = -1;
#endif
            }

            if (currentGame != -1) {
#if IN_OCT05
                if (mode == 0) {
                    sAccessType = 2;
                } else if (mode == 1) {
                    sAccessType = 1;
                }
#endif
#if !IN_JUL19
                prevSelectGame = currentGame;
#endif
                done = zSaveLoad_CardCheck(currentCard, mode);
                if (done != 1) {
                    currentGame = -1;
                    badCard = FALSE;
                    if (done == 9) {
                        zSaveLoad_CardWrongDeviceErrorPrompt(mode);
                        done = 9;
                    }
                    break;
                }

                if (!(mode == 1 && false)) {
                    done = zSaveLoad_CardCheckFormatted(currentCard, mode);
                    if (done != 1) {
                        switch (done) {
                        case 5:
                            saveLoadPromptSel = -1; done = 0;
                            break;
                        case 7:
                            done = zSaveLoad_CardDamagedErrorPrompt(mode);
                            done = 7;
                            saveLoadPromptSel = -1;
                            badCard = FALSE;
                            break;
                        case 2:
                            currentGame = -1;
                            badCard = FALSE;
                            break;
                        }
                        continue;
                    }
                }

                done = zSaveLoad_CardCheckValid(currentCard, mode);
                if (done != 1) {
                    switch (done) {
#if RAT || ROTU
                    case 4:
                        break;
#endif
                    case 5:
                    case 6:
                        saveLoadPromptSel = -1; done = 0;
                        continue;
                    case 2:
#if RAT || ROTU
                    case 3:
#endif
                        saveLoadPromptSel = -1;
                        currentGame = -1;
                        badCard = FALSE;
                        continue;
                    }
                }

                if (!badCard) {
                    done = zSaveLoad_CardCheckGameSlot(currentCard, currentGame, mode);
                    if (done != 1) {
                        switch (done) {
#if RAT || ROTU
                        case 3:
                        case 4:
                        case 14:
                            saveLoadPromptSel = -1; done = 4;
                            currentGame = -1;
                            break;
#endif
                        case -1:
                        case 5:
                            saveLoadPromptSel = -1; done = 0;
                            break;
                        case 2:
                            currentGame = -1;
                            done = 12;
#if !IN_JUL19
                            saveLoadPromptSel = -1;
#endif
                            break;
                        default:
                            xFAIL_L(2769);
                            break;
                        }
                    }
                } else {
                    currentGame = -1; done = 0;
#if IN2_SEP15
                    zSaveLoad_ClearCache();
#endif
                }
            }
        }
    }

    if (mode == 1) {
        zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventEnable);
    }
#if IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff_Unselect);
#else
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(true);
#endif

    return done;
}

#if IN_JUL19
DECOMP_FORCEACTIVE("UI AUTOSAVEOK TEXT", "UI AUTOSAVEFAIL TEXT")
#else
static bool preAutoSaving;
bool autosaveErrorHack;

bool zSaveLoadGetPreAutoSave()
{
    return preAutoSaving;
}

void zSaveLoadPreAutoSave(bool onOff)
{
    if (!preAutoSaving && onOff) {
        autosaveErrorHack = false;
    }

    if (preAutoSaving = onOff) {
        ResetButton::DisableReset();
    } else {
        ResetButton::EnableReset();
    }
}

void zSaveLoadAutoSaveUpdate()
{
    xBase* sendTo = NULL;
    if (globals.autoSaveFeature) {
#if !IN2_SEP15
        if (preAutoSaving && xSTGetLocalizationEnum() == eRegionKR) {
            char* list[3] = { "AUTO_SAVE", "AUTO_SAVE_CHANGED", NULL };
            for (S32 i = 0; list[i]; i++) {
                zUITextAsset* asset = (zUITextAsset*)xSTFindAsset(xStrHash(list[i]));
                if (asset->fontSizeW == 16) {
                    asset->fontSizeW = 21;
                    asset->fontSizeH = 21;
                    asset->fontSpacingX = 21;
                    asset->fontSpacingY = 21;
                }
            }
        }
#endif

        if (preAutoSaving) {
            XSGAutoData* autodata = xSGAutoSave_GetCache();
            S32 lastCard = autodata->LastPhysicalSlot();

            if (lastCard >= 0) {
                autoSaveCard = lastCard;

                s32 memSize, sectorSize;
                S32 resultCode = CARDProbeEx(lastCard, &memSize, &sectorSize);
                switch (resultCode) {
                case CARD_RESULT_READY:
                case CARD_RESULT_BUSY:
#if RAT || ROTU
                    return;
                default:
                    autosaveErrorHack = true;
                    zUI_SysMessageID(7, xStrHash("AUTO SAVE FAILED TXT"), false);
#else
                    sendTo = zSceneFindObject(xStrHash("UI AUTO SAVE GROUP"));
                    if (sendTo) {
                        zEntEvent(sendTo, eEventVisible);
                    }
                    break;
                default:
                    autosaveErrorHack = true;
                    sendTo = zSceneFindObject(xStrHash("UI AUTO SAVE GROUP"));
                    if (sendTo) {
                        zEntEvent(sendTo, eEventInvisible);
                    }
                    sendTo = zSceneFindObject(xStrHash("AUTO_SAVE_FAILED"));
                    if (sendTo) {
                        zEntEvent(sendTo, eEventVisible);
                    }
#endif
                    globals.autoSaveFeature = false;
                    zSaveLoadPreAutoSave(false);
                }
            }
        }
    }
}
#endif

S32 zSaveLoad_DoAutoSave()
{
    S32 success = FALSE;
    S32 teststat = TRUE;
    S32 rc = 1;
    en_XSGASYNC_STATUS asstat = XSG_ASTAT_NOOP;
    st_XSAVEGAME_DATA* svinst;

#if !IN_JUL19
    startSceneID = zUIIncrediblesGetAutoSaveStage();
#endif

    XSGAutoData* autodata = xSGAutoSave_GetCache();
    xASSERT_L(3095, autodata);
    if (!autodata) {
        return -1;
    }

    if (!autodata->IsValid()) {
        return -1;
    }

    S32 use_tgt = CardtoTgt(autodata->LastTarget());

    S32 use_game = autodata->LastGame();
#if !IN_JUL19
    S32 lastPhysicalSlot = autodata->LastPhysicalSlot();
#endif

    autodata->Discard();

    svinst = xSGInit(XSG_MODE_SAVE);
    xVALIDATE_L(3115, svinst);
#if !IN_JUL19
    S32 physicalSlot = xSGTgtPhysSlotIdx(svinst, use_tgt);
    if (physicalSlot != lastPhysicalSlot) {
        xASSERT_FMT_L(3121, lastPhysicalSlot == 1 && physicalSlot == 0,
                      "Something is seriously wrong with the target/slot logic... Well, lots of things are wrong with it, but now it won't function correctly");
        use_tgt = 1;
    }
#endif

    xSGTgtSelect(svinst, use_tgt);

    xSGGameSet(svinst, use_game);

    if (!svinst) teststat = FALSE;

    zSceneSave(globals.sceneCur);

    rc = xSGAddSaveClient(svinst, IDTAG('R','O','O','M'), NULL, xSGT_SaveInfoCB, xSGT_SaveProcCB);
    xVALIDATE_L(3137, rc);
    rc = xSGAddSaveClient(svinst, IDTAG('P','R','E','F'), NULL, xSGT_SaveInfoPrefsCB, xSGT_SaveProcPrefsCB);
    xVALIDATE_L(3141, rc);

    rc = xSerial_svgame_register(svinst, XSG_MODE_SAVE);
    xVALIDATE_L(3146, rc);

    U32 progress = zSceneCalcProgress();
    char label[64];
#if IN_JUL19
    const char* area = zSceneGetLevelName(globals.sceneCur->sceneID);
#else
    const char* area = zSceneGetLevelName(startSceneID);
#endif
    xASSERT_L(3153, strlen(area)<64);
    strncpy(label, area, sizeof(label));

    rc = xSGSetup(svinst, use_game, label, progress, 0, zSceneGetLevelIndex());
    xVALIDATE_L(3168, rc);
    if (!rc) {
        teststat = FALSE;
    }

    if (teststat) {
        rc = xSGProcess(svinst);
        if (rc) asstat = xSGAsyncStatus(svinst, 1, NULL);

        S32 testing = xSGGameIsEmpty(svinst, use_game);

        if (!xSGTgtHasGameDir(svinst, use_tgt))
            xVALIDATE_L(3187, rc);
        if (!rc)
            teststat = FALSE;
        else {
            switch (asstat) {
            case XSG_ASTAT_NOOP:
                DBprintf(DBML_TEST, "xSGTest: Bad Save Queue?\n");
                break;
            case XSG_ASTAT_INPROG:
                DBprintf(DBML_TEST, "xSGTest: Save INPROG? blk?\n");
                break;
            case XSG_ASTAT_SUCCESS:
                DBprintf(DBML_TEST, "xSGTest: Saved GameData\n");
                success = TRUE;
                break;
            case XSG_ASTAT_FAILED:
                DBprintf(DBML_TEST, "xSGTest: Bad Save\n");
                success = FALSE;
                break;
            default:
                DBprintf(DBML_TEST, "Unknown ASSTAT (%d)\n", asstat);
                break;
            }
        }
    }

    if (teststat) {
        rc = xSGWrapup(svinst);
        if (!rc) teststat = FALSE;
    }

    rc = xSGDone(svinst);
    xVALIDATE_L(3226, rc);
    if (!rc) teststat = FALSE;

    if (success && teststat) {
        if (autodata) {
            S32 physicalSlot = xSGTgtPhysSlotIdx(svinst, use_tgt);
            autodata->SetCache(use_tgt, use_game, physicalSlot);

            globals.autoSaveFeature = true;
        }

        return 1;
    }

#if !IN_JUL19
    if (autodata) {
        autodata->Discard();
    }

    globals.autoSaveFeature = false;
#endif
    return -1;
}

S32 zSaveLoad_SaveGame()
{
#if !IN_JUL19
    startSceneID = globals.sceneCur->sceneID;
#endif

    S32 success = FALSE;
    S32 teststat = TRUE;
    S32 rc = 1;
    en_XSGASYNC_STATUS asstat = XSG_ASTAT_NOOP;

    st_XSAVEGAME_DATA* svinst = NULL;

    S32 use_tgt = CardtoTgt(currentCard);
    autoSaveCard = currentCard;
    S32 use_game = currentGame;

    svinst = zSaveLoadSGInit(XSG_MODE_SAVE);
    xVALIDATE_L(3275, svinst);
    DECOMP_FORCEREGISTER(rc);

    if (!xSGCheckMemoryCard(svinst, currentCard)) {
        iprintf("\n### Amrit: Ass saved from savegame stupidity!! ###");
        zSaveLoadSGDone(svinst);
        return 8;
    }

    xSGTgtSelect(svinst, use_tgt);
    xSGGameSet(svinst, use_game);

    if (!svinst) {
        teststat = FALSE;
    }

    zSceneSave(globals.sceneCur);

    rc = xSGAddSaveClient(svinst, IDTAG('R','O','O','M'), NULL, xSGT_SaveInfoCB, xSGT_SaveProcCB);
    xVALIDATE_L(3333, rc);

    rc = xSGAddSaveClient(svinst, IDTAG('P','R','E','F'), NULL, xSGT_SaveInfoPrefsCB, xSGT_SaveProcPrefsCB);
    xVALIDATE_L(3336, rc);

    rc = xSerial_svgame_register(svinst, XSG_MODE_SAVE);
    xVALIDATE_L(3341, rc);

    U32 progress = zSceneCalcProgress();
#if RAT || ROTU
    char label[256];
#else
    char label[64];
#endif
#if IN2_SEP15
    const char* area = zSceneGetLevelName(startSceneID == IDTAG('M','N','U','S') ? IDTAG('U','T','0','1') : startSceneID);
#elif IN_JUL19
    const char* area = zSceneGetLevelName(globals.sceneCur->sceneID);
#else
    const char* area = zSceneGetLevelName(startSceneID);
#endif
    xASSERT_L(3348, strlen(area) < 256);
    strncpy(label, area, sizeof(label));

    rc = xSGSetup(svinst, use_game, label, progress, 0, zSceneGetLevelIndex());
    xVALIDATE_L(3363, rc);
    if (!rc) {
        teststat = FALSE;
    }

    en_XSG_WHYFAIL whyFail = XSG_WHYERR_NONE;

    if (teststat) {
        rc = xSGProcess(svinst);
        if (rc) {
            asstat = xSGAsyncStatus(svinst, 1, &whyFail);
        }

        S32 testing = xSGGameIsEmpty(svinst, use_game);

        if (!xSGTgtHasGameDir(svinst, use_tgt))
            xVALIDATE_L(3389, rc);
        if (!rc)
            teststat = FALSE;
        else {
            switch (asstat) {
            case XSG_ASTAT_NOOP:
                DBprintf(DBML_TEST, "xSGTest: Bad Save Queue?\n");
                break;
            case XSG_ASTAT_INPROG:
                DBprintf(DBML_TEST, "xSGTest: Save INPROG? blk?\n");
                break;
            case XSG_ASTAT_SUCCESS:
                DBprintf(DBML_TEST, "xSGTest: Saved GameData\n");
                success = TRUE;
                break;
            case XSG_ASTAT_FAILED:
                DBprintf(DBML_TEST, "xSGTest: Bad Save\n");
                success = FALSE;
                break;
            default:
                DBprintf(DBML_TEST, "Unknown ASSTAT (%d)\n", asstat);
                break;
            }
        }
    }

    if (teststat) {
        rc = xSGWrapup(svinst);
        if (!rc) teststat = FALSE;
    }

    if (!xSGCheckMemoryCard(svinst, currentCard)) {
        iprintf("\n### Amrit: Ass saved from savegame stupidity!! ###");
        zSaveLoadSGDone(svinst);
        return 8;
    }

    rc = zSaveLoadSGDone(svinst);
    xVALIDATE_L(3440, rc);
    if (!rc) teststat = FALSE;

    XSGAutoData* asg = xSGAutoSave_GetCache();
    if (success && teststat) {
        S32 physicalSlot = xSGTgtPhysSlotIdx(svinst, use_tgt);
        asg->SetCache(use_tgt, use_game, physicalSlot);
        globals.autoSaveFeature = true;
        return 1;
    }

    asg->Discard();
    switch (whyFail) {
    case XSG_WHYERR_DAMAGE:
    case XSG_WHYERR_OTHER:
        return 7;
    case XSG_WHYERR_NOCARD:
    case XSG_WHYERR_CARDYANKED:
        return 8;
    }

    return -1;
}

S32 zSaveLoad_LoadGame()
{
#if RAT || ROTU
    const char* damaged_save_name = xTextFindString(xStrHash("UI TXT SAVE DAMAGED SAVE NAME"));
    if (!IsValidName(zSaveLoadGameTable[currentGame].label)) {
        return 7;
    }
#elif IN_OCT05
    const char* damaged_save_name = xTextFindString(xStrHash("UI TXT SAVE DAMAGED SAVE NAME"));
    if (strcmp(zSaveLoadGameTable[currentGame].label, damaged_save_name) == 0) {
        return 7;
    }
#endif

    S32 success = FALSE, teststat = TRUE, rc;
    en_XSGASYNC_STATUS asstat = XSG_ASTAT_NOOP;
    st_XSAVEGAME_DATA* ldinst;

    S32 use_tgt = CardtoTgt(currentCard);
    autoSaveCard = currentCard;
    ldinst = zSaveLoadSGInit(XSG_MODE_LOAD);
    xVALIDATE_L(3511, ldinst);

    rc = xSGTgtSelect(ldinst, use_tgt);
    xVALIDATE_L(3514, rc);

    xSGGameSet(ldinst, currentGame);

    if (!ldinst) {
        teststat = FALSE;
    }

    rc = xSGAddLoadClient(ldinst, IDTAG('R','O','O','M'), NULL, xSGT_LoadLoadCB);
    xVALIDATE_L(3527, rc);
    rc = xSGAddLoadClient(ldinst, IDTAG('P','R','E','F'), NULL, xSGT_LoadPrefsCB);
    xVALIDATE_L(3530, rc);

    rc = xSerial_svgame_register(ldinst, XSG_MODE_LOAD);
    xVALIDATE_L(3535, rc);

    rc = xSGSetup(ldinst);
    xVALIDATE_L(3538, rc);
    if (!rc) {
        teststat = FALSE;
    }

    en_XSG_WHYFAIL whyFail = XSG_WHYERR_NONE;

    if (teststat) {
        rc = xSGProcess(ldinst);
        if (rc) {
            asstat = xSGAsyncStatus(ldinst, 1, &whyFail);
        }
        xVALIDATE_L(3553, rc);
        if (!rc)
            teststat = FALSE;
        else {
            switch (asstat) {
            case XSG_ASTAT_NOOP:
                DBprintf(DBML_TEST, "xSGTest: Bad Load Queue?\n");
                break;
            case XSG_ASTAT_INPROG:
                DBprintf(DBML_TEST, "xSGTest: Load INPROG?!? block?\n");
                break;
            case XSG_ASTAT_SUCCESS:
                DBprintf(DBML_TEST, "xSGTest: Loaded GameData\n");
                success = TRUE;
                break;
            case XSG_ASTAT_FAILED:
                DBprintf(DBML_TEST, "xSGTest: Bad Load\n");
                success = FALSE;
                break;
            default:
                DBprintf(DBML_TEST, "Unknown ASSTAT (%d)\n", asstat);
                break;
            }
        }
    }

    if (teststat) {
        rc = xSGWrapup(ldinst);

        if (rc < 0) {
            whyFail = XSG_WHYERR_OTHER; teststat = FALSE;
        }

        else if (!rc) {
            teststat = FALSE;
        }
    }

    rc = zSaveLoadSGDone(ldinst);
    xVALIDATE_L(3602, rc);
    if (!rc)
        teststat = FALSE;
    XSGAutoData* asg = xSGAutoSave_GetCache();

    if (success && teststat) {
        S32 use_game = currentGame;
        S32 physicalSlot = xSGTgtPhysSlotIdx(ldinst, use_tgt);
        asg->SetCache(use_tgt, use_game, physicalSlot);
        globals.autoSaveFeature = true;
#if RAT || ROTU
        zSceneLoad(globals.sceneCur);
#endif
        return 1;
    }

    asg->Discard();
    switch (whyFail) {
    case XSG_WHYERR_OTHER:
        return 7;
    }

    return -1;
}

U32 zSaveLoad_LoadLoop()
{
    S32 result;
    zSaveLoadInit();
#if !IN_JUL19
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventUIFocusOff);
#if !RAT && !ROTU
    promptActive = false;
#endif
#endif

    sAccessType = 1;
    sIsLoading = true;

    loadState = 0;
#if RAT || ROTU
    saveLoadPromptSel = -1;
#elif IN_OCT05
    currentCard = -1;
#endif
    while (loadState != 6) {
#if !IN_JUL19
        g_promptUserSelection = -1;
#endif
        switch (loadState) {
        case 0:
        {
            bool hasCard = true;
            while (zSaveLoad_CardCount() == 0) {
#if IN_JUL19
                result = zSaveLoad_CardPrompt(1);
#else
                S32 wrongDeviceSlot = iSGCheckForWrongDevice();
                if (wrongDeviceSlot >= 0) {
                    currentCard = wrongDeviceSlot;
                    result = zSaveLoad_CardWrongDeviceErrorPrompt(1);
                    currentCard = -1;
                } else {
#if RAT || ROTU
                    currentCard = -1;
#endif
                    result = zSaveLoad_CardPrompt(1);
                }
#endif

#if RAT || ROTU
                if (result == 2 || result == 4 || result == 3 || result == 13 || result == 14) {
                    loadState = 8;
                    hasCard = false;

                    if (zSaveLoad_CardCount())
                        hasCard = true;
                    else {
                        xASSERT_L(3699, result != SL_CANCEL);
                        if (result == 3 || result == 13)
                            loadState = 0;
                        if (result == 14) {
                            loadState = 12;
                        }
                    }
                    break;
                }
#else
                if (result == 2 || result == 4) {
                    loadState = 8;
                    hasCard = false;
                    break;
                }
#endif
            }
            if (hasCard)
                loadState = 1;
            break;
        }
        case 1:
        {
            S32 tmp = zSaveLoad_CardPick(1);
            switch (tmp) {
#if RAT || ROTU
            case 14:
                if (zSaveLoad_CardCount())
                    loadState = 0;
                else
                    loadState = 12;
                break;
#endif
            case 1:
                loadState = 2;
                break;
            case 4:
                loadState = 8;
                break;
#if IN_SEP12 || IN_SEP13 || IN_JUL19
            case -1:
                loadState = 0;
                break;
            case 0:
            case 2:
                break;
#else
            case -1:
            case 2:
                loadState = 0;
                break;
            default:
                loadState = 0;
                break;
#endif
            }
            break;
        }
        case 2:
        {
#if RAT || ROTU
            S32 tmp = zSaveLoad_GameSelect(1, true);
#else
            S32 tmp = zSaveLoad_GameSelect(1);
#endif
            switch (tmp) {
            case 2:
#if RAT || ROTU
            case 3:
#endif
            case 4:
            case 5:
            case 6:
            case 7:
            case 9:
#if RAT || ROTU
            case 13:
            case 14:
#endif
#if IN_SEP12 || IN_SEP13 || IN_JUL19
                loadState = 1;
#else
                loadState = 0;
#endif
#if IN_OCT05
                currentCard = -1;
#endif
#if IN_JUL19
                zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff_Unselect_Invisible);
#else
                zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff);
                zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventInvisible);
                UnselectGameSlot(false);
#endif
#if RAT || ROTU
                if (zSaveLoad_CardCount() == 0 && (tmp == 4 || tmp == 14 || tmp == 13)) {
                    loadState = 8;
                }
#endif
                break;
#if !RAT && !ROTU && !IN_JUL19
            case 12:
                break;
#endif
            case 1:
                loadState = 9;
                break;
            case -1:
                zSaveLoad_ErrorPrompt(1);
                loadState = 1;
                break;
            default:
                xFAIL_L(3779);
            }
            break;
        }
        case 8:
#if RAT || ROTU
        case 12:
#endif
            zGameModeSwitch(eGameMode_Title);
            zGameStateSwitch(eTitleState_Start);

            zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventInvisible);
#if IN_JUL19
            zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff_Unselect);
#else
            zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff);
            UnselectGameSlot(false);
#endif

            loadState = 6;
            break;
        case 9:
        {
            S32 result = zSaveLoad_LoadGame();
            switch (result) {
            case 1:
#if RAT || ROTU
                zUI_SysMessage(1, SL_UI_LOAD_COMPLETED, true);
#elif !IN_JUL19
                DisplayPrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, SL_UI_LOAD_COMPLETED, false);
                HidePrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, true);
#endif

                zGameModeSwitch(eGameMode_Game);
                zGameStateSwitch(eGameState_FirstTime);
                loadState = 6;
#if IN_JUL19
                zUIIncrediblesSetUpdateUnlock();
#endif
                globals.autoSaveFeature = true;
                break;
            case 7:
#if RAT || ROTU
                loadState = 2;
                zSaveLoad_DamagedSaveGameErrorPrompt(1);
#elif IN_JUL19
                zSaveLoad_DamagedSaveGameErrorPrompt(1);
                loadState = 1;
#else
                zSaveLoad_DamagedSaveGameErrorPrompt(1);
                loadState = 2;
#endif
                saveLoadPromptSel = -1;
                break;
            default:
#if RAT || ROTU
                loadState = 0;

                zSaveLoad_ErrorPrompt(1);

                currentCard = -1;
                zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
                zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
                UnselectGameSlot(false);
                zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
#else
                zSaveLoad_ErrorPrompt(1);
                loadState = 1;
#endif

                saveLoadPromptSel = -1;
            }
            break;
        }
#if !RAT && !ROTU
        case 6:
            break;
#endif
        }
    }

#if RAT || ROTU || IN_RETAIL
    if (globals.autoSaveFeature) {
        XSGAutoData* autodata = xSGAutoSave_GetCache();
        if (autodata) {
            autodata->Refresh();
        }
    }
#endif

#if RAT || ROTU
    sAccessType = 0;
#endif
#if !IN_JUL19
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventUIFocusOn);
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventPadPressTriangle);
#endif

    return IDTAG(sceneRead[0], sceneRead[1], sceneRead[2], sceneRead[3]);
}

U32 zSaveLoad_SaveLoop()
{
    zSaveLoadInit();
#if !IN_JUL19
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventUIFocusOff);
#if RAT || ROTU
    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
#else
    promptActive = false;
#endif
#endif

    S32 result;
    sIsLoading = false;
    saveSuccess = FALSE;

#if RAT || ROTU
    saveLoadPromptSel = -1;
#endif
    saveState = 0;
#if IN_OCT05
    currentCard = -1;
#endif
    while (saveState != 6) {
#if !IN_JUL19
        g_promptUserSelection = -1;
#endif
        switch (saveState) {
        case 0:
        {
            bool hasCard = true;
            while (zSaveLoad_CardCount() == 0) {
#if IN_JUL19
                result = zSaveLoad_CardPrompt(0);
#else
                S32 wrongDeviceSlot = iSGCheckForWrongDevice();
                if (wrongDeviceSlot >= 0) {
                    currentCard = wrongDeviceSlot;
#if RAT || ROTU
                    result = zSaveLoad_CardWrongDeviceErrorPrompt(0);
#else
                    result = zSaveLoad_CardWrongDeviceErrorPrompt(1);
#endif
                    currentCard = -1;
                } else
                    result = zSaveLoad_CardPrompt(0);
#endif
#if RAT || ROTU
                if (result == 2 || result == 4 || result == 3 || result == 13) {
                    if (zSaveLoad_CardCount()) {
                        hasCard = true;
                        break;
                    } else {
                        xASSERT_L(3933, result != SL_CANCEL);
                        if (result == 4) {
                            saveState = 6;
                            gGameMode = eGameMode_Pause;
                        }
                        hasCard = false;
                        break;
                    }
                } else if (result == 14) {
                    saveState = 12;
                    hasCard = false;
                    break;
                }
#else
                if (result == 2 || result == 4) {
                    saveState = 6;
                    gGameMode = eGameMode_Pause;
                    hasCard = false;
                    break;
                }
#endif
            }
            if (hasCard)
                saveState = 1;
            break;
        }
        case 1:
        {
            S32 tmp = zSaveLoad_CardPick(0);
            switch (tmp) {
#if RAT || ROTU
            case 14:
                saveState = 12;
                break;
#endif
            case 1:
                saveState = 2;
                break;
            case 4:
                if (globals.sceneCur->sceneID != SCENE_ID_MNU_START) {
                    saveState = 6;
                    gGameMode = eGameMode_Pause;
                    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
#if IN_JUL19
                    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff_Unselect);
#else
                    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
                    UnselectGameSlot(false);
#endif
                } else {
                    saveState = 11;
                }
                break;
            case 11:
#if RAT || ROTU
                zUI_SysMessageID(1, xStrHash("UI TXT FORMAT COMPLETED"), true);
#endif
                saveState = 10;
                currentGame = 0;
                break;
#if RAT || ROTU
            case 3:
                if (zSaveLoad_CardCount() == 0)
                    saveState = 0;
                break;
#endif
            default:
                saveState = 0;
                break;
            }
            break;
        }
        case 2:
        {
#if !IN_OCT05
            sAccessType = 2;
#endif
#if RAT || ROTU
            S32 tmp = zSaveLoad_GameSelect(0, true);
#else
            S32 tmp = zSaveLoad_GameSelect(0);
#endif
            switch (tmp) {
            case 2:
#if RAT || ROTU
            case 3:
#endif
            case 4:
            case 5:
            case 6:
            case 7:
            case 9:
#if RAT || ROTU
            case 13:
            case 14:
#endif
#if IN_JUL19
                saveState = 1;
                zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff_Unselect_Invisible);
#else
                saveState = 0;
                currentCard = -1;
                zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
                zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
                UnselectGameSlot(false);
#endif
                zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
#if RAT || ROTU
                if (zSaveLoad_CardCount() == 0 && (tmp == 4 || tmp == 13)) {
                    saveState = 11;
                }
                if (tmp == 14)
                    saveState = 12;
#endif
                break;
            case 1:
                saveState = 10;
                break;
            case -1:
                zSaveLoad_ErrorPrompt(0);
                saveState = 1;
                break;
            case 12:
                break;
#if !IN_JUL19 && !IN_OCT05
            case 11:
                saveState = 10;
                currentGame = 0;
                break;
#endif
            default:
                xFAIL_L(4073);
            }
            break;
        }
        case 11:
#if RAT || ROTU
        case 12:
#endif
            if (globals.sceneCur->sceneID != SCENE_ID_MNU_START) {
#if RAT || ROTU
                gGameMode = eGameMode_Pause;
                zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
                zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
                UnselectGameSlot(false);
#else
                zGameModeSwitch(eGameMode_Game);
                zGameStateSwitch(eGameState_Play);
#endif
            } else {
                zGameModeSwitch(eGameMode_Title);
                zGameStateSwitch(eTitleState_Start);
                xBase* sendTo = NULL;
                zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventInvisible);
#if IN_JUL19
                zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff_Unselect);
#else
                zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff);
                UnselectGameSlot(false);
#endif
#if ROTU
                if (saveState == 12) {
                    pUICustomNewGameManager->HandleEvent(NULL, eEventUISysMessageActionDeclined, NULL, NULL, 0);
                }
#endif
            }
            saveState = 6;
            break;
        case 10:
        {
#if RAT || ROTU
            sAccessType = 2;
            S32 oldGame = currentGame;

            ResetButton::DisableReset();
#endif

            result = zSaveLoad_SaveGame();

#if RAT || ROTU
            ResetButton::EnableReset();
            iTRC_CHECK_L(4120);
#endif

            if (result == 1) {
#if RAT || ROTU
                globals.autoSaveFeature = true;

                zSaveLoad_CardCheckValid(currentCard, 0);

                zSaveLoad_GameSelect(0, false);
                zSaveLoad_UIEvent(SL_UI_SV_SLOT0, eEventUIFocusOff_Unselect);
                zSaveLoad_UIEvent(SL_UI_SV_SLOT1, eEventUIFocusOff_Unselect);
                zSaveLoad_UIEvent(SL_UI_SV_SLOT2, eEventUIFocusOff_Unselect);
                zUIText* uiTxtSavedGame1 = (zUIText*)zSceneFindObject(xStrHash("UI SAVE SLOT0 TEXT"));
                zUIText* uiTxtSavedGame2 = (zUIText*)zSceneFindObject(xStrHash("UI SAVE SLOT1 TEXT"));
                zUIText* uiTxtSavedGame3 = (zUIText*)zSceneFindObject(xStrHash("UI SAVE SLOT2 TEXT"));

                xASSERT_L(4138, uiTxtSavedGame1);
                xASSERT_L(4139, uiTxtSavedGame2);
                xASSERT_L(4140, uiTxtSavedGame3);

                uiTxtSavedGame1->SetClearLayoutCache(true);
                uiTxtSavedGame2->SetClearLayoutCache(true);
                uiTxtSavedGame3->SetClearLayoutCache(true);
#endif

                gGameMode = eGameMode_Pause;
                zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
#if RAT || ROTU
                zUI_SysMessage(1, SL_UI_SAVE_COMPLETED, true);

                saveSuccess = TRUE;
#else
                saveState = 1;
                saveSuccess = TRUE;
#if IN_JUL19
                DisplayPrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, SL_UI_SAVE_COMPLETED, true);
#else
                DisplayPrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, SL_UI_SAVE_COMPLETED, false);
#endif
                HidePrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, true);
#endif
                saveLoadPromptSel = -1;
                if (globals.sceneCur->sceneID == SCENE_ID_MNU_START) {
#if RAT || ROTU
                    zSceneSetLastSceneID(globals.sceneCur->sceneID);

                    saveState = 1;
                    xBase* sendTo = zSceneFindObject(xStrHash("UI NEW GAME CONTROLLER"));
                    zEntEvent(sendTo, eEventUISignalSwitchScreens);

                    goto refresh;
#else
                    xBase* sendTo = zSceneFindObject(xStrHash("UI CREATESAVE CONTROLLER"));
                    zEntEvent(sendTo, eEventUISignalSwitchScreens);
                    return saveSuccess;
#endif
                } else {
#if RAT || ROTU
                    saveState = 2;
                    prevSelectGame = oldGame;
#else
                    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
#endif
                }
                break;
            }

#if RAT || ROTU
            saveState = 0;
#endif

            switch (result) {
            case 7:
                zSaveLoad_SaveDamagedErrorPrompt(0);
                break;
            case 8:
                zSaveLoad_CardYankedErrorPrompt(0);
                break;
            case 10:
                zSaveLoad_CardPromptSpace(0);
                break;
            case 9:
            default:
                zSaveLoad_ErrorPrompt(0);
                break;
            }

#if RAT || ROTU
            currentCard = -1;
            zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
            zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
            UnselectGameSlot(false);
            zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
#else
            saveState = 1;
#if IN_OCT05
            zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
            zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
            if (currentGame >= 0) {
                zSaveLoad_UIEvent(currentGame + SL_UI_SV_SLOT0, eEventUIFocusOff);
            }
#endif
#endif
            break;
        }
        case 6:
            break;
        }
    }

    sAccessType = 0;
#if !IN_JUL19
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventUIFocusOn);
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventPadPressTriangle);
#endif

#if RAT || ROTU
refresh:
#endif
#if RAT || ROTU || IN_RETAIL
    if (globals.autoSaveFeature) {
        XSGAutoData* autodata = xSGAutoSave_GetCache();
        if (autodata) {
            autodata->Refresh();
        }
    }
#endif

    return saveSuccess;
}

void zSaveLoad_DispatchCB(U32 dispatchEvent, const F32* toParam)
{
    st_XSAVEGAME_DATA* inst = NULL;
    switch (dispatchEvent) {
#if RAT || ROTU
    case eEventDispatcher_SLRetry:
        saveLoadPromptSel = 13;
        break;
    case eEventDispatcher_SLContinue:
        saveLoadPromptSel = 14;
        break;
#endif

    case eEventDispatcher_SLBack:
        saveLoadPromptSel = 4;
        break;
#if !RAT && !ROTU
    case eEventDispatcher_SLRetry:
        saveLoadPromptSel = 3;
        break;
#endif
    case eEventDispatcher_SLCancel:
        xFAIL_L(4254);
        break;

    case eEventDispatcher_SLSelectCard:
        currentCard = toParam[0];
        inst = xSGInit(gGameMode == eGameMode_Save ? XSG_MODE_SAVE : XSG_MODE_LOAD);
        zSaveLoad_CardCheckSpaceSingle_doCheck(inst, currentCard);
        xSGDone(inst);
        break;

    case eEventDispatcher_SLSelectSlot:
        currentGame = toParam[0];
        break;
    case eEventDispatcher_SLOkay:
        saveLoadPromptSel = 3;
        break;
    case eEventDispatcher_UserSelectYes:
        g_promptUserSelection = 0;
        break;
    case eEventDispatcher_UserSelectNo:
        g_promptUserSelection = 1;
        break;
    case eEventDispatcher_UserSelectBack:
        g_promptUserSelection = 2;
        break;
    case eEventDispatcher_UserSelectionReset:
        g_promptUserSelection = -1;
        break;
#if !RAT && !ROTU && !IN_JUL19
    case eEventDispatcher_PromptExiting:
        promptExiting = true;
        break;
    case eEventDispatcher_LoadSavePromptDead:
        promptExiting = false;
        promptActive = false;
        break;
#endif
    }
}

S32 xSGT_SaveInfoCB(void*, st_XSAVEGAME_DATA*, S32* need, S32* most)
{
    S32 slen = 0;

    xVALIDATE_L(4297, need);

    DBprintf(DBML_TEST, "SaveGame Test - Info callback called\n");

    slen = xSGWriteStrLen(currSceneStr);
    *need = slen;
    *most = *need * 2;
    DBprintf(DBML_TEST, "SaveGame Test - Info Requesting %d (max: %d)\n", *need, *most);

    return 1;
}

S32 xSGT_SaveProcCB(void*, st_XSAVEGAME_DATA* xsgdata, st_XSAVEGAME_WRITECONTEXT* wctxt)
{
    S32 amy = 0, sum = 0;

    DBprintf(DBML_TEST, "SaveGame Test - Process callback called\n");

#if IN_JUL19
    strcpy(currSceneStr, xUtil_idtag2string(globals.sceneCur->sceneID));
#else
    strcpy(currSceneStr, xUtil_idtag2string(startSceneID));
#endif

    amy = xSGWriteData(xsgdata, wctxt, currSceneStr, 1, strlen(currSceneStr));

    xVALIDATE_L(4326, amy == (S32)strlen(currSceneStr));
    sum += amy;
    xVALIDATE_L(4328, amy == (S32)strlen(currSceneStr));

    return sum + 1;
}

S32 xSGT_SaveInfoPrefsCB(void*, st_XSAVEGAME_DATA*, S32* need, S32* most)
{
    xVALIDATE_L(4337, need);

    S32 slen = 0;
    slen += sizeof(S32);
    slen += sizeof(F32);
    slen += sizeof(F32);
    slen += sizeof(S32);
    slen += sizeof(S32);
#if RAT || ROTU
    slen += sizeof(S32);
#endif
    *need = slen;
    *most = *need * 2;
    DBprintf(DBML_TEST, "SaveGame Prefs - Info Requesting %d (max: %d)\n", *need, *most);

    return 1;
}

S32 xSGT_SaveProcPrefsCB(void*, st_XSAVEGAME_DATA* xsgdata, st_XSAVEGAME_WRITECONTEXT* wctxt)
{
    S32 amy = 0, sum = 0;
#if RAT || ROTU
    F32 fMusicVolume = xSndMixerGetVolume(xSndMixerFader_MUSIC_GROUP);
    F32 f3DVolume = xSndMixerGetVolume(xSndMixerFader_SFX_GROUP);
#elif IN_JUL19
    F32 fMusicVolume = xSndMgrGetVolume(xSndCat_MUSIC);
    F32 f3DVolume = xSndMgrGetVolume(xSndCat_GAME_3D);
#else
    F32 fMusicVolume = xSndMgrGetUserVolume(xSndCat_MUSIC);
    F32 f3DVolume = xSndMgrGetUserVolume(xSndCat_GAME_3D);
#endif
    DBprintf(DBML_TEST, "SaveGame Prefs - Process callback called\n");

    amy = xSGWriteData(xsgdata, wctxt, (S32*)&gSnd.sndMode);
    sum += amy;
    xVALIDATE_L(4366, amy==1);
    amy = xSGWriteData(xsgdata, wctxt, &fMusicVolume);
    sum += amy;
    xVALIDATE_L(4369, amy==1);
    amy = xSGWriteData(xsgdata, wctxt, &f3DVolume);
    sum += amy;
    xVALIDATE_L(4372, amy==1);
#if RAT || ROTU
    amy = xSGWriteData(xsgdata, wctxt, &globals.option_vibration_p1);
    sum += amy;
    xVALIDATE_L(4375, amy==1);
    amy = xSGWriteData(xsgdata, wctxt, &globals.option_vibration_p2);
#else
    amy = xSGWriteData(xsgdata, wctxt, &globals.option_vibration);
#endif
    sum += amy;
    xVALIDATE_L(4378, amy==1);
    amy = xSGWriteData(xsgdata, wctxt, &globals.option_subtitles);
    sum += amy;
    xVALIDATE_L(4381, amy==1);

    return sum + 1;
}

S32 xSGT_LoadLoadCB(void*, st_XSAVEGAME_DATA* xsgdata, st_XSAVEGAME_READCONTEXT* rctxt, U32, S32)
{
    char bigbuf[32] = {};
    S32 amy = 0, sum = 0, compdiff = 0;

    DBprintf(DBML_TEST, "SaveGame Test - Process callback called\n");

    amy = xSGReadData(xsgdata, rctxt, bigbuf, 1, strlen(currSceneStr));
    sum += amy;
    xVALIDATE_L(4405, amy == (S32)strlen(currSceneStr));

    if (strlen(currSceneStr) != strlen(bigbuf)) {
        compdiff++;
    }
    if (compdiff) DBprintf(DBML_TEST, "GameData Load Comparison Failed\n");
    else DBprintf(DBML_TEST, "GameData Loaded Compared OK\n");

    if (!compdiff) {
        strcpy(sceneRead, bigbuf);
    }

    return !compdiff;
}

S32 xSGT_LoadPrefsCB(void*, st_XSAVEGAME_DATA* xsgdata, st_XSAVEGAME_READCONTEXT* rctxt, U32, S32)
{
    S32 amy = 0, sum = 0, compdiff = 0;
    xSndMode tempSndMode;
    F32 fMusicVol, f3DVol;

    DBprintf(DBML_TEST, "SaveGame Test - Process callback called\n");

#if IN_JUL19
    amy = xSGReadData(xsgdata, rctxt, (S32*)&gSnd.sndMode);
#else
    amy = xSGReadData(xsgdata, rctxt, (S32*)&tempSndMode);
    if (gSnd.sndMode && tempSndMode) {
        gSnd.sndMode = tempSndMode;
    }
#endif

    sum += amy;
    xVALIDATE_L(4453, amy==1);

    amy = xSGReadData(xsgdata, rctxt, &fMusicVol);
    sum += amy;
    xVALIDATE_L(4457, amy==1);
    amy = xSGReadData(xsgdata, rctxt, &f3DVol);
    sum += amy;
    xVALIDATE_L(4460, amy==1);
#if RAT || ROTU
    amy = xSGReadData(xsgdata, rctxt, &globals.option_vibration_p1);
    sum += amy;
    xVALIDATE_L(4463, amy==1);
    amy = xSGReadData(xsgdata, rctxt, &globals.option_vibration_p2);
#else
    amy = xSGReadData(xsgdata, rctxt, &globals.option_vibration);
#endif
    sum += amy;
    xVALIDATE_L(4466, amy==1);
    amy = xSGReadData(xsgdata, rctxt, &globals.option_subtitles);
    sum += amy;
    xVALIDATE_L(4469, amy==1);

#if RAT || ROTU
    xSndMixerSetVolume(xSndMixerFader_MUSIC_GROUP, fMusicVol);
    xSndMixerSetVolume(xSndMixerFader_SFX_GROUP, f3DVol);
#elif IN_JUL19
    xSndMgrSetVolume(xSndCat_MUSIC, fMusicVol);
    xSndMgrSetVolume(xSndCat_GAME_3D, f3DVol);
#else
    xSndMgrSetUserVolume(xSndCat_MUSIC, fMusicVol);
    xSndMgrSetUserVolume(xSndCat_ALL_BUT_MUSIC, f3DVol);
#endif

#if RAT || ROTU
    for (S32 i = 0; i < 4; i++)
        xPadRumbleEnable(i, 0);
    if (globals.option_vibration_p1) {
        S32 padPort = xTRCPadGetPort_Player1();
        if (padPort != -1 && xTRCPadIsPort(padPort, TRC_PadActive))
            xPadRumbleEnable(padPort, 1);
    }
    if (globals.option_vibration_p2) {
        S32 padPort = xTRCPadGetPort_Player2();
        if (padPort != -1 && xTRCPadIsPort(padPort, TRC_PadActive)) {
            xPadRumbleEnable(padPort, 1);
        }
    }
#else
    if (globals.option_vibration) {
        xPadRumbleEnable(globals.currentActivePad, 1);
    } else {
        xPadRumbleEnable(globals.currentActivePad, 0);
    }
#endif
    return !compdiff;
}

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE("i < 3", "i < MAX_GAMESLOTS")
#endif

void zSaveLoad_TriggerAutoSave()
{
#if !IN_JUL19
    if (!zSaveLoadGetPreAutoSave()) {
        return;
    }
#endif
    S32 result = zSaveLoad_DoAutoSave();
#if RAT || ROTU
    if (result < 0) {
        zUI_SysMessageID(7, xStrHash("AUTO SAVE FAILED TXT"), false);
    }
#else
    xBase* sendTo;
    if (result < 0) {
#if IN_JUL19
        sendTo = zSceneFindObject(xStrHash("UI AUTOSAVEFAIL TEXT"));
#else
        sendTo = zSceneFindObject(xStrHash("AUTO_SAVE_FAILED"));
#endif
        if (sendTo) {
            zEntEvent(sendTo, eEventVisible);
        }
#if IN_RETAIL
        globals.autoSaveFeature = false;
#endif
    }
#if IN_JUL19
    sendTo = zSceneFindObject(xStrHash("UI AUTOSAVEOK TEXT"));
#else
    sendTo = zSceneFindObject(xStrHash("UI AUTO SAVE GROUP"));
#endif
    if (sendTo) {
        zEntEvent(sendTo, eEventInvisible);
    }
#endif
#if !IN_JUL19
    zSaveLoadPreAutoSave(false);
#endif
}

#if DEBUG
DECOMP_FORCEACTIVE(
    "\n \n",
    "THIS DM OPERATES ON ONE CARD ONLY.\n IF 2 CARDS ARE INSERTED, WE USE THE FIRST SLOT\n\n",
    "[TRI], [O] - SCROLL\n",
    "CARD STATUS...\n",
    "NO CARD IN EITHER SLOT\n",
    "IS",
    "IS NOT",
    "CARD %s FORMATTED\n",
    "[X] - FORMAT CARD\n",
    "[X] - UNFORMAT CARD\n",
    "NO MODE - ???\n")
#endif
