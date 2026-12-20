#include "xCommon.h"
#include "xTRC.h"

#include "xFile.h"
#include "xFont.h"
#include "xPad.h"
#include "xTextAsset.h"
#include "iDraw.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zMenu.h"
#include "zPad.h"
#include "zPlayer.h"
#include "zScene.h"
#if !RAT && !ROTU
#include "zUIIncredibles.h"
#endif
#include "zVar.h"
#if ROTU
#include "xSpacePartitionTree.h"
#include "xutil.h"
#include "zFrozonePlayer.h"
#include "zMrIncrediblePlayer.h"
#endif

#include <string.h>

#if RAT || ROTU
namespace {
#endif
TRCPadInfo gTrcPad[k_MAX_TRC_PADS];
TRCDiskInfo gTrcDisk;
static const char* k_CONTROLLER_MISSING_MESSAGE;
static const char* k_CONTROLLER_INVALID_MESSAGE;

#if RAT || ROTU
inline void xTRCSwapPads(TRCPadInfo& pad0, TRCPadInfo& pad1)
{
    TRCPadInfo temppad;
    temppad.id = pad0.id;
    temppad.state = pad0.state;
    temppad.padstate = pad0.padstate;
    pad0.id = pad1.id;
    pad0.state = pad1.state;
    pad0.padstate = pad1.padstate;
    pad1.id = temppad.id;
    pad1.state = temppad.state;
    pad1.padstate = temppad.padstate;
}
}

bool xTRCMemCardCheck()
{
    return false;
}

TRCPadInfo& xTRCPadGetNextAvailablePad()
{
    for (S32 i = 0; i < k_MAX_TRC_PADS; i++) {
        if (gTrcPad[i].state == TRC_Unknown) {
            gTrcPad[i].state = TRC_PadInserted;
            gTrcPad[i].padstate = TRC_PadStatePresent;
            return gTrcPad[i];
        }
    }
    xASSERT_FMT_L(118, (0), "No pads available!");
    return gTrcPad[0];
}

S32 xTRCPadGetArrayIdx(S32 port)
{
    for (S32 i = 0; i < k_MAX_TRC_PADS; i++) {
        if (port == gTrcPad[i].id)
            return i;
    }
    xASSERT_FMT_L(129, (0), "No pad id match, return -1 !");
    return -1;
}

// UNUSED (reconstruction)
TRCPadInfo& xTRCPadGetPadFromID(S32 id)
{
    for (S32 i = 0; i < k_MAX_TRC_PADS; i++) {
        if (id == gTrcPad[i].id) {
            return gTrcPad[i];
        }
    }
    xASSERT_FMT((0), "No pad id match, return trc pad 0 !");
    return gTrcPad[0];
}

void xTRCPadRemove(S32 port)
{
    for (S32 i = 0; i < k_MAX_TRC_PADS; i++) {
        if (port == gTrcPad[i].id) {
            if (gTrcPad[i].state == TRC_PadActive || gTrcPad[i].padstate == TRC_PadStateMissingDuringGameplay) {
                gTrcPad[i].state = TRC_PadMissing;
                gTrcPad[i].padstate = TRC_PadStateMissingDuringGameplay;
                DBprintf(DBML_DBG, "\niPadXb:Removed active pad %d", gTrcPad[i].id);
                xTRCSwapPads(gTrcPad[0], gTrcPad[i]);
            } else {
                DBprintf(DBML_DBG, "\niPadXb:Removed pad %d", gTrcPad[i].id);
                gTrcPad[i].id = -1;
                gTrcPad[i].state = TRC_Unknown;
                gTrcPad[i].padstate = TRC_PadStateUnknown;
            }
            return;
        }
    }
}

void xTRCPadRestoreAll()
{
    for (S32 i = 0; i < k_XPAD_MAX; i++) {
        xPad* pad = &mPad[i];
        if (pad->state == ePad_Enabled) {
            xASSERT_L(186, pad->port != -1);
            if (xTRCPadGetPadStatePort(pad->port) == TRC_PadStateMissingDuringGameplay) {
                xTRCPadSetPressed(pad->port, 1, false);
                xTRCPadSetStatePadPort(pad->port, TRC_PadInserted);
                S32 idx = xTRCPadGetArrayIdx(pad->port);
                xTRCUpdate(idx);
            }
        }
    }
}

