#ifndef ZUITEXT_H
#define ZUITEXT_H

#include "zUI.h"
#include "zUITextAsset.h"

class xtextbox;

class zUIText : public zUI
{
public:
    zUITextAsset* GetAsset() const { return (zUITextAsset*)zUI::GetAsset(); }

    virtual U32 GetSortKey() const { return GetAsset()->textID; }
#if !IN_JUL19
    virtual bool IsUIText() { return true; }
#endif
    virtual void DoInit();
    virtual void DoReset();
    virtual void DoHandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void DoRender() const;
    virtual void DoApplyMotionFrame(const zUIMotionFrame* frame);
#if DEBUG || RELEASE
    virtual void DoAddTweaks(const char* baseName);
#endif

#if !IN_JUL19
    void setup_textbox(xtextbox& tb, const zUITextAsset* asset) const;
#endif
    void SetText(const char* text) { this->text = text; }
#if RAT || ROTU
    void SetCached(bool value) { cached = value; }
    void SetClearLayoutCache(bool value) { clearLayoutCache = value; }
#endif
    const char* GetText() const { return text; }

private:
    xColor shadowColor;
    mutable const char* text;
#if RAT || ROTU
    mutable bool cached;
    mutable bool clearLayoutCache;
#endif
};

void zUIText_Init(xBase& data, xDynAsset& asset, size_t);
void zUIText_Init(zUIText* text, zUITextAsset* asset);
void zUITextInitSystem();

#endif
