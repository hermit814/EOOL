#include "xCommon.h"
#include "crash/zGoolSplit.h"

#include "crash/cGfx.h"
#include "crash/cGool.h"
#include "crash/cNS.h"
#include "crash/zGoolCollide.h"
#include "crash/zGoolEventBridge.h"
#include "crash/zGoolLog.h"
#include "iCamera.h"
#include "xCam.h"
#include "xMath.h"
#include "xMath3.h"
#include "xPad.h"
#include "zGame.h"
#include "zGlobals.h"
#include "zRenderState.h"

#include <rwcore.h>
#include <dolphin/gx.h>

S32 gGoolSplitScreen = 1;
S32 gGoolSplitPadPort = 3;
S32 gGoolSplitInvertX = 0;
S32 gGoolSplitInvertY = 0;
F32 gGoolSplitDistance = 3.5f;

// like EvilEngine's player camera (zCamPlayer): left/right turn at a speed that grows with
// the cube of the stick, up/down move between three heights
#define SPLIT_YAW_ACCEL (4.0f * M_PI)  // rad/s^2
#define SPLIT_YAW_SPEED (1.1f * M_PI)  // rad/s at full stick
#define SPLIT_PITCH_ABOVE 55.0f      // degrees, stick up
#define SPLIT_PITCH_REST 18.0f       // degrees, stick released
#define SPLIT_PITCH_BELOW -10.0f     // degrees, stick down
#define SPLIT_SMOOTH 8.0f            // 1/s, how quickly the camera catches up
#define SPLIT_DIVIDER 2              // pixels of black between the halves

static const char sWillName[] = "WillC";

static lid_t sCheckedLid = (lid_t)-1;
static S32 sWillInLevel;
static S32 sLogged;

static S32 sPass = -1; // half being drawn: 0 top, 1 bottom, -1 neither

// the bottom camera
static S32 sCamValid;
static F32 sYaw, sYawVel, sPitch, sDist, sHeight;
static xVec3 sTarget;
static xMat4x3 sCamMat;

static S32 WillInLevel()
{
    if (!gCrashNS.inited)
        return 0;
    if (gCrashNS.lid != sCheckedLid) {
        sCheckedLid = gCrashNS.lid;
        sWillInLevel = NSProbe(NSStringToEID(sWillName)) != NULL;
        sCamValid = 0;
        sLogged = 0;
        if (sWillInLevel)
            zGoolLog("level 0x%X has %s: split screen on", gCrashNS.lid, sWillName);
    }
    return sWillInLevel;
}

S32 zGoolSplit_Active()
{
    return gGoolSplitScreen && WillInLevel() && globals.screen && globals.screen->icam && globals.cam;
}

static S32 IsWill(gool_object* obj)
{
    char name[16];
    S32 i;

    if (!obj || obj->handle.type != GOOL_HANDLE_OBJECT || !obj->global)
        return 0;
    NSEIDToString(obj->global->eid, name);
    for (i = 0; sWillName[i]; i++) {
        if (name[i] != sWillName[i])
            return 0;
    }
    return name[i] == '\0';
}

static gool_object* FindWill()
{
    S32 i;

    if (IsWill(gGoolCrash))
        return gGoolCrash;
    if (gGoolObjects) {
        for (i = 0; i < GOOL_OBJECT_COUNT; i++) {
            if (IsWill(&gGoolObjects[i]))
                return &gGoolObjects[i];
        }
    }
    return NULL;
}

// ----------------------------------------------------------------------------
// Height of the followed object's shape, in meters (for the camera's distance)
// ----------------------------------------------------------------------------

struct HeightContext
{
    F32 lo, hi;
    S32 count;
};

static void HeightTri(const cGfxTri* tri, void* data)
{
    HeightContext* hc = (HeightContext*)data;
    F32 mpu = 256.0f / zGoolUnitsPerMeterScaled();
    S32 k;

    for (k = 0; k < 3; k++) {
        F32 y = tri->v[k].y * mpu;
        if (!hc->count && !k)
            hc->lo = hc->hi = y;
        if (y < hc->lo) hc->lo = y;
        if (y > hc->hi) hc->hi = y;
    }
    hc->count++;
}

static F32 ObjectHeight(gool_object* obj)
{
    HeightContext hc;
    F32 right[3] = { 1.0f, 0.0f, 0.0f }, up[3] = { 0.0f, 1.0f, 0.0f };

    hc.count = 0;
    hc.lo = hc.hi = 0.0f;
    cGfxEmitObject(obj, right, up, HeightTri, &hc);
    if (!hc.count || hc.hi - hc.lo < 0.01f) // nothing drawn: the size of a c1 Crash
        return 0x30000 / zGoolUnitsPerMeterScaled();
    return hc.hi - hc.lo;
}

// ----------------------------------------------------------------------------
// The bottom camera
// ----------------------------------------------------------------------------

