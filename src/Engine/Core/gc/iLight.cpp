#include "xCommon.h"
#include "iLight.h"

#include "xBase.h"
#include "xDebugTweak.h"
#include "xEnt.h"
#include "xEnv.h"
#include "xModel.h"
#include "iEnv.h"
#include "xPad.h"
#include "zPlayerContainer.h"

#include <stdio.h>

#if RAT || ROTU
void iLightInit()
{
}
#else
RpWorld* gLightWorld;

void iLightInit(RpWorld* world)
{
    gLightWorld = world;
}
#endif

void iLightDeinit()
{
}

iLight* iLightCreate(iLight* light, U32 type)
{
    switch (type) {
    case 1:
        light->hw = RpLightCreate(rpLIGHTPOINT);
        break;
    case 2:
        light->hw = RpLightCreate(rpLIGHTSPOT);
        break;
    case 3:
        light->hw = RpLightCreate(rpLIGHTSPOTSOFT);
        break;
    default:
        iprintf("ERROR:  iLightCreate unknown type %d\n", type);
        return NULL;
    }

    if (!light->hw) {
        iprintf("ERROR:  iLightCreate unable to create RpLight\n");
        return NULL;
    }

#if RAT || ROTU
    RpGameCubeLightSetAttenuation(light->hw, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f);
#endif

    RwFrame* frame = RwFrameCreate();
    if (!frame) {
        RpLightDestroy(light->hw);
        iprintf("ERROR:  iLightCreate unable to create RwFrame\n");
        return NULL;
    }

#if RAT || ROTU
    RpLightSetFlags(light->hw, rpLIGHTLIGHTATOMICS | rpLIGHTLIGHTWORLD);
#else
    RpLightSetFlags(light->hw, rpLIGHTLIGHTATOMICS);
#endif
    RpLightSetFrame(light->hw, frame);

    RwFrameUpdateObjects(frame);

    light->type = type;
#if RAT || ROTU
    light->sph.center = xVec3::m_Null;
#else
    light->sph.center.x = 0.0f;
    light->sph.center.y = 0.0f;
    light->sph.center.z = 0.0f;
#endif
    light->sph.r = 0.0f;
    light->color.r = 1.0f;
    light->color.g = 1.0f;
    light->color.b = 1.0f;
    light->color.a = 1.0f;
#if RAT || ROTU
    light->dir = xVec3::m_UnitAxisZ;
    light->coneangle = 0.0f;

    light->lightTie.light = light->hw;
#else
    light->dir.x = 0.0f;
    light->dir.y = 0.0f;
    light->dir.z = 1.0f;
    light->coneangle = 0.0f;
#endif

    return light;
}

void iLightModify(iLight* light, U32 flags)
{
    if (flags & 0x5) {
        RwFrame* frame = RpLightGetFrame(light->hw);
        RwMatrix temp;
        *(xVec3*)&temp.right = g_O3;
        *(xVec3*)&temp.up = g_O3;
        *(xVec3*)&temp.at = light->dir;
        *(xVec3*)&temp.pos = light->sph.center;
        RwFrameTransform(frame, &temp, rwCOMBINEREPLACE);
    }

    if (flags & 0x2) {
        RpLightSetRadius(light->hw, light->sph.r);
    }

    if (flags & 0x8) {
        RpLightSetColor(light->hw, (const RwRGBAReal*)&light->color);
    }

    if (flags & 0x10) {
        if (light->type == 2 || light->type == 3) {
            RpLightSetConeAngle(light->hw, light->coneangle);
        }
    }
}

#if RAT || ROTU
void iLightSetColor(iLight* light, const xFColor& col)
{
    light->color = col;
    RpLightSetColor(light->hw, (const RwRGBAReal*)&col);
}
#else
void iLightSetColor(iLight* light, xFColor* col)
{
    RpLightSetColor(light->hw, (const RwRGBAReal*)col);
}
#endif

void iLightGetColor(iLight* light, xFColor& col)
{
    col = light->color;
}

#if RAT || ROTU
void iLightSetPos(iLight* light, const xVec3& pos)
#else
void iLightSetPos(iLight* light, xVec3* pos)
#endif
{
    RwFrame* f = RpLightGetFrame(light->hw);
    RwMatrix* m = RwFrameGetMatrix(f);

#if RAT || ROTU
    m->pos.x = pos.x;
    m->pos.y = pos.y;
    m->pos.z = pos.z;
    light->sph.center = pos;
#else
    m->pos.x = pos->x;
    m->pos.y = pos->y;
    m->pos.z = pos->z;
#endif

    RwMatrixUpdate(m);

    RwFrameUpdateObjects(f);
}

void iLightGetPos(iLight* light, xVec3& pos)
{
    pos = light->sph.center;
}

void iLightSetRadius(iLight* light, F32 radius)
{
    light->sph.r = radius;
    light->radius_sq = radius * radius;
    RpLightSetRadius(light->hw, light->sph.r);
}

