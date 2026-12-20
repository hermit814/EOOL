#ifndef ZUICUSTOMVOLUME_H
#define ZUICUSTOMVOLUME_H

#include "xSndMgr.h"
#include "zUICustom.h"

class zUIImage;

class zUICustomVolume : public zUICustom
{
public:
#if RAT || ROTU
    zUICustomVolume(zUI* ui, xSndMixerFaderName sndMixerFader);

    virtual void Setup();
#else
    zUICustomVolume(zUI* ui, S16 category);
#endif
    virtual bool PreRender();
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
#if DEBUG || RELEASE
#if RAT || ROTU
    virtual void AddTweaks(const char* baseName);
#endif
#endif

    void RefreshBars();
    void HideBars();
    F32 GetVolume() const;
    void SetVolume(F32 volume);

private:
#if RAT || ROTU
    xSndMixerFaderName sndMixerFader;
    S32 numItems;
    zUIImage** bars;
#else
    S16 category;
#endif
};

extern zUICustomVolume* pUICustomMusicVolumeManager;
extern zUICustomVolume* pUICustomSFXVolumeManager;

#endif