static F32 Blend(F32 cur, F32 goal, F32 dt)
{
    F32 k = SPLIT_SMOOTH * dt;
    if (k > 1.0f)
        k = 1.0f;
    return cur + (goal - cur) * k;
}

static void UpdateCamera(F32 dt)
{
    gool_object* obj = FindWill();
    xPad* pad = NULL;
    F32 stickX = 0.0f, stickY = 0.0f, maxVel, pitchGoal, height, dist, hit;
    xVec3 goal, eye, dir, contact, at, up, right, worldUp;
    S32 units[3];
    F32 m[3];

    if (dt < 0.0f || dt > 0.25f)
        dt = 0.25f;

    if (obj) {
        units[0] = obj->trans.x;
        units[1] = obj->trans.y;
        units[2] = obj->trans.z;
        zGoolUnitsToMeters(units, m);
        height = ObjectHeight(obj);
        if (!sLogged) {
            zGoolLog("split screen follows %s", sWillName);
            sLogged = 1;
        }
    } else if (sCamValid) {
        m[0] = sTarget.x; // keep looking where it was last
        m[1] = sTarget.y - sHeight * 0.6f;
        m[2] = sTarget.z;
        height = sHeight;
    } else {
        // not spawned yet: the level's origin
        m[0] = gGoolWorldOrigin[0];
        m[1] = gGoolWorldOrigin[1];
        m[2] = gGoolWorldOrigin[2];
        height = 0x30000 / zGoolUnitsPerMeterScaled();
    }
    goal.x = m[0];
    goal.y = m[1] + height * 0.6f;
    goal.z = m[2];

    // the C stick of the controller playing Crash
    if (gGoolSplitPadPort >= 0 && gGoolSplitPadPort < k_XPAD_MAX) {
        pad = &mPad[gGoolSplitPadPort];
        if (pad->state == ePad_Enabled) {
            stickX = pad->analog[1].offset.x;
            stickY = pad->analog[1].offset.y;
        }
    }
    if (gGoolSplitInvertX)
        stickX = -stickX;
    if (gGoolSplitInvertY)
        stickY = -stickY;

    if (!sCamValid) {
        sYaw = 0.0f;
        sYawVel = 0.0f;
        sPitch = DEG2RAD(SPLIT_PITCH_REST);
        sHeight = height;
        sTarget = goal;
        sCamValid = 1;
    }

    // left/right: turn speed from the cube of the stick, with acceleration (zCamPlayer)
    stickX = stickX * stickX * stickX;
    maxVel = stickX * SPLIT_YAW_SPEED;
    sYawVel += dt * stickX * SPLIT_YAW_ACCEL;
    if ((sYawVel > 0.0f) != (maxVel > 0.0f) || maxVel == 0.0f)
        sYawVel = 0.0f;
    if (xabs(sYawVel) > xabs(maxVel))
        sYawVel = maxVel;
    sYaw = xClampAngle0_2PI(sYaw + sYawVel * dt);

    // up/down: a height between below, rest and above (stick up is negative)
    if (stickY < 0.0f)
        pitchGoal = SPLIT_PITCH_REST + (SPLIT_PITCH_ABOVE - SPLIT_PITCH_REST) * -stickY;
    else
        pitchGoal = SPLIT_PITCH_REST + (SPLIT_PITCH_BELOW - SPLIT_PITCH_REST) * stickY;
    sPitch = Blend(sPitch, DEG2RAD(pitchGoal), dt);

    sHeight = Blend(sHeight, height, dt);
    sTarget.x = Blend(sTarget.x, goal.x, dt);
    sTarget.y = Blend(sTarget.y, goal.y, dt);
    sTarget.z = Blend(sTarget.z, goal.z, dt);

    dist = sHeight * gGoolSplitDistance;
    if (dist < 0.5f)
        dist = 0.5f;
    dir.x = icos(sPitch) * isin(sYaw);
    dir.y = isin(sPitch);
    dir.z = icos(sPitch) * icos(sYaw);

    // the camera stops in front of Crash scenery between it and Crash
    if (zGoolSweepSphere(&sTarget, &dir, dist * 0.1f, dist, &hit, &contact) && hit < dist)
        dist = hit > dist * 0.15f ? hit : dist * 0.15f;
    if (!sDist || dist < sDist)
        sDist = dist; // move in at once, out smoothly
    else
        sDist = Blend(sDist, dist, dt);

    eye.x = sTarget.x + dir.x * sDist;
    eye.y = sTarget.y + dir.y * sDist;
    eye.z = sTarget.z + dir.z * sDist;

    // a frame with the handedness of EvilEngine's own camera matrix
    at.x = -dir.x;
    at.y = -dir.y;
    at.z = -dir.z;
    worldUp.x = 0.0f;
    worldUp.y = 1.0f;
    worldUp.z = 0.0f;
    right.cross(worldUp, at);
    right.normalize();
    up.cross(at, right);
    {
        const xMat4x3& ee = globals.cam->mat;
        xVec3 c;
        c.cross(ee.up, ee.at);
        if (c.dot(ee.right) < 0.0f) {
            right.x = -right.x;
            right.y = -right.y;
            right.z = -right.z;
        }
    }
    sCamMat = globals.cam->mat; // keeps any flags the matrix carries
    sCamMat.right = right;
    sCamMat.up = up;
    sCamMat.at = at;
    sCamMat.pos = eye;
}