void xTRCPadSetState(S32 idx, TRCState state)
{
    xASSERT_L(206, idx >= 0 && idx < k_MAX_TRC_PADS);
    gTrcPad[idx].state = state;
}

S32 xTRCPadCount(TRCState state)
{
    S32 counter = 0, startidx = 0;
    while (xTRCPadFindFirst(startidx, state)) {
        counter++;
        startidx++;
    }
    return counter;
}

S32 xTRCPadCount(TRCPadState padstate)
{
    S32 counter = 0, startidx = 0;
    while (xTRCPadFindFirstPadState(startidx, padstate)) {
        counter++;
        startidx++;
    }
    return counter;
}

S32 xTRCPadCountWereActiveTotal()
{
    S32 activecount = xTRCPadCount(TRC_PadActive);
    S32 missingcount = xTRCPadCount(TRC_PadMissing);
    S32 padstatecount = xTRCPadCount(TRC_PadStateMissingDuringGameplay);
    if (padstatecount == 0 && missingcount == 0 && activecount == 0) {
        return 0;
    } else if (activecount == 2 || (activecount == 1 && (missingcount == 1 || padstatecount == 1)) || missingcount == 2 || padstatecount == 2) {
        return 2;
    }
    return 1;
}

void xTRCPadSetStatePadPort(S32 port, TRCState state)
{
    xASSERT_L(296, port >= 0 && port < k_MAX_TRC_PADS);
    for (S32 i = 0; i < k_MAX_TRC_PADS; i++)
        if (port == gTrcPad[i].id)
            gTrcPad[i].state = state;
}

void xTRCPadSetPadStatePort(S32 port, TRCPadState state)
{
    xASSERT_L(304, port >= 0 && port < k_MAX_TRC_PADS);
    for (S32 i = 0; i < k_MAX_TRC_PADS; i++)
        if (port == gTrcPad[i].id)
            gTrcPad[i].padstate = state;
}

bool xTRCPadFindFirst(S32& idx, TRCState state)
{
    xASSERT_L(318, idx > -1);
    S32 i = -1;
    while (idx < k_MAX_TRC_PADS && state != gTrcPad[idx].state) {
        i = ++idx;
    }
    xASSERT_L(324, i >= -1 && i <= k_MAX_TRC_PADS);
    if (i == k_MAX_TRC_PADS || idx >= k_MAX_TRC_PADS) {
        idx = -1;
        return false;
    }
    return true;
}

bool xTRCPadFindFirstPadState(S32& idx, TRCPadState state)
{
    xASSERT_L(337, idx > -1);
    S32 i = -1;
    while (idx < k_MAX_TRC_PADS && state != gTrcPad[idx].padstate) {
        i = ++idx;
    }
    xASSERT_L(343, i >= -1 && i <= k_MAX_TRC_PADS);
    if (i == k_MAX_TRC_PADS || idx >= k_MAX_TRC_PADS) {
        idx = -1;
        return false;
    }
    return true;
}

bool xTRCPadIsIdx(S32 idx, TRCState state)
{
    xASSERT_L(354, idx >= 0 && idx < k_MAX_TRC_PADS);
    return state == gTrcPad[idx].state ? true : false;
}

S32 xTRCPadGetPadPort(S32 idx)
{
    xASSERT_L(360, idx >= 0 && idx < k_MAX_TRC_PADS);
    return gTrcPad[idx].id;
}

TRCState xTRCPadGetStateIdx(S32 idx)
{
    xASSERT_L(366, idx >= 0 && idx < k_MAX_TRC_PADS);
    return gTrcPad[idx].state;
}

TRCState xTRCPadGetStatePort(S32 port)
{
    xASSERT_L(372, port >= 0 && port < k_MAX_TRC_PADS);
    for (S32 i = 0; i < k_MAX_TRC_PADS; i++) {
        if (port == gTrcPad[i].id)
            return gTrcPad[i].state;
    }
    return TRC_Unknown;
}

