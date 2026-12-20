#ifndef ZTOSS_H
#define ZTOSS_H

#include "zlightweight.h"
#include "xMath3.h"

struct xBase;
struct xEnt;
struct pointer_asset;

#define MAX_TOSSES 10 // GUESSED NAME

namespace z {
#if RAT || ROTU
class toss : public zLightweight<toss, MAX_TOSSES>
#else
class toss : public lightweight<toss, MAX_TOSSES>
#endif
{
    xEnt* ent;
    pointer_asset* dest_pointer;
    F32 arc_height;
    F32 speed;
    xBase* toss_event_sender;
    F32 peakDist;
    F32 totalDist;
    F32 parabola_scale;
    xVec3 toDest;
    xQuat startQuat;
    xQuat destQuat;
    F32 dist;

public:
#if RAT || ROTU
    toss() : zLightweight<toss, MAX_TOSSES>(false) {}
#else
    toss() : lightweight<toss, MAX_TOSSES>(false) {}
#endif
    toss(xEnt* ent, pointer_asset* dest_pointer, F32 arc_height, F32 speed, F32, xBase* toss_event_sender);

#if RAT || ROTU
    static void Setup();
#else
    static void setup();
#endif
    static toss* find(xEnt* ent);

#if RAT || ROTU
    void Update(F32 dt);
#else
    void update(F32 dt);
#endif
};
} // namespace z

#endif
