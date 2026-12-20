#include "xCommon.h"
#include "zUICustomJoinScreenManager.h"

#include "xEvent.h"
#include "xString.h"
#include "xTextAsset.h"
#include "xTRC.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zScene.h"
#include "zUI.h"
#include "zUICustomSysMessage.h"
#include "zUIIncredibles.h"
#include "zUIText.h"
#if ROTU
#include "xPad.h"
#include "xRumbleManager.h"
#include "xSpacePartitionTree.h"
#include "zPad.h"
#include "zPlayer.h"
#include "zUICustomHUD.h"
#endif

zUICustom* pUICustomDropJoinSceneManager;

namespace {
void zSystemEventCB(xBase*, xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventSys_Nope:
#if RAT
        xASSERT_L(27, zUIGetPadPortInitiatedPause() != -1);
        xFAIL_MSG_L(28, "This is invalid for this game, since it is single player");
        break;
    default:
        xASSERT_L(33, 0);
#else
    {
        S32 port = zUIGetPadPortInitiatedPause();
        if (zUIGetActivePlayersAtInitiatedPause() == 2) {
            for (S32 i = 0; i < CURPLAYERS.size(); i++) {
                if (CURPLAYERS[i]->Get_humanPlayer()) {
                    zPad* pad = CURPLAYERS[i]->GetPad();
                    if (port == pad->GetPadPort()) {
                        xRumble::Manager::Get().Clear(pad->GetXPad());
                        zPlayer* other = CURPLAYERS[!i];
                        if (other->Get_defeated()) {
                            CURPLAYERS[i]->MakeHumanPlayer(other->TakePad(), false);
                            other->MakeAIPlayer();
                            if (other->Get_defeated()) {
                                if (other == CURPLAYERS.GetFrozone()) {
                                    zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROStunned);
                                    zEntEvent(pUICustomHUDManager->iconsFRO[eHUDIcon_Stunned], eEventUIHUDPlayerFROStunned);
                                } else {
                                    zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRIStunned);
                                    zEntEvent(pUICustomHUDManager->iconsMRI[eHUDIcon_Stunned], eEventUIHUDPlayerMRIStunned);
                                }
                            }
                        } else {
                            pad->ReleasePad();
                            CURPLAYERS[i]->MakeAIPlayer();
                            if (CURPLAYERS[i]->Get_defeated()) {
                                if (CURPLAYERS[i] == CURPLAYERS.GetFrozone()) {
                                    zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROStunned);
                                    zEntEvent(pUICustomHUDManager->iconsFRO[eHUDIcon_Stunned], eEventUIHUDPlayerFROStunned);
                                } else {
                                    zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRIStunned);
                                    zEntEvent(pUICustomHUDManager->iconsMRI[eHUDIcon_Stunned], eEventUIHUDPlayerMRIStunned);
                                }
                            }
                        }
                        xTRCPadSetStatePadPort(port, TRC_PadInserted);
                        xTRCPadReOrder();
                        if (CURPLAYERS[i]->IsUsingLeftHUD()) {
                            zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDLeftPlayerDrop);
                            S32 vibration = globals.option_vibration_p1;
                            globals.option_vibration_p1 = globals.option_vibration_p2;
                            globals.option_vibration_p2 = vibration;
                        }
                        break;
                    }
                }
            }
        } else {
            for (S32 i = 0; i < CURPLAYERS.size(); i++) {
                if (!CURPLAYERS[i]->Get_humanPlayer()) {
                    CURPLAYERS[i]->MakeHumanPlayerPort(port, !CURPLAYERS[i]->Get_defeated());
                    if (CURPLAYERS[i]->Get_defeated()) {
                        if (CURPLAYERS[i] == CURPLAYERS.GetFrozone()) {
                            zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROStunned);
                            zEntEvent(pUICustomHUDManager->iconsFRO[eHUDIcon_Stunned], eEventUIHUDPlayerFROStunned);
                        } else {
                            zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRIStunned);
                            zEntEvent(pUICustomHUDManager->iconsMRI[eHUDIcon_Stunned], eEventUIHUDPlayerMRIStunned);
                        }
                    }
                    xTRCPadSetStatePadPort(port, TRC_PadActive);
                    xTRCPadReOrder();
                    S32 port1 = xTRCPadGetPort_Player1();
                    S32 port2 = xTRCPadGetPort_Player2();
                    if (port2 == port) {
                        xPadRumbleEnable(port2, globals.option_vibration_p2);
                    } else {
                        xPadRumbleEnable(port1, globals.option_vibration_p1);
                    }
                    break;
                }
            }
        }
        break;
    }
#endif
    }
}

bool bJoinDropActionConfirmed;
#if ROTU
F32 hackTimer;
#endif
} // namespace

zUICustomJoinScreenManager::zUICustomJoinScreenManager(zUI* ui) : zUICustom(ui)
{
    textJoinDrop = NULL;
    textReturn = NULL;
    textPause = NULL;
}

