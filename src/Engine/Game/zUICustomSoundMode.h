#ifndef ZUICUSTOMSOUNDMODE_H
#define ZUICUSTOMSOUNDMODE_H

#include "zUICustom.h"
#if !RAT && !ROTU
#include "xSnd.h"
#endif

class zUIText;

class zUICustomSoundMode : public zUICustom
{
public:
    zUICustomSoundMode(zUI* ui);

#if !RAT && !ROTU
    virtual void Reset();
#endif
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
#if !RAT && !ROTU
    virtual void PreUpdate(F32 dt);
#endif

private:
#if RAT || ROTU
    zUIText* optionMono;
    zUIText* optionStereo;
    zUIText* optionDolby;
#else
    const char* names[xSndMode_Count];
#endif
};

extern zUICustomSoundMode* pUICustomSoundMode;

#endif