TRCPadState xTRCPadGetPadStatePort(S32 port)
{
    xASSERT_L(384, port >= 0 && port < k_MAX_TRC_PADS);
    for (S32 i = 0; i < k_MAX_TRC_PADS; i++) {
        if (port == gTrcPad[i].id)
            return gTrcPad[i].padstate;
    }
    return TRC_PadStateUnknown;
}

TRCPadState xTRCPadGetPadStateIdx(S32 idx)
{
    xASSERT_L(395, idx >= 0 && idx < k_MAX_TRC_PADS);
    return gTrcPad[idx].padstate;
}

bool xTRCPadIsPort(S32 port, TRCState state)
{
    for (S32 i = 0; i < k_MAX_TRC_PADS; i++) {
        if (port == gTrcPad[i].id) {
            if (state == gTrcPad[i].state) {
                return true;
            } else
                return false;
        }
    }
    if (state == TRC_Unknown) {
        return true;
    }
    return false;
}

bool xTRCPadGetPadPort(S32& idx, TRCState state)
{
    S32 i = 0;
    while (i < k_MAX_TRC_PADS && state != gTrcPad[i].state) {
        idx = gTrcPad[i++].id;
    }
    xASSERT_L(428, idx >= -1 && idx < k_MAX_TRC_PADS);
    if (i == k_MAX_TRC_PADS) {
        return false;
    }
    idx = gTrcPad[i].id;
    return true;
}

bool xTRCPadPortWasActive(S32 port)
{
    return xTRCPadIsPort(port, TRC_PadActive) || xTRCPadIsPort(port, TRC_PadPreInserted) || xTRCPadGetPadStatePort(port) == TRC_PadStateMissingDuringGameplay;
}

namespace {
bool xTRCIsNextState(S32 i, U32 state)
{
    return (TRCState)state != gTrcPad[i].state && (TRCState)state == gTrcPad[i + 1].state;
}

bool xTRCIsNextPadState(S32 i, U32 state)
{
    return (TRCPadState)state != gTrcPad[i].padstate && (TRCPadState)state == gTrcPad[i + 1].padstate;
}

bool xTRCBabbleSort(bool (*funcShake)(S32, U32), U32 state)
{
    bool babble = false;
    S32 counter = 0;
    do {
        babble = false;
        for (S32 i = 0; i < k_MAX_TRC_PADS - 1; i++) {
            if (funcShake(i, state)) {
                xTRCSwapPads(gTrcPad[i], gTrcPad[i + 1]);
                babble = true;
                counter++;
            }
        }
    } while (babble);
    return counter > 0;
}
}

void xTRCPadReOrder()
{
    xTRCBabbleSort(xTRCIsNextState, TRC_PadActive);
    xTRCBabbleSort(xTRCIsNextState, TRC_PadPreInserted);
    if (!xTRCBabbleSort(xTRCIsNextPadState, TRC_PadStateMissingDuringGameplay))
        xTRCBabbleSort(xTRCIsNextState, TRC_PadMissing);
}

#if ROTU
void xTRCSetCharactersControl(S32 i)
{
    S32 mriPad = zPlayerMRIGetLastUsedPad();
    S32 froPad = zPlayerFROGetLastUsedPad();
    if (mriPad == -1 && froPad == -1) {
        if (globals.sceneCur->sceneID != IDTAG('M','N','U','S')) {
            if (xTRCPadCountWereActiveTotal() == 1) {
                if (CURPLAYERS.GetMrI()->Get_humanPlayer()) {
                    zPlayerMRICreatePartAtPort(-1);
                } else {
                    zPlayerFROCreatePartAtPort(-1);
                }
            } else if (xTRCPadCountWereActiveTotal() == 2) {
                zPlayerMRICreatePartAtPort(-1);
                zPlayerFROCreatePartAtPort(-1);
            }
        }
    } else {
        if (CURPLAYERS.GetMrI()->Get_humanPlayer()) {
            if (!CURPLAYERS.GetMrI()->GetPad() || CURPLAYERS.GetMrI()->GetPad()->GetPadPort() == -1) {
                if (mriPad == gTrcPad[i].id) {
                    zPlayerMRICreatePartAtPort(gTrcPad[i].id);
                } else if (mriPad == -1) {
                    zPlayerMRICreatePartAtPort(-1);
                }
            }
        }
        if (CURPLAYERS.GetFrozone()->Get_humanPlayer()) {
            if (!CURPLAYERS.GetFrozone()->GetPad() || CURPLAYERS.GetFrozone()->GetPad()->GetPadPort() == -1) {
                if (froPad == gTrcPad[i].id) {
                    zPlayerFROCreatePartAtPort(gTrcPad[i].id);
                } else if (froPad == -1) {
                    zPlayerFROCreatePartAtPort(-1);
                }
            }
        }
    }
}
#endif

