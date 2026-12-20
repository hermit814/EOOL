#ifndef ZHUDHEALTHMETER_H
#define ZHUDHEALTHMETER_H

#include "zHud.h"

#if ALLGAMES_SUPPORT
// ADDED (evilengine, --allgames): part of the Rise of the Underminer player layer (allgames/in2/zIN2Player.h)
namespace in2
{
namespace zHud
{
using namespace ::zHud;
#else
#line 6
namespace zHud {
#endif
#line 7

class HealthMeter : public hud_element
{
public:
    HealthMeter();

    void SetCurValue(F32 value, bool defeated);
    void SetMaxValue(F32 value);
    F32 GetRatio() const { return m_fCurValue / m_fMaxValue; }

    virtual void reset();
    virtual void setup();
    virtual void destroy();
    virtual void update(F32);
    virtual void render();
    virtual void show();
    virtual void hide();

private:
    // GUESSED NAMES
    F32 m_fCurValue;
    F32 m_fMaxValue;

public:
    U32 m_nCharacter; // GUESSED NAME
};

} // namespace zHud
#if ALLGAMES_SUPPORT
} // namespace in2
#endif
#line 35

#endif
#line 37
