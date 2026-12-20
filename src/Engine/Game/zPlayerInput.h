#ifndef ZPLAYERINPUT_H
#define ZPLAYERINPUT_H

#include "zPad.h"

#if ROTU
class zHelperAI;
#elif ALLGAMES_SUPPORT
namespace in2
{
class zHelperAI;
} // namespace in2
#endif
#line 9

class zPlayerInput
{
public:
#if ALLGAMES_SUPPORT
    // ADDED (evilengine, --allgames): Rise of the Underminer's buttons and helper AI control, for its players (the
    // helper AI is in the Rise of the Underminer player layer, allgames/in2/zIN2Player.h). Ratatouille's players
    // stay human controlled, as before.
    typedef in2::zHelperAI zHelperAI;
#endif
#line 13
    struct AnalogStick
    {
        F32 x;
        F32 y;
    };

    struct Buttons
    {
#if RAT && DEBUG
        bool jump;
        bool actionMove;
        bool contextMove;
        bool otherMove;
#if ALLGAMES_SUPPORT
        bool interact;
        bool bothTriggers;
        bool leftTrigger;
        bool dpadUp;
        bool dpadLeft;
        bool dpadDown;
        bool dpadRight;
        bool zLeftTrigger;
#endif
#else
#line 27
        bool jump : 1;
        bool actionMove : 1;
        bool contextMove : 1;
        bool otherMove : 1;
#if ROTU || ALLGAMES_SUPPORT
        // GUESSED NAMES
        bool interact : 1;
        bool bothTriggers : 1;
        bool leftTrigger : 1;
        bool dpadUp : 1;
        bool dpadLeft : 1;
        bool dpadDown : 1;
        bool dpadRight : 1;
        bool zLeftTrigger : 1;
#endif
#endif
#line 43
    };

    zPlayerInput();
    ~zPlayerInput();
    void Clear();
    void Release();
    void SetPad(zPad* pad);
#if ROTU || ALLGAMES_SUPPORT
    void SetHumanControl(bool humanControl, zPad* pad, zHelperAI* helperAI);
    bool IsHumanControlled() const;
#endif
    void Update(F32 dt);
    void HumanPlayerUpdate(F32 dt);
#if ROTU || ALLGAMES_SUPPORT
    void HelperAIUpdate(F32 dt);
#endif
    void GetAnalog1(F32& x, F32& y, F32& angle, F32& mag) const;
    void GetAnalog2(F32& x, F32& y, F32& angle, F32& mag) const;
    zPad* GetPad() const;
    F32 GetActionTimer() { return mActionTimer; }

    AnalogStick stick1;
    AnalogStick stick2;
    Buttons on;
    Buttons pressed;
    Buttons released;

private:
#if ROTU || ALLGAMES_SUPPORT
    // GUESSED NAMES
    void (zPlayerInput::*mUpdateFunc)(F32 dt);
    bool mHumanControl;
    U8 mReserved;
#endif
    zPad* mPad;
#if ROTU || ALLGAMES_SUPPORT
    // GUESSED NAMES
    zPad mHelperAIPad;
    zHelperAI* mHelperAI;
#endif
    F32 mActionTimer;
};

extern xTWEAKABLE U32 BUTTON_JUMP;
extern xTWEAKABLE U32 BUTTON_ACTION_MOVE;
extern xTWEAKABLE U32 BUTTON_CONTEXT_MOVE;
extern xTWEAKABLE U32 BUTTON_OTHER_MOVE;

#endif
#line 92
