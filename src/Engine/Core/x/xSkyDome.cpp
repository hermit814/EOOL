#include "xCommon.h"
#include "xSkyDome.h"

#include "xPad.h"
#include "zEvent.h"
#include "iCamera.h"
#include "zPlayerContainer.h"
#if RAT
#include "zBase.h"
#include "zRenderState.h"
#else
#include "xRenderState.h"
#endif

#include "decomp.h"

struct SkyDomeInfo
{
    xEnt* ent;
    S32 sortorder;
    S32 lockXZ;
    S32 lockY;
#if RAT
    S32 zReadWrite;
#endif
};

#if RAT || ROTU
#define MAX_SKYDOME_OBJECTS 16
#else
#define MAX_SKYDOME_OBJECTS 8
#endif

static SkyDomeInfo sSkyList[MAX_SKYDOME_OBJECTS];
static S32 sSkyCount;

void xSkyDome_EmptyRender(xEnt*)
{
}

void xSkyDome_Setup()
{
    sSkyCount = 0;
}

#if RAT
void xSkyDome_AddEntity(xEnt* ent, S32 sortorder, S32 lockY, S32 lockXZ, S32 ZReadWrite)
#else
void xSkyDome_AddEntity(xEnt* ent, S32 sortorder, S32 lockY, S32 lockXZ)
#endif
{
    if (xSkyDome_EntityIsSkyDome(ent)) {
        S32 index = (S32)ent->user_data;
        xASSERT_L(64, (index >= 0) && (index < sSkyCount));
        SkyDomeInfo& info = sSkyList[index];
        xASSERT_L(66, info.ent == ent);
        return;
    }

    bool inList = false;
    S32 i, j;
    for (i = 0; i < sSkyCount; i++) {
        if (sSkyList[i].ent == ent) {
            S32 index = (S32)ent->user_data;
            xASSERT_L(78, index == i);
#if RAT || ROTU
            inList = true;
            break;
#else
            return;
#endif
        }
    }
    xASSERT_L(83, sSkyCount < MAX_SKYDOME_OBJECTS);
    if (!inList) {
        for (i = 0; i < sSkyCount; i++) {
            if (sortorder < sSkyList[i].sortorder) {
                break;
            }
        }
        for (j = sSkyCount-1; j >= i; j--) {
            sSkyList[j+1] = sSkyList[j];
            sSkyList[j+1].ent->user_data = (void*)(j+1);
        }
        sSkyList[i].ent = ent;
        sSkyList[i].sortorder = sortorder;
        sSkyList[i].lockY = lockY;
        sSkyList[i].lockXZ = lockXZ;
#if RAT
        sSkyList[i].zReadWrite = ZReadWrite;
#endif
        sSkyCount++;
        ent->user_data = (void*)i;
#if RAT || ROTU
        ent->model->Flags &= (U16)~ModelInstance_Render;
#endif
    }

    ent->render = xSkyDome_EmptyRender;
#if !RAT && !ROTU
    ent->model->Flags &= (U16)~ModelInstance_Render;
#endif
    ent->baseFlags &= (U16)~k_XBASE_RECEIVES_SHADOWS;
#if RAT
    if (ent->baseType == eBaseTypePlatform) {
        ent->baseFlags |= k_XBASE_NO_UPDATE_CULL;
    }
#endif

    zEntEvent(ent, eEventCollisionOff);
    zEntEvent(ent, eEventCameraCollideOff);
}

void xSkyDome_Render()
{
    RwCamera* cam = RwCameraGetCurrentCamera();
    RwFrame* camframe = RwCameraGetFrame(cam);
    RwMatrix* cammat = RwFrameGetMatrix(camframe);
#if !RAT
    RwReal far_clip = RwCameraGetFarClipPlane(cam);
#endif

    RwCameraEndUpdate(cam);

#if RAT
    if (sSkyCount > 0) {
        RwReal far_clip = RwCameraGetFarClipPlane(cam);
#endif
        RwCameraSetFarClipPlane(cam, 10000.0f);
#if RAT
        RwCameraBeginUpdateWrapper(cam);
        zRenderState(eRenderStateSkyDomeBack);

        S32 useZBuf = FALSE;
#else
        RwRGBA color = { 0, 0, 0, 0 };
        RwCameraClear(cam, &color, (rwCAMERACLEARZ|rwCAMERACLEARSTENCIL));
        RwCameraBeginUpdateWrapper(cam);
#if ROTU
        xRenderStateZModesSet(FALSE, FALSE);
#else
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
#endif
#endif

        for (S32 i = 0; i < sSkyCount; i++) {
            xEnt* ent = sSkyList[i].ent;
#if !RAT && !ROTU
            ent->render = xSkyDome_EmptyRender;
#endif
            ent->model->Flags &= (U16)~ModelInstance_Render;

            if (!ent->model || !xEntIsVisible(ent)) {
                continue;
            }

            RwV3d oldpos;
            oldpos = ent->model->Mat->pos;
            if (sSkyList[i].lockXZ) {
                ent->model->Mat->pos.x = cammat->pos.x;
                ent->model->Mat->pos.z = cammat->pos.z;
            }
            if (sSkyList[i].lockY) {
                ent->model->Mat->pos.y = cammat->pos.y;
            }
            if (!xModelCullSingle(ent->model)) {
#if DEBUG || RELEASE
                if (xModelRenderLogEnabled())
                    xModelRenderLogSetEntity(ent);
#endif
#if RAT
                if (useZBuf != sSkyList[i].zReadWrite) {
                    xASSERT_DESIGN_L(202, i != 0 || !sSkyList[i].zReadWrite,
                                     "ART/DESIGN: Outermost SkyDome layer must have \"Set SkyDome\" parameter 4 set to 0!");
                    xASSERT_DESIGN_L(204, !useZBuf,
                                     "ART/DESIGN: Got a flat layer (parameter 4 = 0) layer after a non-flat layer");
                    useZBuf = sSkyList[i].zReadWrite;
                    if (useZBuf) {
                        zRenderState(eRenderStateSkyDome3D);
                    }
                }
                else if (i == 1 && !sSkyList[i].zReadWrite) {
                    zRenderState(eRenderStateSkyDomeFlat);
                }
#endif
                iModelRender(ent->model->Data, ent->model->Mat);
            }
            ent->model->Mat->pos = oldpos;
        }

        RwCameraEndUpdate(cam);
        RwCameraSetFarClipPlane(cam, far_clip);
#if RAT
    }

    RwRGBA color = { 0, 0, 0, 0 };
    RwCameraClear(cam, &color, (rwCAMERACLEARZ|rwCAMERACLEARSTENCIL));
#endif
    RwCameraBeginUpdateWrapper(cam);
}

DECOMP_FORCEACTIVE("xSkyDome_EntityIsSkyDome(ent)")
