#ifndef ZUICUSTOMSYSMESSAGE_H
#define ZUICUSTOMSYSMESSAGE_H

#include "zUICustom.h"
#include "xBase.h"
#include "zUIText.h"
#include "zUIImage.h"

#if RAT || ROTU
#define MAX_INVISIBLE_UI ((U32)4) // GUESSED NAME
#endif

class zUICustomSysMessageManager : public zUICustom
{
public:
    zUICustomSysMessageManager(zUI* ui);

    virtual void Init();
#if !IN_JUL19
    virtual bool IsSignalAllowed(U32 toEvent);
#endif
#if RAT || ROTU
    void SetInvisible(zUI* uiElement);
#endif
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
#if RAT || ROTU
    virtual void PreUpdate(F32 dt);
#endif
    void ShowSystemMessage(xBaseEventCallback cb, U32, U32 _toCBEvent, const F32* _toCBParams, xBase* _toCBto,
                           xBase* _toCBParamWidget, U32 _toCBParamWidgetID, const char* sys_message);
#if RAT || ROTU
    S32 GetPortInititatedSystemMessage() const { return padPortInitiatedSystemMessage; }
    void SetPortInititatedSystemMessage(S32 value) { padPortInitiatedSystemMessage = value; }
    void SetInfoTimer(F32 value) { infoTimer = value; }
#endif
    virtual bool IsSystem(zUI* ptr)
    {
#if RAT || ROTU
        return ptr == itemOkExtra || ptr == itemYesExtra || ptr == itemNoExtra || ptr == itemOk || ptr == itemYes ||
               ptr == itemNo || ptr == itemMsg;
#else
        return ptr == itemOk || ptr == itemYes || ptr == itemNo || ptr == itemMsg;
#endif
    }

    xBaseEventCallback cb_function;
    U32 toCBEvent;
    F32 toCBParams[4];
#if !IN_JUL19
    xBase* toCBto;
#endif
    xBase* toCBParamWidget;
    U32 toCBParamWidgetID;
#if RAT || ROTU
    bool enablePrevScreenHandler;
    bool infoNoPressTriangle;
#endif
    zUI* fromUI;
    zUIText* itemOk;
    zUIText* itemYes;
    zUIText* itemNo;
    zUIText* itemMsg;
#if RAT || ROTU
    zUIText* itemOkExtra;
    zUIText* itemYesExtra;
    zUIText* itemNoExtra;
    zUIImage* panelLowLeft;
    zUIImage* panelLowRight;
    zUIImage* panelUpLeft;
    zUIImage* panelUpRight;
    zUI* invisibleUI[MAX_INVISIBLE_UI];
    S32 invisibleUICount;

private:
    S32 padPortInitiatedSystemMessage;
    S32 lastPadPortInitiatedSystemMessage;
    F32 infoTimer;
#endif
};

extern bool gDontAutoMenu;
extern bool gSysMessageManager_active;
extern bool gPassAnyActveController;
extern zUI* pSysMessageManager;
extern zUICustom* pSysMessageManager_Custom;

#endif
