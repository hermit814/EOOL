#include "xCommon.h"
#include "zPlayerInput.h"

#include "xMath.h"
#if ROTU || ALLGAMES_SUPPORT
#include "zHelperAI.h"
#endif
#if ALLGAMES_SUPPORT
#include "allgames/zAllGames.h" // ADDED (evilengine, --allgames)
#endif
#line 8

xTWEAKABLE U32 BUTTON_JUMP = k_XPAD_A;
xTWEAKABLE U32 BUTTON_ACTION_MOVE = k_XPAD_D;
xTWEAKABLE U32 BUTTON_CONTEXT_MOVE = k_XPAD_B;
xTWEAKABLE U32 BUTTON_OTHER_MOVE = k_XPAD_C;

zPlayerInput::zPlayerInput()
{
    mPad = NULL;
#if ROTU
    mHumanControl = false;
    mUpdateFunc = &zPlayerInput::HelperAIUpdate;
#elif ALLGAMES_SUPPORT
    // Ratatouille's players are human controlled; the Rise of the Underminer layer switches its players
    // (SetHumanControl)
    mHumanControl = true;
    mUpdateFunc = &zPlayerInput::HumanPlayerUpdate;
    mHelperAI = NULL;
#endif
#line 21
}

zPlayerInput::~zPlayerInput()
{
}

void zPlayerInput::Clear()
{
    memset(&on, 0, sizeof(on));
    memset(&pressed, 0, sizeof(pressed));
    memset(&released, 0, sizeof(released));
    memset(&stick1, 0, sizeof(stick1));
    memset(&stick2, 0, sizeof(stick2));
    mActionTimer = 0.0f;
}

void zPlayerInput::Release()
{
    mPad = NULL;
}

void zPlayerInput::SetPad(zPad* pad)
{
    xASSERT_L(39, pad);

    xASSERT_L(42, !mPad || mPad->GetPadPort() == pad->GetPadPort());
    mPad = pad;
    mPad->Clear();
}

#if ROTU || ALLGAMES_SUPPORT
void zPlayerInput::SetHumanControl(bool humanControl, zPad* pad, zHelperAI* helperAI)
{
    mHumanControl = humanControl;
    if (mHumanControl) {
        mUpdateFunc = &zPlayerInput::HumanPlayerUpdate;
        mPad = pad;
    } else {
        mUpdateFunc = &zPlayerInput::HelperAIUpdate;
        mPad = &mHelperAIPad;
    }
    mHelperAI = helperAI;
    if (helperAI)
        mHelperAI->SetPlayerInput(this);
    Clear();
    if (helperAI)
        on.interact = helperAI->IsInteractioning();
    if (mPad)
        mPad->Clear();
}

bool zPlayerInput::IsHumanControlled() const
{
    return mHumanControl;
}
#endif

void zPlayerInput::Update(F32 dt)
{
#if RAT && !ALLGAMES_SUPPORT
    HumanPlayerUpdate(dt);
#elif RAT
    // ADDED (evilengine, --allgames): the same choice as mUpdateFunc, made without a member-function-pointer call,
    // whose runtime helper (__ptmf_scall) Ratatouille's build doesn't link
    if (mHumanControl) {
        HumanPlayerUpdate(dt);
    } else {
        HelperAIUpdate(dt);
    }
#else
#line 83
    (this->*mUpdateFunc)(dt);
#endif
#line 85
}