S32 xTRCPadGetPort_Player1()
{
#if RAT
    if (CURPLAYERS.size() >= 1) {
        zPad* pad = CURPLAYERS[0]->GetPad();
        if (pad)
            return pad->GetPadPort();
    }
#else
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        if (CURPLAYERS[i]->IsUsingLeftHUD()) {
            zPad* pad = CURPLAYERS[i]->GetPad();
            if (pad) {
                return pad->GetPadPort();
            }
            return -1;
        }
    }
#endif
    return -1;
}

S32 xTRCPadGetPort_Player2()
{
#if RAT
    if (CURPLAYERS.size() >= 2) {
        zPad* pad = CURPLAYERS[1]->GetPad();
        if (pad)
            return pad->GetPadPort();
    }
#else
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        if (!CURPLAYERS[i]->IsUsingLeftHUD()) {
            zPad* pad = CURPLAYERS[i]->GetPad();
            if (pad) {
                return pad->GetPadPort();
            }
            return -1;
        }
    }
#endif
    return -1;
}

void xTRCUpdate(S32 i)
{
    for (i = 0; i < k_MAX_TRC_PADS; i++) {
        switch (gTrcPad[i].state) {
        case TRC_PadPreInserted:
            switch (gTrcPad[i].padstate) {
            case TRC_PadStateMissingDuringGameplay:
                // BUG: !pressed & mask, not !(pressed & mask)
                if ((mPad[gTrcPad[i].id].released & k_XPAD_START) || (!mPad[gTrcPad[i].id].pressed & k_XPAD_START)) {
                    gTrcPad[i].state = TRC_PadInserted;
                    mPad[gTrcPad[i].id].pressed = 0;
                    mPad[gTrcPad[i].id].released = 0;
                    xTRCPadReOrder();
                }
                break;
            }
            break;
        case TRC_PadInserted:
            switch (gTrcPad[i].padstate) {
            case TRC_PadStateMissingDuringGameplay:
            {
                gTrcPad[i].state = TRC_PadActive;
                gTrcPad[i].padstate = TRC_PadStatePresent;
                mPad[gTrcPad[i].id].pressed = 0;
                mPad[gTrcPad[i].id].released = 0;
#if ROTU
                xTRCSetCharactersControl(i);
#endif
                S32 padPortP1 = xTRCPadGetPort_Player1();
                S32 padPortP2 = xTRCPadGetPort_Player2();
                if (xTRCPadCountWereActiveTotal() == 1) {
                    if (globals.option_vibration_p1)
                        xPadRumbleEnable(gTrcPad[i].id, TRUE);
                    else
                        xPadRumbleEnable(gTrcPad[i].id, FALSE);
                } else {
                    if (padPortP1 == gTrcPad[i].id) {
                        if (globals.option_vibration_p1)
                            xPadRumbleEnable(gTrcPad[i].id, TRUE);
                        else
                            xPadRumbleEnable(gTrcPad[i].id, FALSE);
                    }
                    if (padPortP2 == gTrcPad[i].id) {
                        if (globals.option_vibration_p2)
                            xPadRumbleEnable(gTrcPad[i].id, TRUE);
                        else
                            xPadRumbleEnable(gTrcPad[i].id, FALSE);
                    }
                }
                xTRCPadReOrder();
                S32 startidx = 0;
                if (!xTRCPadFindFirst(startidx, TRC_PadMissing)) {
                    startidx = 0;
                    if (!xTRCPadFindFirstPadState(startidx, TRC_PadStateMissingDuringGameplay)) {
                        xTRCReset();
                    }
                }
                break;
            }
            case TRC_PadStatePresent:
                break;
            }
            break;
        default:
#if DEBUG || RELEASE
            for (S32 i = 1; i < k_MAX_TRC_PADS; i++) {
            }
#endif
            break;
        }
    }
}

