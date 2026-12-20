#ifndef ZINTERACTIONASSET_H
#define ZINTERACTIONASSET_H

#include "xDynAsset.h"
#include "xVec3.h"

#if RAT || ROTU
struct zInteractionAsset : xDynAsset
{
#if !RAT
    U32 triggerID;
#endif
    bool initiallyActive;
#if RAT
    bool initiallyAvailable;
#endif
};
#else
struct zTurnAsset : xDynAsset
{
    U32 forwardScript;
    U32 backwardScript;
    U32 turnObject;
    F32 increment;
    F32 turnRate;
    F32 restoreRate;
    S32 goalIncrement;
    S32 minIncrement;
    S32 maxIncrement;
    U32 turnFlags;
};
#endif

#if !RAT
// zLiftAsset::liftFlags
#define k_ZLIFT_TILT 0x1 // GUESSED NAME

#if ROTU
struct zLiftAsset : zInteractionAsset
#else
struct zLiftAsset : xDynAsset
#endif
{
    U32 forwardScript;
#if !ROTU
    U32 backwardScript;
#endif
    U32 liftObject;
    U32 standPointer;
#if !ROTU
    F32 buttonFreq;
#endif
    F32 progressSpeed;
#if !ROTU
    F32 slipSpeed;
#endif
    F32 finalPos;
    F32 tossSpeed;
    F32 dropGravity;
    U32 liftFlags;
};
#endif

#if ROTU
struct zIceBridgeAsset : zInteractionAsset
{
    // GUESSED NAMES
    U32 pathID;
    U32 bridgeObject;
    U32 standPointer;
    F32 buildTime;
    F32 pathWidth;
};
#endif

#if RAT || ROTU
#if RAT
struct zTriggerInteractionAsset : zInteractionAsset
{
    U32 triggerID;
};

struct zSwitchLeverAsset : zTriggerInteractionAsset
{
    enum { VERSION = 3 };

#else
struct zSwitchLeverAsset : zInteractionAsset
{
#endif
    xVec3 location;
    F32 yaw;
    U32 modelID;
    U32 offIdleAnimID;
    U32 onIdleAnimID;
    U32 switchOffAnimID;
    U32 switchOnAnimID;
    U32 lightID;
    U32 sparkOffID;
    U32 sparkOnID;
    bool initiallyOn;
};
#endif

#if !ROTU
#if RAT
struct zLaunchAsset : zInteractionAsset
{
    enum { VERSION = 3 };

#else
struct zLaunchAsset : xDynAsset
{
#endif
    U32 launchType;
    U32 launchObject;
    U32 targetAsset;
    F32 gravity;
    F32 height;
#if !RAT
    U32 leaves_bone;
    U32 launchFlags;
#endif
};
#endif

#endif
