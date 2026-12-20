#include "xCommon.h"
#include "zUICustomSysMessage.h"

#include "xEvent.h"
#include "xFont.h"
#include "xGroup.h"
#include "xPad.h"
#include "xString.h"
#include "xTextAsset.h"
#include "zBase.h"
#include "zEvent.h"
#include "zPlayer.h"
#include "zScene.h"
#include "zUI.h"
#include "zUIController.h"
#include "zUIIncredibles.h"
#include "zUIText.h"
#if !RAT && !ROTU
#include "zGlobals.h"
#endif

bool gDontAutoMenu;
bool gSysMessageManager_active;
bool gPassAnyActveController;
zUI* pSysMessageManager;
zUICustom* pSysMessageManager_Custom;

zUICustomSysMessageManager::zUICustomSysMessageManager(zUI* ui) : zUICustom(ui)
{
    pSysMessageManager = ui;
    pSysMessageManager_Custom = this;
#if RAT || ROTU
    enablePrevScreenHandler = true;
    infoNoPressTriangle = true;
#endif
    cb_function = NULL;
    toCBParams[0] = toCBParams[1] = toCBParams[2] = toCBParams[3] = 0.0f;
    toCBParamWidget = NULL;
    toCBParamWidgetID = 0;
#if !IN_JUL19
    toCBto = NULL;
#endif
#if RAT || ROTU
    infoTimer = 0.0f;
    padPortInitiatedSystemMessage = -1;
    lastPadPortInitiatedSystemMessage = -1;
    invisibleUICount = 0;
    for (S32 i = 0; i < MAX_INVISIBLE_UI; i++)
        invisibleUI[i] = NULL;
#endif
}

void zUICustomSysMessageManager::Init()
{
    xGroup* group = (xGroup*)zSceneFindObject(ui->asset->customWidget);
    xASSERT_L(48, group != NULL && group->baseType == eBaseTypeGroup);

#if RAT || ROTU
    itemOkExtra = (zUIText*)zSceneFindObject(xStrHash("UI SYS MSG OK EXTRA TEXT"));
    itemNoExtra = (zUIText*)zSceneFindObject(xStrHash("UI SYS MSG NO EXTRA TEXT"));
    itemYesExtra = (zUIText*)zSceneFindObject(xStrHash("UI SYS MSG YES EXTRA TEXT"));
#endif
    itemOk = (zUIText*)zSceneFindObject(xStrHash("UI SYS MSG OK TEXT"));
    itemNo = (zUIText*)zSceneFindObject(xStrHash("UI SYS MSG NO TEXT"));
    itemYes = (zUIText*)zSceneFindObject(xStrHash("UI SYS MSG YES TEXT"));
    itemMsg = (zUIText*)zSceneFindObject(xStrHash("UI SYS MSG TEXT"));
#if RAT || ROTU
    panelLowLeft = (zUIImage*)zSceneFindObject(xStrHash("SYS MSG PANEL LOW LEFT UII"));
    panelLowRight = (zUIImage*)zSceneFindObject(xStrHash("SYS MSG PANEL LOW RIGHT UII"));
    panelUpLeft = (zUIImage*)zSceneFindObject(xStrHash("SYS MSG PANEL UP LEFT UII"));
    panelUpRight = (zUIImage*)zSceneFindObject(xStrHash("SYS MSG PANEL UP RIGHT UII"));
#endif

    xASSERT_L(71, itemOk);
    xASSERT_L(72, itemNo);
    xASSERT_L(73, itemYes);
    xASSERT_L(74, itemMsg);

#if ROTU
    itemOk->forcehdr = true;
    itemNo->forcehdr = true;
    itemYes->forcehdr = true;
#endif

#if RAT || ROTU
    invisibleUICount = 0;
#endif
}