void xTRCPadInsert(S32 i)
{
    if (xTRCPadIsPort(i, TRC_PadMissing)) {
        xTRCPadSetStatePadPort(i, TRC_PadPreInserted);
        DBprintf(DBML_DBG, "\nxTRCPadInsert: Inserted pad %d\n", i);
    }
    else if (xTRCPadIsPort(i, TRC_Unknown)) {
        TRCPadInfo& trcpad = xTRCPadGetNextAvailablePad();
        trcpad.id = i;
    }
}
#else
static const xColor yellow = { 0xFF, 0xE6, 0x00, 0xFF };
#endif

void xTRCInit()
{
    memset(gTrcPad, 0, sizeof(gTrcPad));
    for (S32 i = 0; i < k_MAX_TRC_PADS; i++) {
#if RAT || ROTU
        gTrcPad[i].id = -1;
        gTrcPad[i].state = TRC_Unknown;
        gTrcPad[i].padstate = TRC_PadStateUnknown;
#else
        gTrcPad[i].id = i;
        gTrcPad[i].state = TRC_PadMissing;
#endif
    }
    memset(&gTrcDisk, 0, sizeof(gTrcDisk));
}

void xTRCInitMessages()
{
    k_CONTROLLER_MISSING_MESSAGE = xTextFindString("TRC_CONTROLLER_MISSING");
    k_CONTROLLER_INVALID_MESSAGE = xTextFindString("TRC_CONTROLLER_INVALID");
}

static U32 pad_message_valid()
{
    if (gGameMode == eGameMode_Boot || gGameMode == eGameMode_Intro) {
        return FALSE;
    }
    if (zMenuRunning()) {
        return FALSE;
    }
    if (zGameModeGet() == eGameMode_Save || zGameModeGet() == eGameMode_Load) {
        return TRUE;
    }
    return TRUE;
}

static void render_message(const char* s)
{
#if RAT || ROTU
    xColor yellow = { 0xFF, 0xE6, 0x00, 0xFF };
    xtextbox tb = xtextbox::create(xfont::create(0, NSCREENX(19.0f), NSCREENY(22.0f), 0.0f,
                                                 yellow));
#else
    static xtextbox tb = xtextbox::create(xfont::create(0, NSCREENX(19.0f), NSCREENY(22.0f), 0.0f,
                                                        yellow));
#endif
    tb.set_text(s);
    tb.bounds = screen_bounds;
    tb.bounds.contract(0.1f);
    tb.bounds.h = tb.yextent();
    tb.bounds.y = 0.5f - 0.5f * tb.bounds.h;
    xColor c = { 0x00, 0x00, 0x00, 0xC8 };
#if RAT || ROTU
    U32 mask = iDrawGetFBMSK();
    iDrawSetFBMSK(0);
#endif
    render_fill_rect(tb.font.clip, c);
#if RAT || ROTU
    iDrawSetFBMSK(mask);
#endif
    tb.render();
}

static char composed_message_text[256];
static bool is_controller_message;
static const char* message_text;

void xTRCClearPadMsg()
{
    message_text = NULL;
    composed_message_text[0] = '\0';
}

#if !RAT && !ROTU && !IN_JUL19
static bool ShouldDisplayMessage()
{
    if (!is_controller_message) {
        return true;
    }
    if (!globals.cmgr && !globals.player.ControlOff) {
        return true;
    }
    if (zGameModeGet() == eGameMode_Pause && zUIIncrediblesGetPauseType() == PAUSE_STATS) {
        return true;
    }
    return false;
}
#endif