xSphere* iLightGetBoundingSphere(iLight* light)
{
    return &light->sph;
}

void iLightDestroy(iLight* light)
{
    xASSERT_L(158, light->type);
    xASSERT_L(159, light->hw);

    light->type = 0;

    _rwFrameSyncDirty();

    RwFrame* frame = RpLightGetFrame(light->hw);
    if (frame) {
        RwFrameDestroy(frame);
    }

    RpLightDestroy(light->hw);
}

#if RAT || ROTU
static RpTie dummyTie;
static RpWorldSector dummyWorldSector;

void iLightAddForModel(xModelInstance* minst, iLight** lights, S32 numLights)
{
    xASSERT_L(199, minst);
    xASSERT_L(200, lights);
    xASSERT_L(201, numLights);

    rwLinkListInitialize(&dummyWorldSector.lightsInWorldSector);
    dummyTie.worldSector = &dummyWorldSector;

    RpAtomic* atomic = minst->Data;
    rwLinkListAddLLLink(&atomic->llWorldSectorsInAtomic, &dummyTie.lWorldSectorInAtomic);

    for (S32 i = 0; i < numLights; i++) {
        xASSERT_L(213, lights[i]);

        rwLinkListAddLLLink(&dummyWorldSector.lightsInWorldSector, &lights[i]->lightTie.lightInWorldSector);
    }
}

void iLightRemoveFromModel(xModelInstance* minst, iLight** lights, S32 numLights)
{
    xASSERT_L(222, minst);
    xASSERT_L(223, lights);
    xASSERT_L(224, numLights);

    for (S32 i = 0; i < numLights; i++) {
        xASSERT_L(229, lights[i]);
        rwLinkListRemoveLLLink(&lights[i]->lightTie.lightInWorldSector);
    }

    RpAtomic* atomic = minst->Data;
    rwLinkListRemoveLLLink(&dummyTie.lWorldSectorInAtomic);
}
#endif

void iLightEnv(iLight* light, S32 env)
{
    RwUInt32 flags = 0;
    switch (env) {
    case 0:
        flags = 0;
        break;
    case 1:
        flags = rpLIGHTLIGHTWORLD;
        break;
    case 2:
        flags = rpLIGHTLIGHTATOMICS;
        break;
    case 3:
        flags = rpLIGHTLIGHTATOMICS | rpLIGHTLIGHTWORLD;
        break;
    default:
        xFAIL_L(262);
        break;
    }

    RpLightSetFlags(light->hw, flags);
}

void iLightJSPPreRender(xEnv* env, iLight* light)
{
    iEnvLightPreRender(&env->ienv, light->hw);
}

void iLightJSPPostRender(xEnv* env)
{
    iEnvLightPostRender(&env->ienv);
}

#if DEBUG || RELEASE
static tweak_callback colorUpdateCallback;
static tweak_callback radiusUpdateCallback;
static tweak_callback positionUpdateCallback;

void OnUpdateColorTweak(const tweak_info& info)
{
    iLight* light = (iLight*)info.context;
#if RAT || ROTU
    iLightSetColor(light, light->color);
#else
    iLightSetColor(light, &light->color);
#endif
}

void OnUpdateRadiusTweak(const tweak_info& info)
{
    iLight* light = (iLight*)info.context;
    iLightSetRadius(light, light->sph.r);
}

void OnUpdatePositionTweak(const tweak_info& info)
{
    iLight* light = (iLight*)info.context;
#if RAT || ROTU
    iLightSetPos(light, light->sph.center);
#else
    iLightSetPos(light, &light->sph.center);
#endif
}

void iLightAddTweak(iLight* light, const char* name)
{
    colorUpdateCallback = tweak_callback::create_update(OnUpdateColorTweak);
    radiusUpdateCallback = tweak_callback::create_update(OnUpdateRadiusTweak);
    positionUpdateCallback = tweak_callback::create_update(OnUpdatePositionTweak);

    char buffer[128];
    sprintf(buffer, "%s|Position", name);
    xTWEAK_VEC3(buffer, &light->sph.center, &positionUpdateCallback, light, 0x2);
    sprintf(buffer, "%s|Radius", name);
    xTWEAK(buffer, &light->sph.r, 0.0f, 1000.0f, &radiusUpdateCallback, light, 0x2);
    sprintf(buffer, "%s|ColorR", name);
    xTWEAK(buffer, &light->color.r, 0.0f, 1.0f, &colorUpdateCallback, light, 0x2);
    sprintf(buffer, "%s|ColorG", name);
    xTWEAK(buffer, &light->color.g, 0.0f, 1.0f, &colorUpdateCallback, light, 0x2);
    sprintf(buffer, "%s|ColorB", name);
    xTWEAK(buffer, &light->color.b, 0.0f, 1.0f, &colorUpdateCallback, light, 0x2);
}
#endif
