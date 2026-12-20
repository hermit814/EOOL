#ifndef ILIGHT_H
#define ILIGHT_H

#include "xMath3.h"
#include "xColor.h"

#include <rwcore.h>
#include <rpworld.h>

struct iLight
{
    U32 type;
    RpLight* hw;
#if RAT || ROTU
    RpLightTie lightTie;
#endif
    xSphere sph;
    F32 radius_sq;
    xFColor color;
    xVec3 dir;
    F32 coneangle;
};

struct xModelInstance;
struct xEnv;

#if RAT || ROTU
void iLightInit();
#else
extern RpWorld* gLightWorld;

void iLightInit(RpWorld* world);
#endif
void iLightDeinit();
iLight* iLightCreate(iLight* light, U32 type);
void iLightModify(iLight* light, U32 flags);
#if RAT || ROTU
void iLightSetColor(iLight* light, const xFColor& col);
#else
void iLightSetColor(iLight* light, xFColor* col);
#endif
void iLightGetColor(iLight* light, xFColor& col);
#if RAT || ROTU
void iLightSetPos(iLight* light, const xVec3& pos);
#else
void iLightSetPos(iLight* light, xVec3* pos);
#endif
void iLightGetPos(iLight* light, xVec3& pos);
void iLightSetRadius(iLight* light, F32 radius);
void iLightSetConeAngle(iLight* light, F32 coneAngle); // UNUSED
xSphere* iLightGetBoundingSphere(iLight* light);
void iLightDestroy(iLight* light);
#if RAT || ROTU
void iLightAddForModel(xModelInstance* minst, iLight** lights, S32 numLights);
void iLightRemoveFromModel(xModelInstance* minst, iLight** lights, S32 numLights);
#endif
void iLightEnv(iLight* light, S32 env);
F32 iLightGetLuminance(iLight* light); // UNUSED
void iLightJSPPreRender(xEnv* env, iLight* light);
void iLightJSPPostRender(xEnv* env);
#if DEBUG || RELEASE
void iLightAddTweak(iLight* light, const char* name);
#endif

#endif