void zUICustomJoinScreenManager::SetDropJoinText(S32 trccount)
{
    if (trccount == 2)
        textJoinDrop->SetText(xTextFindString(xStrHash("UI TXT JOIN DROP TXT")));
    else
        textJoinDrop->SetText(xTextFindString(xStrHash("UI TXT JOIN GAME TXT")));
}

void zUICustomJoinScreenManager::SetLockPauseText(bool value)
{
    textPause->locked = value;
    if (value)
        textPause->current.color.a = 55;
    else
        textPause->current.color.a = 255;
}

bool zUICustomJoinScreenManager::HandleEvent(xBase* from, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventUIFocusOn:
    {
        xASSERT_L(81, zUIGetPadPortInitiatedPause() != -1);
        if (zUIGetActivePlayersAtInitiatedPause() == 2)
            textJoinDrop->SetText(xTextFindString(xStrHash("UI TXT JOIN DROP TXT")));
        else
            textJoinDrop->SetText(xTextFindString(xStrHash("UI TXT JOIN GAME TXT")));
        bJoinDropActionConfirmed = false;
        S32 port = zUIGetPadPortInitiatedPause();
        if (xTRCPadGetStatePort(port) == TRC_PadInserted && xTRCPadGetPadStatePort(port) == TRC_PadStatePresent &&
            zUIIncrediblesGetPauseType() == PAUSE_JOIN) {
            xTRCPadSetStatePadPort(port, TRC_PadActive);
            xTRCPadReOrder();
        }
        break;
    }
    case eEventUIJoinDropGame:
    {
        pSysMessageManager->Signal(ui, eEventUISysMessageWaitResponse);
        F32 toParams[4] = { 0.0f, 1.0f, 0.0f, 0.0f };
#if ROTU
        ((zUICustomSysMessageManager*)pSysMessageManager_Custom)->enablePrevScreenHandler = false;
#endif
        xASSERT_L(107, zUIGetPadPortInitiatedPause() != -1);
        if (zUIGetActivePlayersAtInitiatedPause() == 2) {
            ((zUICustomSysMessageManager*)pSysMessageManager_Custom)->ShowSystemMessage(
                zSystemEventCB, eEventUISysMessageWaitResponse, eEventSys_Nope, toParams, from, NULL, 0, xTextFindString(xStrHash("UI TXT JOIN DROP MSG")));
        } else {
            ((zUICustomSysMessageManager*)pSysMessageManager_Custom)->ShowSystemMessage(
                zSystemEventCB, eEventUISysMessageWaitResponse, eEventSys_Nope, toParams, from, NULL, 0, xTextFindString(xStrHash("UI TXT JOIN GAME MSG")));
        }
        ((zUI*)from)->Signal(ui, eEventUIFocusOff_Unselect);
        break;
    }
    case eEventUISysMessageActionDeclined:
#if ROTU
    case eEventUISysMessageActionCanceled:
        hackTimer = 0.2f;
        ui->focus = true;
        ui->visible = true;
        ui->selected = true;
#endif
        return false;
    case eEventUISysMessageActionConfirmed:
        bJoinDropActionConfirmed = true;
        zEntEvent(textReturn, eEventPadPressX);
        break;
    case eEventUIFocusOff:
        if (!bJoinDropActionConfirmed && zUIGetActivePlayersAtInitiatedPause() == 1 &&
            zUIIncrediblesGetPauseType() == PAUSE_JOIN) {
            xTRCPadSetStatePadPort(zUIGetPadPortInitiatedPause(), TRC_PadInserted);
            xTRCPadReOrder();
        }
#if ROTU
        ui->visible = false;
        ui->selected = false;
#endif
        break;
    default:
        break;
    }

    return true;
}

#if ROTU
void zUICustomJoinScreenManager::PreUpdate(F32 dt)
{
    if (hackTimer) {
        hackTimer -= dt;
        if (hackTimer <= 0.0f) {
            hackTimer = 0.0f;
            if (zUIIncrediblesGetPauseType() != PAUSE_JOIN) {
                zEntEvent(zSceneFindObject(xStrHash("UI PREV SCREEN HANDLER")), eEventUIFocusOn_Select);
            }
        }
    }
}
#endif

void zUICustomJoinScreenManager::Init()
{
    textJoinDrop = (zUIText*)zSceneFindObject(xStrHash("UI JOIN GAME TEXT"));
    xASSERT_FMT_L(166, (textJoinDrop), "'UI JOIN GAME TEXT' UI Text not found ! Ask a programmer ");

    textReturn = (zUIText*)zSceneFindObject(xStrHash("UI JOIN QUIT TEXT"));
    xASSERT_FMT_L(169, (textReturn), "'UI JOIN QUIT TEXT' UI Text not found ! Ask a programmer ");

    textPause = (zUIText*)zSceneFindObject(xStrHash("UI JOIN PAUSE TEXT"));
    xASSERT_FMT_L(172, (textPause), "'UI JOIN PAUSE TEXT' UI Text not found ! Ask a programmer ");

    ui->restoreFocus = false;
}