// ----------------------------------------------------------------------------
// Viewports
// ----------------------------------------------------------------------------

static void HalfRect(RwCamera* cam, S32 pass, S32* x, S32* y, S32* w, S32* h)
{
    RwRaster* ras = RwCameraGetRaster(cam);
    S32 fw = ras ? RwRasterGetWidth(ras) : 640;
    S32 fh = ras ? RwRasterGetHeight(ras) : 448;
    S32 top = fh / 2 - SPLIT_DIVIDER / 2;

    *x = 0;
    *w = fw;
    if (pass == 0) {
        *y = 0;
        *h = top;
    } else {
        *y = top + SPLIT_DIVIDER;
        *h = fh - *y;
    }
}

static void SetViewport(RwCamera* cam, S32 pass)
{
    S32 x, y, w, h;

    if (pass < 0) {
        RwRaster* ras = RwCameraGetRaster(cam);
        x = y = 0;
        w = ras ? RwRasterGetWidth(ras) : 640;
        h = ras ? RwRasterGetHeight(ras) : 448;
    } else {
        HalfRect(cam, pass, &x, &y, &w, &h);
    }
    GXSetViewport((f32)x, (f32)y, (f32)w, (f32)h, 0.0f, 1.0f);
    GXSetScissor(x, y, w, h);
}

void zGoolSplit_CameraBegun(RwCamera* camera)
{
    if (sPass >= 0 && globals.screen && camera == globals.screen->icam)
        SetViewport(camera, sPass);
}

// black bar between the halves
static void DrawDivider(RwCamera* cam)
{
    RwIm2DVertex v[4];
    S32 x, y, w, h;
    F32 top, bottom, nsz = RwIm2DGetNearScreenZ(), rcz = 1.0f / RwCameraGetNearClipPlane(cam);
    S32 i;

    HalfRect(cam, 0, &x, &y, &w, &h);
    top = (F32)(y + h);
    bottom = top + SPLIT_DIVIDER;
    for (i = 0; i < 4; i++) {
        RwIm2DVertexSetScreenX(&v[i], (i & 2) ? (F32)w : 0.0f);
        RwIm2DVertexSetScreenY(&v[i], (i & 1) ? bottom : top);
        RwIm2DVertexSetScreenZ(&v[i], nsz);
        RwIm2DVertexSetRecipCameraZ(&v[i], rcz);
        RwIm2DVertexSetIntRGBA(&v[i], 0, 0, 0, 255);
        RwIm2DVertexSetU(&v[i], 0.0f, rcz);
        RwIm2DVertexSetV(&v[i], 0.0f, rcz);
    }
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, v, 4);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
    zRenderStateSetDirty(k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST);
}

// ----------------------------------------------------------------------------
// Drawing
// ----------------------------------------------------------------------------

void zGoolSplit_Render(void (*render3D)())
{
    RwCamera* cam = globals.screen->icam;
    RwV2d window, half;
    xMat4x3 screenMat, camMat;
    F32 dt = sTimeElapsed;

    UpdateCamera(dt);

    RwCameraEndUpdate(cam);

    // each half shows the full width and half the height
    window = *RwCameraGetViewWindow(cam);
    half.x = window.x;
    half.y = window.y * 0.5f;
    RwCameraSetViewWindow(cam, &half);

    // top: EvilEngine's camera
    sPass = 0;
    if (RwCameraBeginUpdateWrapper(cam)) {
        render3D();
        RwCameraEndUpdate(cam);
    }

    // bottom: Crash's camera. Code that places things by the camera (billboards, glares,
    // level of detail) reads globals.cam->mat, so it moves too.
    screenMat = *(xMat4x3*)RwFrameGetMatrix(RwCameraGetFrame(cam));
    camMat = globals.cam->mat;
    iCameraUpdatePos(cam, &sCamMat);
    globals.cam->mat = sCamMat;
    sTimeElapsed = 0.0f; // the scene's time already passed in the top half
    sPass = 1;
    if (RwCameraBeginUpdateWrapper(cam)) {
        render3D();
        RwCameraEndUpdate(cam);
    }
    sTimeElapsed = dt;
    globals.cam->mat = camMat;
    iCameraUpdatePos(cam, &screenMat);

    // back to the whole screen for what's drawn over it
    sPass = -1;
    RwCameraSetViewWindow(cam, &window);
    RwCameraBeginUpdateWrapper(cam);
    SetViewport(cam, -1);
    DrawDivider(cam);
}

void zGoolSplit_SceneExit()
{
    sCheckedLid = (lid_t)-1;
    sWillInLevel = 0;
    sCamValid = 0;
    sDist = 0.0f;
    sPass = -1;
}
