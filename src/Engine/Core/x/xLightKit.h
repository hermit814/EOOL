#ifndef XLIGHTKIT_H
#define XLIGHTKIT_H

#include "types.h"

#include <rwcore.h>
#include <rpworld.h>

struct xLightKitLight
{
    RwUInt32 type;
    RwRGBAReal color;
    RwReal matrix[16];
    RwReal radius;
    RwReal angle;
    RpLight* platLight;
};

struct xLightKit
{
    RwUInt32 tagID;
    RwUInt32 groupID;
    RwUInt32 lightCount;
    xLightKitLight* lightList;
#if RAT || ROTU
    RwBool blended;
#endif
};

#if RAT || ROTU
struct xLightKitBlendInfo
{
    xLightKit* lightKit;
    xLightKit* lightKitBlend;
    RwReal blendPercentage;
};

extern xLightKitBlendInfo gLastLightKit;
#else
extern xLightKit* gLastLightKit;
#endif

struct xModelInstance;

void* xLightKit_Parse(char* strbuf, U32 len, U32* size, U32 swap, U32 groupID); // UNUSED
xLightKit* xLightKit_Prepare(void* data);
#if RAT || ROTU
void xLightKit_GetBlendInfo(xLightKitBlendInfo& lkitInfo, xModelInstance* model);
S32 xLightKit_Compare(xLightKitBlendInfo& lkitInfo1, xLightKitBlendInfo& lkitInfo2);
S32 xLightKit_Compare(xLightKitBlendInfo& lkitInfo, xModelInstance* model); // UNUSED
void xLightKit_Enable(const xModelInstance& model, RpWorld* world);
void xLightKit_Enable(xLightKit* lkit, RpWorld* world, xLightKit* lkit_blend = NULL, RwReal blendPercentage = 0.0f);
xLightKitBlendInfo* xLightKit_GetCurrent(RpWorld*);
#else
void xLightKit_Enable(xLightKit* lkit, RpWorld* world);
xLightKit* xLightKit_GetCurrent(RpWorld*);
#endif
void xLightKit_Destroy(xLightKit* lkit);

#if RAT || ROTU
inline void xLightKit_Enable(const xLightKitBlendInfo& lkitInfo, RpWorld* world)
{
    xLightKit_Enable(lkitInfo.lightKit, world, lkitInfo.lightKitBlend, lkitInfo.blendPercentage);
}
#endif

#endif
