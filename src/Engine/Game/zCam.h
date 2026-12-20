#ifndef ZCAM_H
#define ZCAM_H

#include "zCamPlayer.h"

struct zScene;

#if !RAT && !ROTU
enum zcam_mode_enum
{
    ZCAM_MODE_INVALID = -1,
    ZCAM_MODE_DEFAULT = 0,
    ZCAM_MODE_FOLLOW = ZCAM_MODE_DEFAULT,
    ZCAM_MODE_MAX
};
#endif

#if RAT || ROTU
void zCamSceneEnter(zScene& scene);
#else
void zCamSceneEnter(zScene& scene, const xMat4x3& mat);
#endif
void zCamSceneExit();
#if RAT || ROTU
void zCamReset(bool refreshCameraTarget = true);
#else
void zCamReset(const xMat4x3& mat);
#endif
void zCamSetCamera(U32 cameraID, bool forceRestart);
void zCamSceneSetup();
void zCamHalfAngleIntercept(xVec3& o, const xVec3& A, const xVec3& B, const xVec3& C);
xVec3& zCamLookPlayer();
xVec3& zCamCurveTarget(); // UNUSED
xVec3& zCamTransitionTarget();
void zCamSetYTracking(bool enable);
bool zCamIsChangingFocus();
F32 zCamFloorMountY();
void zCamUpdate(F32 dt);
void zCamPrepareRender();
void zCamBeginRender();
void zCamEndRender();
#if !RAT && !ROTU
void zCamSetMode(zcam_mode_enum mode);
#endif
zCamPlayer* zCamGetDefault();
xCam* zCamGetPrimary();
void zCamAdd(xCam& cam, bool force_cut);
void zCamRemove(xCam& cam, bool force_cut);
void zCamInputEnable(U32 owner); // UNUSED
void zCamInputDisable(U32 owner); // UNUSED
U32 zCamInputIsDisabled(); // UNUSED
void zCamSetStartOrientation(U32 pointer_id);
void zCamSetStartOrientation(F32 yaw, F32 pitch, F32 roll);
F32 zCamGetCameraPlayerAudioBias();
bool zCamGetDebugMode(xMat4x3** ppDebugCamMtx);
xMat4x3& zCamGetMatrix();
void zCamExitDebugCam();

inline void zCamTrackGround(bool track)
{
    static bool sTrackGround = track;
}

#endif