void xTRCRender()
{
#if RAT || ROTU
    if (!globals.cmgr)
#elif !IN_JUL19
    if (ShouldDisplayMessage())
#endif
        if (composed_message_text[0] != '\0')
            render_message(composed_message_text);
        else if (message_text)
            render_message(message_text);
}

void xTRCReset()
{
    xTRCClearPadMsg();
#if !RAT && !ROTU
    xglobals->dontShowPadMessageDuringLoadingOrCutScene = false;
#endif
}

void xTRCPadGetPressed(TRCState padState, bool& A, bool& B, bool& C, bool& D)
{
    A = B = C = D = false;
    for (S32 k = 0; k < k_XPAD_MAX; k++) {
        if (xTRCPadIsPort(k, padState)) {
            if (mPad[k].pressed & 0x10000) {
                A = true;
            }
            if (mPad[k].pressed & 0x20000) {
                B = true;
            }
            if (mPad[k].pressed & 0x40000) {
                C = true;
            }
            if (mPad[k].pressed & 0x80000) {
                D = true;
            }
        }
    }
}

void xTRCPadSetPressed(S32 port, S32 value, bool reverse)
{
    xASSERT_L(805, port != -1);
    xASSERT_L(806, value > 0);
    if (!reverse)
        mPad[port].pressed |= value;
    else
        mPad[port].pressed &= ~value;
}

static S32 DisplayMessage(S32 port, TRCState state)
{
    S32 display = FALSE;
    switch (state) {
    case TRC_Unknown:
        message_text = NULL;
        break;
    case TRC_PadMissing:
    case TRC_PadInserted:
#if RAT || ROTU
    case TRC_PadPreInserted:
#endif
    {
        if (!pad_message_valid()) {
            return FALSE;
        }
        message_text = k_CONTROLLER_MISSING_MESSAGE;
        U32 len_message_text = strlen(message_text);
        if (len_message_text < sizeof(composed_message_text)) {
            const char* msg = message_text;
            char c;
            while ((c = *msg++) != '\0' && c != '<') {}
            if (c == '\0')
                break;
            U32 sub_len = msg - message_text;
            memcpy(composed_message_text, message_text, sub_len);
            composed_message_text[sub_len - 1] = '1' + port;
            memcpy(composed_message_text + sub_len, &message_text[sub_len + 2], len_message_text - sub_len - 1);
            composed_message_text[len_message_text - 2] = '\0';
        }
        break;
    }
    case TRC_PadInvalidType:
        message_text = k_CONTROLLER_INVALID_MESSAGE;
        break;
    case TRC_DiskNotIdentified:
#if IN_JUL19
        message_text = "Please wait... Checking for the 'The Incredibles' Game Disc.";
#else
        message_text = "{i:k_disk_not_identified}";
#endif
        break;
    case TRC_DiskTrayOpen:
#if IN_JUL19
        message_text = "The Disc Cover is open. If you want to continue the game, please close the Disc Cover.";
#else
        message_text = "{i:k_disk_cover_open}";
#endif
        break;
    case TRC_DiskNoDisk:
#if IN_JUL19
        message_text = "Please insert the 'The Incredibles' Game Disc.";
#else
        message_text = "{i:k_disk_no_disk}";
#endif
        break;
    case TRC_DiskInvalid:
#if IN_JUL19
        message_text = "This is not the 'The Incredibles' Game Disc. Please insert the 'The Incredibles' Game Disc.";
#else
        message_text = "{i:k_disk_wrong_disk}";
#endif
        break;
    case TRC_DiskRetry:
#if IN_JUL19
        message_text = "The Game Disc could not be read. Please read the Nintendo GameCube\x99 Instruction Booklet for more information.";
#else
        message_text = "{i:k_disk_retry}";
#endif
        break;
    case TRC_DiskFatal:
#if IN_JUL19
        message_text = "An error has occurred. Turn the power off and refer to the Nintendo GameCube\x99 Instruction Booklet for further instructions.";
#else
        message_text = "{i:k_disk_fatal}";
#endif
        break;
    default:
        return display;
    }
    display = TRUE;
    return display;
}

