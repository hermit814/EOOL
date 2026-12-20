#include "xCommon.h"
#include "zAsync.h"

#include "iAsync.h"
#include "iCamera.h"
#include "iDebug.h"
#include "iTime.h"
#include "iTRC.h"
#include "containers.h"
#include "xFont.h"
#include "xPad.h"
#include "zGame.h"
#include "zGlobals.h"
#include "zScene.h"
#include "zUIMgr.h"

namespace zAsync {

RwCamera* cam;
RpLight* light;
RwFrame* frame;
RpWorld* world;
Screen* screen;

void Init(Screen* scr)
{
    screen = scr;
}

void Allocate()
{
    cam = iCameraCreate(FB_XRES, FB_YRES);

    light = RpLightCreate(rpLIGHTPOINT);
    frame = RwFrameCreate();
    RwBBox tmpbbox = { { 10.0f, 10.0f, 10.0f }, { -10.0f, -10.0f, -10.0f } };
    world = RpWorldCreate(&tmpbbox);

    RwV3d lightpos = { 5.0f, 5.0f, -5.0f };
    RwRGBAReal color = { 1.0f, 0.0f, 0.0f, 1.0f };

    RpLightSetFrame(light, frame);
    RpLightSetColor(light, &color);
    RwFrameTranslate(frame, &lightpos, rwCOMBINEREPLACE);
    RpWorldAddLight(world, light);

    RpWorldAddCamera(world, cam);

    if (screen) {
        screen->Init();
    }

#if !IN_JUL19
    zUIMgrEnableHDR(false);
#endif
}

void Free()
{
    if (screen) {
        screen->Exit();
    }

#if !IN_JUL19
    iAsyncEnd();
    GXDrawDone();
#endif

#if RAT || ROTU
    _rwFrameSyncDirty();
#endif

    RpWorldRemoveLight(world, light);
    RwFrameDestroy(frame);
    RpLightDestroy(light);

    RpWorldRemoveCamera(world, cam);
    RpWorldDestroy(world);

    iCameraDestroy(cam);
    cam = NULL;
    light = NULL;
    frame = NULL;
    world = NULL;
}

void* RenderThread(void*)
{
    static F32 rot = 0.0f;

    iTime lastTime = iTimeGet();

    globals.inLoadingScreen = true;

    for (; !iAsyncIsDone();) {
        bool diskError = false;
        iAsyncBeginUpdate();

#if DEBUG || RELEASE
        if (!gzAsyncRenderDisable)
#endif
        {
            iTime curTime = iTimeGet();
            F32 dt = iTimeDiffSec(lastTime, curTime);
            if (dt == 0.0f) {
                dt = 0.0001f;
            }
            lastTime = curTime;
            xASSERT_L(146, cam);

            RwRGBA bg = { 0, 0, 0, 0 };

#if !IN_JUL19
            iAsyncLockRW();
#endif

            RwCamera* currentCamera = RwCameraGetCurrentCamera();

#if !IN_JUL19
            diskError = iTRCDisk::CheckDiskErrorInHigherPriorityThread();
#endif

            if (currentCamera || xMemScratchInUse()) {
#if !IN_JUL19
                iAsyncUnlockRW();
#endif
                iprintf("Async rendering thread interrupting render/scratch pad operation!\n");
                iAsyncEndUpdate();

                if (diskError) {
                    iAsyncSuspend();
                }
                VIWaitForRetrace();
                continue;
            }

#if RAT || ROTU
            if (cam && RwCameraGetRaster(cam)) {
#endif
                RwCameraClear(cam, &bg, rwCAMERACLEARIMAGE | rwCAMERACLEARZ);
                RwCameraBeginUpdateWrapper(cam);

                if (screen) {
#if RAT || ROTU
                    if (globals.screen || cam) {
#endif
                        screen->Update(dt);
                        screen->Render();
#if RAT || ROTU
                    } else {
                        iprintf("\nGlobals.Screen and current camera were NULL. Not rendering Loading Screen");
                    }
#endif
                }

                RwCameraEndUpdate(cam);
                RwCameraShowRaster(cam, NULL, 1);
#if RAT || ROTU
            }
#endif

            if (currentCamera) {
                RwCameraBeginUpdateWrapper(currentCamera);
            }

#if !IN_JUL19
            iAsyncUnlockRW();
#endif
        }
#if DEBUG || RELEASE
        else {
            iAsyncEndUpdate();
            break;
        }
#endif

        gFrameCount++;
        iAsyncEndUpdate();
    }

    globals.inLoadingScreen = false;

    return NULL;
}

} // namespace zAsync