#if !IN_JUL19
bool zUICustomSysMessageManager::IsSignalAllowed(U32 toEvent)
{
    switch (toEvent) {
#if RAT || ROTU
    case eEventPadPressX:
        if (infoTimer) {
            return false;
        }
        break;
    case eEventPadPressTriangle:
        if ((!infoNoPressTriangle && itemOk->focus) || infoTimer) {
#else
    case eEventPadPressTriangle:
        if (itemOk->focus) {
#endif
            return false;
        }
        break;
    }
    return true;
}
#endif

#if RAT || ROTU
void zUICustomSysMessageManager::SetInvisible(zUI* uiElement)
{
    xASSERT_L(107, invisibleUICount > -1 && invisibleUICount < 4);
    // BUG: skips slot 0, count 3 writes past the array
    invisibleUICount++;
    invisibleUI[invisibleUICount] = uiElement;
}
#endif

bool zUICustomSysMessageManager::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                             U32 toParamWidgetID)
{
    zUICustom::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);

    switch (toEvent) {
#if !IN_JUL19
    case eEventUISignalActivateScreen:
        itemOk->visible = false;
        break;
#endif
#if RAT || ROTU
    case eEventUISysMessageWaitInfo:
        infoTimer = 3.0f;
#endif
    case eEventUISysMessageWaitResponse:
    case eEventUISysMessageWaitConfirm:
#if RAT || ROTU
    case eEventUISysMessageWaitResponseExtra:
        for (S32 i = 0; i < MAX_INVISIBLE_UI; i++) {
            if (invisibleUI[i])
                invisibleUI[i]->visible = false;
        }
        itemMsg->SetClearLayoutCache(true);

        if (toEvent != eEventUISysMessageWaitInfo) {
            infoTimer = 0.0f;
            if (padPortInitiatedSystemMessage == -1) {
                padPortInitiatedSystemMessage = lastPadPortInitiatedSystemMessage;
            }
        }
#endif
        fromUI = (zUI*)from;
        gSysMessageManager_active = true;
#if RAT || ROTU
        enablePrevScreenHandler = true;
#endif
        fromUI->focus = false;
        if (toParamWidgetID) {
            itemMsg->SetText(xTextFindString(toParamWidgetID));
        }
#if RAT || ROTU
        xPadClear();
#endif
        break;
    case eEventPadPressX:
#if RAT || ROTU
#if RAT
        if (itemOk->focus || itemYes->focus || (itemOkExtra && itemOkExtra->focus) ||
            (itemYesExtra && itemYesExtra->focus)) {
#else
        if (itemOk->focus || itemYes->focus || itemOkExtra->focus || itemYesExtra->focus) {
#endif
            fromUI->HandleEvent(ui, eEventUISysMessageActionConfirmed);
            if (cb_function) {
                cb_function(from, toCBto, toCBEvent, toCBParams, toCBParamWidget, toCBParamWidgetID);
            }
        }
#else
        if ((itemOk->focus || itemYes->focus) && cb_function) {
#if IN_JUL19
            cb_function(NULL, NULL, toCBEvent, toCBParams, toCBParamWidget, toCBParamWidgetID);
#else
            fromUI->HandleEvent(ui, eEventUISysMessageActionConfirmed);
            cb_function(from, toCBto, toCBEvent, toCBParams, toCBParamWidget, toCBParamWidgetID);
#endif
        }
#endif
#if !IN_JUL19
#if RAT
        if (!(itemOk->focus || itemYes->focus || (itemOkExtra && itemOkExtra->focus) ||
              (itemYesExtra && itemYesExtra->focus))) {
#elif ROTU
        if (!(itemOk->focus || itemYes->focus || itemOkExtra->focus || itemYesExtra->focus)) {
#else
        if (!(itemOk->focus || itemYes->focus)) {
#endif
            fromUI->HandleEvent(ui, eEventUISysMessageActionDeclined);
        }
#endif
#if RAT || ROTU
    case eEventSceneEnd:
        if (!gSysMessageManager_active) {
            break;
        }
#endif
    case eEventPadPressTriangle:
#if RAT || ROTU
    {
        zUIController* c = (zUIController*)zSceneFindObject(xStrHash("UI PREV SCREEN HANDLER"));
        xASSERT_L(184, c);
        if (zUIIncrediblesGetPauseType() != PAUSE_JOIN && enablePrevScreenHandler) {
            zEntEvent(c, eEventUIFocusOn_Select);
        }
    }
#endif
    case eEventUIMotionFinishedOut:
#if RAT || ROTU
        invisibleUICount = 0;

        itemYes->SetText(xTextFindString(xStrHash("UI TXT YES")));
        itemNo->SetText(xTextFindString(xStrHash("UI TXT NO")));

        for (S32 i = 0; i < MAX_INVISIBLE_UI; i++) {
            if (invisibleUI[i]) {
                invisibleUI[i]->visible = true;
                invisibleUI[i] = NULL;
            }
        }

        gSysMessageManager_active = false;
        if (padPortInitiatedSystemMessage != -1) {
            mPad[padPortInitiatedSystemMessage].pressed = 0;
            mPad[padPortInitiatedSystemMessage].released = 0;
            lastPadPortInitiatedSystemMessage = padPortInitiatedSystemMessage;
            padPortInitiatedSystemMessage = -1;
        }
#else
        gSysMessageManager_active = false;
        globals.pad0->pressed = 0;
#endif

#if !IN_JUL19
        if (toEvent == eEventPadPressTriangle) {
#if RAT || ROTU
            fromUI->HandleEvent(ui, eEventUISysMessageActionCanceled);
#else
            fromUI->HandleEvent(ui, eEventUISysMessageActionDeclined);
#endif
        }
#endif
#if RAT || ROTU
        if (fromUI->IsRestoreFocus()) {
#endif
            fromUI->focus = true;
            fromUI->visible = true;
            fromUI->selected = true;
#if RAT || ROTU
        }

        infoNoPressTriangle = true;
#endif

#if ROTU
        panelLowLeft->visible = false;
        panelLowRight->visible = false;
        panelUpLeft->visible = false;
        panelUpRight->visible = false;
        itemYesExtra->visible = false;
        itemNoExtra->visible = false;
        itemOkExtra->visible = false;
#endif
        itemYes->visible = false;
        itemNo->visible = false;
#if RAT || ROTU
        itemOk->visible = false;
        itemMsg->visible = false;
#else
        itemMsg->visible = false;
        itemOk->visible = false;
#endif

#if ROTU
        itemYesExtra->focus = false;
        itemNoExtra->focus = false;
        itemOkExtra->focus = false;
#endif
#if RAT || ROTU || IN_RETAIL
        itemYes->focus = false;
        itemNo->focus = false;
        itemMsg->focus = false;
        itemOk->focus = false;
#endif
        break;
    case eEventUISetMotion:
    default:
        break;
    }
    return true;
}

#if RAT || ROTU
void zUICustomSysMessageManager::PreUpdate(F32 dt)
{
    if (infoTimer) {
        infoTimer -= dt;
        if (infoTimer <= 0.0f) {
            infoTimer = 0.0f;
            zEntEvent(ui, eEventPadPressX);
        }
    }
}
#endif

#if !IN_JUL19
void zUICustomSysMessageManager::ShowSystemMessage(xBaseEventCallback cb, U32, U32 _toCBEvent,
                                                   const F32* _toCBParams, xBase* _toCBto, xBase* _toCBParamWidget,
                                                   U32 _toCBParamWidgetID, const char* sys_message)
{
    cb_function = cb;
    toCBEvent = _toCBEvent;
#if RAT || ROTU
    if (_toCBParams) {
#endif
        toCBParams[0] = _toCBParams[0];
        toCBParams[1] = _toCBParams[1];
        toCBParams[2] = _toCBParams[2];
        toCBParams[3] = _toCBParams[3];
#if RAT || ROTU
    } else {
        toCBParams[0] = toCBParams[1] = toCBParams[2] = toCBParams[3] = 0.0f;
    }
#endif
    toCBto = _toCBto;
    toCBParamWidget = _toCBParamWidget;
    toCBParamWidgetID = _toCBParamWidgetID;
    itemMsg->SetText(sys_message);
}
#endif