#if RAT || ROTU
void xTRCPadDisplayMessage(S32 pad_id, TRCState)
{
    xASSERT_L(923, pad_id >= 0 && pad_id < k_MAX_TRC_PADS);
    if (!globals.NoPadCheck) {
        S32 display_message = DisplayMessage(gTrcPad[pad_id].id, gTrcPad[pad_id].state);
        if (display_message) {
            if (!message_text)
                message_text = "<error text>";
        } else {
            message_text = NULL;
        }
    }
}
#else
void xTRCPad(S32 pad_id, TRCState state)
{
}
#endif

void xTRCDisk(TRCState state)
{
    if (state != TRC_DiskNotIdentified) {
        gTrcDisk.state = state;
        gTrcDisk.id = TRC_DiskIdentified;
    } else {
        gTrcDisk.id = TRC_DiskNotIdentified;
    }
}

#if DEBUG
// UNUSED (reconstruction)
void xTRCStateToStr(TRCState state, char* txt)
{
    switch (state) {
    case TRC_Unknown:
        strcpy(txt, "Unknown");
        break;
    case TRC_PadMissing:
        strcpy(txt, "Missing");
        break;
    case TRC_PadInserted:
        strcpy(txt, "Inserted OK");
        break;
    case TRC_PadInvalidType:
        strcpy(txt, "Invalid Type");
        break;
    case TRC_PadInvalidNoAnalog:
        strcpy(txt, "Invalid Type - No Analog");
        break;
    case TRC_DiskTrayOpen:
        strcpy(txt, "Tray Open");
        break;
    case TRC_DiskTrayClosed:
        strcpy(txt, "Tray Closed OK");
        break;
    case TRC_DiskInvalid:
        strcpy(txt, "Disk Invalid");
        break;
    default:
        strcpy(txt, "** ERROR **");
        break;
    }
}

// UNUSED (reconstruction)
void xTRCDebugCB()
{
    char txt[64];
    for (S32 i = 0; i < k_MAX_TRC_PADS; i++) {
        xTRCStateToStr(gTrcPad[i].state, txt);
        xprintf("Pad ID %d, state is %s\n", gTrcPad[i].id, txt);
    }
    xTRCStateToStr(gTrcDisk.state, txt);
    xprintf("\nDisk state is %s\n", txt);
}
#endif

void render_mem_card_no_space(S32 needed, S32 available, S32 neededFiles, bool enabled)
{
    if (available < 0 && neededFiles != -1 && needed != -1) {
        available = 0;
    }
    bad_card_needed = needed;
    bad_card_available = available;
    const char* error_text = "{i:text_mem_card_no_space}";
    if (neededFiles == 0 && needed > available) {
        error_text = "{i:text_mem_card_no_space_overwrite}";
    }
#if IN_JUL19
    else if (neededFiles > 0 && needed > available) {
        error_text = "{i:text_mem_card_no_space_no_save}";
    }
#elif IN_SEP12 || IN_SEP13
    else if (neededFiles > 0 || needed > available) {
        error_text = "{i:text_mem_card_no_space_no_save}";
    }
#else
    else if (neededFiles > 0 || needed > available || neededFiles == -1) {
        error_text = "{i:text_mem_card_no_space_no_save}";
    }
#endif
#if ROTU && JAPANESE
    if (xSTGetLocalizationEnum() == eRegionJP && neededFiles == 0 && needed <= available) {
        error_text = "{i:text_mem_card_no_space_overwrite}";
    }
#endif
    RenderText(error_text, enabled);
}

void RenderText(const char* text, bool enabled)
{
    xColor c1 = { 0xFF, 0xE6, 0x00, 0xFF };
    static xtextbox tb = xtextbox::create(xfont::create(0, NSCREENX(19.0f), NSCREENY(22.0f), 0.0f,
                                                        c1));
    tb.set_text(enabled ? text : "");
    tb.bounds = screen_bounds;
    tb.bounds.contract(0.1f);
    tb.bounds.h = tb.yextent();
    tb.bounds.y = 0.5f - 0.5f * tb.bounds.h;
    tb.render();
    xColor c2 = { 0x00, 0x00, 0x00, 0x96 };
    if (!enabled)
        render_fill_rect(tb.font.clip, c2);
}
