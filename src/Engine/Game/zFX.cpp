#include "xCommon.h"
#include "zFX.h"

#include "xBase.h"
#include "xCam.h"
#include "xEnt.h"
#include "xPtankPool.h"
#include "zFXShockwave.h"
#include "zFXScreenDecal.h"
#include "zFXGoo.h"
#include "zNPCProjectileGrubFX.h"
#include "zParSysSnowsplosion.h"
#include "zPlayerContainer.h"
#if ROTU
#include "zFXScreenCrack.h"
#endif

#define MAX_SHOCKWAVES 6 // GUESSED NAME

U32 gFXSurfaceFlags = 0;

void zFXModelRender()
{
    zFXShockwaveRender();
    zNPCProjectileGrubFX_RenderModels();
}

void zFXPostModelRender()
{
}

void zFXScreenRender()
{
    zFXScreenDecalRender();
}

void zFXUpdate(F32 dt)
{
#if RAT || ROTU
    zFXGooUpdate(dt);
#endif
    xFXUpdate(dt);
#if RAT || ROTU
    zFXShockwaveUpdate(dt);
    zFXScreenDecalUpdate(dt);
    zNPCProjectileGrubFX_Update(dt);
#endif
}

void zFX_SceneEnter(RpWorld* world)
{
    xFXanimUV2PSetTexture(NULL);
    xFX_SceneEnter(world);
#if RAT || ROTU
    zFXGoo_SceneEnter();
    zFXShockwaveSceneEnter(MAX_SHOCKWAVES);
    zParSysSnowsplosionSceneSetup();
    zFXScreenDecalSceneEnter();
#if ROTU
    zFXScreenCrack::Init();
#endif
    zNPCProjectileGrubFX_SceneSetup();
#endif
}

void zFX_SceneExit(RpWorld* world)
{
    xFX_SceneExit(world);
#if RAT || ROTU
    zFXGoo_SceneExit();
    zFXShockwaveSceneExit();
    zNPCProjectileGrubFX_SceneExit();
#endif
}

void zFX_SceneReset()
{
#if RAT || ROTU
    zFXGoo_SceneReset();
    zFXShockwaveSceneReset();
    zFXScreenDecalSceneReset();
    zNPCProjectileGrubFX_SceneReset();
#endif
}
