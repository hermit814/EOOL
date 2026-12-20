#ifndef ZCHEAT_H
#define ZCHEAT_H

#include "types.h"

struct zCheats
{
    bool halfDamage : 1;
    bool incredipower : 1;
    bool chronos : 1;
#if !RAT && !ROTU
    bool noDashDamage : 1;
#endif
    bool noFriction : 1;
#if !RAT && !ROTU
    bool gazerbeam : 1;
#endif
    bool scaleHead : 1;
    bool firePlants : 1;
    bool discoMode : 1;
    bool flamingFeet : 1;
    bool blurry : 1;
    bool ethereal : 1;
    bool glowingSwimmer : 1;
#if RAT || ROTU
    bool bigMouth : 1;
    bool bigCritters : 1;
    bool makeHarder : 1;
    bool makeEasier : 1;
#endif
};

enum zCheatStatus
{
    zCheatStatus_Bad,
    zCheatStatus_Ok,
    zCheatStatus_CreditCode,
    zCheatStatus_HILogo
};

extern zCheats gCheats;
extern bool gCheatBouncyHenchmen;
extern bool gCheatExtraShrapnel;

void zCheatInit();
void zCheatRemoveAll();
void zCheatReset();
void zCheatUpdate(F32 dt);
F32 zCheatGetHeadScale();
#if IN_JUL19
bool zCheatProcess(const char* name);
#else
zCheatStatus zCheatProcess(const char* name);
#endif

#endif