void zPlayerInput::HumanPlayerUpdate(F32 dt)
{
    if (!mPad)
        return;

#if DEBUG || RELEASE
    if (mPad->GetDebugPad()->Enabled() && mPad->GetDebugPad()->GetPadPort() == mPad->GetPadPort())
        return;
#endif

    mPad->GetAnalog1()->Get(stick1.x, stick1.y);
    mPad->GetAnalog2()->Get(stick2.x, stick2.y);

    on.jump = mPad->On(BUTTON_JUMP);
    on.actionMove = mPad->On(BUTTON_ACTION_MOVE);
    on.contextMove = mPad->On(BUTTON_CONTEXT_MOVE);
    on.otherMove = mPad->On(BUTTON_OTHER_MOVE);
#if ROTU || ALLGAMES_SUPPORT
    on.interact = mPad->On(k_XPAD_C);
    on.bothTriggers = mPad->On(k_XPAD_L1) && mPad->On(k_XPAD_R1);
    on.leftTrigger = mPad->On(k_XPAD_L1);
    on.dpadUp = mPad->On(k_XPAD_UP);
    on.dpadLeft = mPad->On(k_XPAD_LEFT);
    on.dpadDown = mPad->On(k_XPAD_DOWN);
    on.dpadRight = mPad->On(k_XPAD_RIGHT);
#endif

    pressed.jump = mPad->Pressed(BUTTON_JUMP);
    pressed.actionMove = mPad->Pressed(BUTTON_ACTION_MOVE);
    pressed.contextMove = mPad->Pressed(BUTTON_CONTEXT_MOVE);
    pressed.otherMove = mPad->Pressed(BUTTON_OTHER_MOVE);
#if ROTU || ALLGAMES_SUPPORT
    pressed.interact = mPad->Pressed(k_XPAD_C);
    pressed.bothTriggers = mPad->On(k_XPAD_L1) && mPad->On(k_XPAD_R1);
    pressed.leftTrigger = mPad->Pressed(k_XPAD_L1);
    pressed.dpadUp = mPad->Pressed(k_XPAD_UP);
    pressed.dpadLeft = mPad->Pressed(k_XPAD_LEFT);
    pressed.dpadDown = mPad->Pressed(k_XPAD_DOWN);
    pressed.dpadRight = mPad->Pressed(k_XPAD_RIGHT);
    pressed.zLeftTrigger = mPad->Pressed(k_XPAD_L2);
#endif

    released.jump = mPad->Released(BUTTON_JUMP);
    released.actionMove = mPad->Released(BUTTON_ACTION_MOVE);
    released.contextMove = mPad->Released(BUTTON_CONTEXT_MOVE);
    released.otherMove = mPad->Released(BUTTON_OTHER_MOVE);
#if ROTU || ALLGAMES_SUPPORT
    released.interact = mPad->Released(k_XPAD_C);
    released.bothTriggers = mPad->On(k_XPAD_L1) && mPad->On(k_XPAD_R1);
    released.leftTrigger = mPad->Released(k_XPAD_L1);
    released.dpadUp = mPad->Released(k_XPAD_UP);
    released.dpadLeft = mPad->Released(k_XPAD_LEFT);
    released.dpadDown = mPad->Released(k_XPAD_DOWN);
    released.dpadRight = mPad->Released(k_XPAD_RIGHT);
    released.zLeftTrigger = mPad->Released(k_XPAD_L2);
#endif

#if RAT
    if (mPad->Pressed(BUTTON_JUMP | BUTTON_ACTION_MOVE | BUTTON_CONTEXT_MOVE | BUTTON_OTHER_MOVE))
#else
    if (mPad->Pressed(BUTTON_JUMP | BUTTON_ACTION_MOVE | BUTTON_CONTEXT_MOVE | BUTTON_OTHER_MOVE | k_XPAD_L1 | k_XPAD_R1) ||
        mPad->On(BUTTON_CONTEXT_MOVE | BUTTON_OTHER_MOVE))
#endif
        mActionTimer = 0.0f;
    else
        mActionTimer += dt;
    F32 padMovement = stick1.x * stick1.x + stick1.y * stick1.y;
    if (padMovement > 0.2f)
        mActionTimer = 0.0f;
}

#if ROTU || ALLGAMES_SUPPORT
void zPlayerInput::HelperAIUpdate(F32 dt)
{
    if (mHelperAI) {
        mActionTimer = 0.0f;
        mHelperAI->Update(dt);
    }
#if ALLGAMES_SUPPORT
    // ADDED (evilengine, --allgames): a party follower without Rise of the Underminer's helper AI (Ratatouille's own
    // players) follows the leader
    else {
        mActionTimer = 0.0f;
        zAllGames_PartyFollowInput(this, dt);
    }
#endif
#line 165
}
#endif
#line 167

void zPlayerInput::GetAnalog1(F32& x, F32& y, F32& angle, F32& mag) const
{
    x = stick1.x;
    y = stick1.y;
    angle = xatan2(x, y);
    mag = MAX(xabs(x), xabs(y));
}

void zPlayerInput::GetAnalog2(F32& x, F32& y, F32& angle, F32& mag) const
{
    x = stick2.x;
    y = stick2.y;
    angle = xatan2(x, y);
    mag = MAX(xabs(x), xabs(y));
}

zPad* zPlayerInput::GetPad() const
{
    return mPad;
}
