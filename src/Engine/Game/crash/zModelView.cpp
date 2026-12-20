#include "xCommon.h"
#include "crash/zModelView.h"
#include "crash/zAnimConvert.h"
#include "crash/zDebugView.h"

#include "iCamera.h"
#include "iAnim.h"
#include "iModel.h"
#include "iTime.h"
#include "xCam.h"
#include "xFont.h"
#include "xLightKit.h"
#include "xMath.h"
#include "xMath3.h"
#include "xModel.h"
#include "xModelPipe.h"
#include "xPad.h"
#include "xString.h"
#include "xTRC.h"
#include "xstransvc.h"
#include "zGlobals.h"
#include "zRenderState.h"
#include "zScene.h"

#include <rwcore.h>
#include <rpworld.h>
#include <rpskin.h>
#include <stdio.h>

S32 gModelViewEnabled = 1;

#define MV_LIST_MAX 4096
#define MV_DIGITS 8
#define MV_VIEW_DIST 10.0f   // meters in front of the camera
#define MV_FILL 0.8f         // of the screen's height the model fills at zoom 1
#define MV_TURN_SPEED 3.0f   // radians per second at full stick
#define MV_ZOOM_SPEED 1.5f   // doublings per second at full stick

// The three kinds of asset the viewer picks, in the order Y cycles through them
enum
{
    MV_MODE_MODL,
    MV_MODE_LKIT,
    MV_MODE_ANIM,
    MV_MODE_COUNT
};

struct zModelViewPicker
{
    U32 type;        // asset type tag
    const char* label;
    U32 more[3];     // other asset types listed with it (0: none)
    U32 id;          // the ID being entered
    S32 column;      // its selected digit, 0: most significant
    U32 list[MV_LIST_MAX]; // the open assets of this type, sorted
    S32 count;
    S32 total;       // as xSTAssetCountByType counted
    U32 scene;
};

static zModelViewPicker sPick[MV_MODE_COUNT] = {
    { 'MODL', "MODL (model)" },
    { 'LKIT', "LKIT (light kit)" },
    { 'ANIM', "ANIM/BNIM/SKA/ANM (animation)", { 'BNIM', 'SKA ', 'ANM ' } },
};

static S32 sOpen;
static S32 sMode;

// the debug display menu (Y)
struct zModelViewMenuItem
{
    const char* label;
    U32 flag;
};

static const zModelViewMenuItem sMenu[] = {
    { "Wireframe", DV_WIREFRAME },
    { "Bounding volumes", DV_BOUNDS },
    { "Vertex normals", DV_NORMALS },
    { "Skeleton", DV_SKELETON },
    { "Frame axes", DV_AXES },
    { "Statistics", DV_STATS },
    { "Highlight material", DV_HIGHLIGHT },
    { "Full-bright lighting", DV_FULLBRIGHT },
    { "Textures off", DV_NOTEXTURES },
    { "Show in gameplay", DV_GAMEPLAY },
};
#define MV_MENU_COUNT ((S32)(sizeof(sMenu) / sizeof(sMenu[0])))

static S32 sMenuOpen; // the debug display mode: after ANIM in the Y cycle
#define MV_MODE_DEBUG MV_MODE_COUNT
#define MV_MODE_CYCLE (MV_MODE_COUNT + 1)
static S32 sMenuSel;
static F32 sFrameMs;

// what's loaded
static xModelInstance* sModel;
static U32 sModelID;
static RwMatrix* sModelMat;
static RwSphere sSphere; // model space, the whole chain
static S32 sAtomics, sVerts, sTris;
static U32 sModelScene;
static U32 sLightKitID; // applied to the model (0: none, the scene's lighting)
static xLightKit* sLightKit;
static U32 sAnimID;     // played on the model (0: none)
static void* sAnim;
static F32 sAnimTime, sAnimDuration;
static S32 sAnimBones;
static F32 sYaw, sPitch, sZoom = 1.0f;
static char sMessage[112];
static S32 sShowText = 1; // Z alone toggles the text

// the pad, read before the game's copy is cleared
static U32 sOn, sPressed;
static S8 sStickX, sStickY, sCX, sCY;

// animation work buffers (bone 0 is the root)
static xQuat sQuat[IANIM_MAX_BONES + 1];
static xVec3 sTran[IANIM_MAX_BONES + 1];

static U32 SceneID()
{
    return globals.sceneCur ? globals.sceneCur->sceneID : 0;
}

// ----------------------------------------------------------------------------
// The assets of each type in the open HIP/HOP files
// ----------------------------------------------------------------------------

// The number of assets of the picker's types
static S32 CountTypes(const zModelViewPicker* p)
{
    S32 t, n = xSTAssetCountByType(p->type);
    for (t = 0; t < 3; t++) {
        if (p->more[t])
            n += xSTAssetCountByType(p->more[t]);
    }
    return n;
}

static void BuildList(zModelViewPicker* p)
{
    S32 i, j, t;

    p->count = 0;
    p->total = CountTypes(p);
    p->scene = SceneID();
    for (t = 0; t < 4; t++) {
        U32 type = t == 0 ? p->type : p->more[t - 1];
        S32 count = type ? xSTAssetCountByType(type) : 0;
        for (i = 0; i < count && p->count < MV_LIST_MAX; i++) {
            PKRAssetTOCInfo info;
            U32 id;
            if (!xSTGetAssetInfoByType(type, i, &info) || !info.aid)
                continue;
            id = info.aid;
            // sorted, without duplicates (the same asset in a HIP and a HOP)
            for (j = p->count; j > 0 && p->list[j - 1] > id; j--)
                ;
            if (j > 0 && p->list[j - 1] == id)
                continue;
            memmove(&p->list[j + 1], &p->list[j], (p->count - j) * sizeof(U32));
            p->list[j] = id;
            p->count++;
        }
    }
}

static void RefreshList(zModelViewPicker* p)
{
    if (p->scene != SceneID() || p->total != CountTypes(p))
        BuildList(p);
}

static S32 FindInList(const zModelViewPicker* p, U32 id)
{
    S32 lo = 0, hi = p->count - 1;
    while (lo <= hi) {
        S32 mid = (lo + hi) / 2;
        if (p->list[mid] == id)
            return mid;
        if (p->list[mid] < id)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return -1;
}

// The nearest open ID of the mode's type above (dir > 0) or below the one entered, wrapping
static void StepToNearest(zModelViewPicker* p, S32 dir)
{
    S32 i;

    RefreshList(p);
    if (!p->count) {
        sprintf(sMessage, "No %s assets in the open HIP/HOP files", p->label);
        return;
    }
    if (dir > 0) {
        for (i = 0; i < p->count && p->list[i] <= p->id; i++)
            ;
        p->id = i < p->count ? p->list[i] : p->list[0];
    } else {
        for (i = p->count - 1; i >= 0 && p->list[i] >= p->id; i--)
            ;
        p->id = i >= 0 ? p->list[i] : p->list[p->count - 1];
    }
    sMessage[0] = '\0';
}

// The asset with the entered ID, if one of the mode's type is open
static void* FindPicked(zModelViewPicker* p, U32 id)
{
    RefreshList(p);
    if (FindInList(p, id) < 0) {
        sprintf(sMessage, "No %s asset 0x%08X in the open HIP/HOP files", p->label, id);
        return NULL;
    }
    {
        // animations in ANIM's format: SKA and ANM assets converted (zAnimConvert)
        void* data = p->type == 'ANIM' ? zAnimConvert_FindAnim(id, NULL) : xSTFindAsset(id, NULL);
        if (!data)
            sprintf(sMessage, p->type == 'ANIM' ? "Animation 0x%08X isn't loaded or couldn't be converted"
                                                : "Asset 0x%08X isn't loaded",
                    id);
        return data;
    }
}

// ----------------------------------------------------------------------------
// Loading
// ----------------------------------------------------------------------------

static S32 ModelValid()
{
    return sModel && sModelMat && sModelScene == SceneID();
}

static void ApplyLightKit()
{
    xModelInstance* m;

    if (!ModelValid())
        return;
    for (m = sModel; m; m = m->Next)
        xModelSetLightKit(m, sLightKit, 0.0f); // NULL: the scene's lighting
}

// ----------------------------------------------------------------------------
// The model's settings from its PIPT entry (render pipeline, blending, layer, culling, light
// mode...), atomic by atomic, as the scene assigns them (zScene PipeForAllSceneModels): the
// first entry in the open PIPT assets that names the model (its ID, or its name + ".dff")
// and claims the atomic's bit (bit i: the i-th atomic of the model) wins; atomics that no
// entry claims get the default pipe.
// ----------------------------------------------------------------------------

static S32 sPiptHits; // atomics a PIPT entry set

static xModelPipe PipeFromPIPT(U32 modelID, S32 atomicIndex, RpAtomic* atomic, S32* found)
{
    U32 remain = 0xFFFFFFFF, bit = 1u << atomicIndex;
    S32 tables = xSTAssetCountByType('PIPT'), j, k;

    *found = 0;
    for (j = 0; j < tables; j++) {
        S32* data = (S32*)xSTFindAssetByType('PIPT', j, NULL);
        S32 count;
        xModelPipeTable* table;

        if (!data)
            continue;
        count = data[0];
        table = (xModelPipeTable*)(data + 1);
        for (k = 0; k < count; k++) {
            U32 claimed;
            if (modelID != table[k].ModelHashID && modelID != xStrHashCat(table[k].ModelHashID, ".dff"))
                continue;
            claimed = remain & table[k].SubObjectBits;
            if (claimed & bit) {
                xModelPipe pipe = table[k].Pipe;
                // a model with bones can't use the CLONE pipeline (as the scene forces it)
                if ((pipe.Flags & ePIPELINE_MASK) == ePIPELINE_CLONE && iModelNumBones(atomic)) {
                    pipe.Flags &= ~ePIPELINE_MASK;
                    pipe.Flags |= ePIPELINE_CLIP;
                }
                *found = 1;
                return pipe;
            }
            remain &= ~claimed;
        }
    }
    return modelDefaultPipe;
}

static void ApplyPIPT(U32 modelID)
{
    xModelInstance* m;
    S32 i = 0, found;

    sPiptHits = 0;
    for (m = sModel; m; m = m->Next, i++) {
        xModelPipe pipe = PipeFromPIPT(modelID, i, m->Data, &found);
        if (!found && m->Bucket)
            continue; // no entry: keep what the scene's buckets gave it
        m->Pipe = pipe;
        sPiptHits += found;
        // as xModelInstanceAlloc: blended models draw in the alpha layer
        if (!m->Pipe.Layer) {
            bool forceopaque = (m->Pipe.Flags & eFORCEOPAQUE_MASK) != 0;
            bool nosrcblend = ((m->Pipe.Flags >> eSRCBLEND_SHIFT) & 0xf) == 0;
            bool nodestblend = ((m->Pipe.Flags >> eDESTBLEND_SHIFT) & 0xf) == 0;
            if (!(forceopaque || (nosrcblend && nodestblend)))
                m->Pipe.Layer = 21;
        }
    }
}

// The rest pose of a rigged atomic: every bone where the skin was bound (the inverse of its
// skin-to-bone matrix), so the mesh shows as it was modeled
static void RestPose(xModelInstance* m)
{
    RpGeometry* g = RpAtomicGetGeometry(m->Data);
    RpSkin* skin = g ? RpSkinGeometryGetSkin(g) : NULL;
    const RwMatrix* toBone;
    S32 i, n;

    if (!skin || !m->BoneCount || !m->Mat)
        return;
    toBone = RpSkinGetSkinToBoneMatrices(skin);
    n = RpSkinGetNumBones(skin);
    if (n > m->BoneCount)
        n = m->BoneCount;
    for (i = 0; i < n; i++)
        RwMatrixInvert(&m->Mat[i + 1], &toBone[i]);
}

static void UnloadModel()
{
    if (ModelValid())
        xModelInstanceFree(sModel, false);
    sModel = NULL; // (a model from an earlier scene went with its pool)
    sModelMat = NULL;
    sModelID = 0;
}

static void LoadModel(U32 id)
{
    RpAtomic* atomic = (RpAtomic*)FindPicked(&sPick[MV_MODE_MODL], id);
    xModelInstance* m;

    if (!atomic)
        return;
    UnloadModel();

    sModel = xModelInstanceAlloc(atomic, NULL, 0);
    if (!sModel) {
        sprintf(sMessage, "The model pool is full: can't load 0x%08X", id);
        return;
    }
    sModel->modelID = id;
    sModelMat = sModel->Mat;
    sModelID = id;
    sModelScene = SceneID();
    while ((atomic = iModelFile_RWMultiAtomic(atomic)) != NULL) {
        xModelInstance* child = xModelInstanceAlloc(atomic, NULL, ModelInstance_NoMatrices);
        if (!child)
            break;
        xModelInstanceAttach(child, sModel);
    }

    // statistics and the bounding sphere of the whole model, as clmpview shows
    sAtomics = sVerts = sTris = 0;
    for (m = sModel; m; m = m->Next) {
        RwSphere* s = RpAtomicGetBoundingSphere(m->Data);
        RpGeometry* g = RpAtomicGetGeometry(m->Data);
        if (!m->Mat)
            m->Mat = sModelMat;
        sAtomics++;
        if (g) {
            sVerts += RpGeometryGetNumVertices(g);
            sTris += RpGeometryGetNumTriangles(g);
        }
        if (m == sModel) {
            sSphere = *s;
        } else {
            F32 dx = s->center.x - sSphere.center.x, dy = s->center.y - sSphere.center.y,
                dz = s->center.z - sSphere.center.z;
            F32 d = xsqrt(dx * dx + dy * dy + dz * dz);
            if (d + s->radius > sSphere.radius)
                sSphere.radius = d + s->radius;
        }
    }
    if (sSphere.radius < 0.001f)
        sSphere.radius = 0.001f;
    ApplyPIPT(id);
    sYaw = M_PI; // facing the camera
    sPitch = 0.0f;
    sZoom = 1.0f;
    sMessage[0] = '\0';
    ApplyLightKit(); // the light kit and animation picked carry over to the new model
    sAnimTime = 0.0f;
}

static void LoadLightKit(U32 id)
{
    xLightKit* lkit = (xLightKit*)FindPicked(&sPick[MV_MODE_LKIT], id);

    if (!lkit)
        return;
    sLightKit = lkit; // prepared when the scene loaded (zScene)
    sLightKitID = id;
    ApplyLightKit();
    sMessage[0] = '\0';
}

static void LoadAnim(U32 id)
{
    void* raw = FindPicked(&sPick[MV_MODE_ANIM], id);
    S32 bones;

    if (!raw)
        return;
    bones = iAnimBoneCount(raw);
    if (bones <= 0 || bones > IANIM_MAX_BONES) {
        sprintf(sMessage, "Animation 0x%08X has %d bones: can't play it", id, bones);
        return;
    }
    sAnim = raw;
    sAnimID = id;
    sAnimBones = bones;
    sAnimDuration = iAnimDuration(raw);
    sAnimTime = 0.0f;
    sMessage[0] = '\0';
}

// The model posed by the animation at sAnimTime, as xAnimPlayEval does it, or in its rest
// pose without one
static void PoseModel()
{
    xModelInstance* m;

    if (!ModelValid())
        return;
    if (sAnim && sModel->BoneCount >= 2 && sModel->BoneCount <= IANIM_MAX_BONES && sAnimBones <= sModel->BoneCount) {
        memset(sTran, 0, sizeof(sTran));
        memset(sQuat, 0, sizeof(sQuat));
        iAnimEval(sAnim, sAnimTime, 0x2, sTran + 1, sQuat + 1);
        iModelAnimMatrices(sModel->Data, sQuat, sTran, sModel->Mat + 1);
    } else {
        RestPose(sModel);
    }
    for (m = sModel->Next; m; m = m->Next) {
        if (m->BoneCount && m->Mat && m->Mat != sModelMat)
            RestPose(m);
    }
}

// ----------------------------------------------------------------------------
// Input (each press acts once; nothing repeats while held)
// ----------------------------------------------------------------------------

static F32 Stick(S32 raw)
{
    const S32 inner = 40, outer = 127; // as zGame normalizes the active pad
    F32 v;
    if (raw > -inner && raw < inner)
        return 0.0f;
    v = raw > 0 ? (F32)(raw - inner) / (outer - inner) : (F32)(raw + inner) / (outer - inner);
    return v > 1.0f ? 1.0f : (v < -1.0f ? -1.0f : v);
}

static void ChangeDigit(zModelViewPicker* p, S32 delta)
{
    S32 shift = (MV_DIGITS - 1 - p->column) * 4;
    U32 digit = (p->id >> shift) & 0xF;
    digit = (digit + delta) & 0xF;
    p->id = (p->id & ~(0xFu << shift)) | (digit << shift);
    sMessage[0] = '\0';
}

static void MenuInput();
static void AssetInput(zModelViewPicker* p);
static void ModelInput(F32 dt);

static void HandleInput(F32 dt)
{
    static U32 sLastOn;
    static S32 sZAlone; // Z went down, and nothing else has been pressed with it yet
    zModelViewPicker* p = &sPick[sMode < MV_MODE_COUNT ? sMode : 0];

    // Z alone (pressed and let go with no other button) shows / hides the text. It acts on
    // release so Z + Start (close) and Z + L / R don't toggle it.
    if (sPressed & k_XPAD_E)
        sZAlone = 1;
    else if (sPressed)
        sZAlone = 0;
    if ((sLastOn & k_XPAD_E) && !(sOn & k_XPAD_E)) {
        if (sZAlone)
            sShowText = !sShowText;
        sZAlone = 0;
    }
    sLastOn = sOn;

    if (sPressed & k_XPAD_C) { // Y on a GameCube controller: MODL -> LKIT -> ANIM -> debug displays
        sMode = (sMode + 1) % MV_MODE_CYCLE;
        sMenuOpen = sMode == MV_MODE_DEBUG;
        if (!sMenuOpen) {
            p = &sPick[sMode];
            RefreshList(p);
            if (!p->id && p->count)
                p->id = p->list[0];
        }
        sMessage[0] = '\0';
    }

    if (sMenuOpen) {
        MenuInput();
    } else {
        AssetInput(p);
    }

    if (sPressed & k_XPAD_B) { // X on a GameCube controller
        sYaw = M_PI;
        sPitch = 0.0f;
        sZoom = 1.0f;
    }
    ModelInput(dt);
}

// The debug display menu: D-pad up / down picks an option, A (or left / right) turns it on
// or off; on the material highlight, left / right picks the material. Y goes on to MODL.
static void MenuInput()
{
    const zModelViewMenuItem* item;

    if (sPressed & k_XPAD_UP)
        sMenuSel = (sMenuSel + MV_MENU_COUNT - 1) % MV_MENU_COUNT;
    if (sPressed & k_XPAD_DOWN)
        sMenuSel = (sMenuSel + 1) % MV_MENU_COUNT;
    item = &sMenu[sMenuSel];
    if (item->flag == DV_HIGHLIGHT && (sPressed & (k_XPAD_LEFT | k_XPAD_RIGHT))) {
        S32 n = ModelValid() ? zDebugView_MaterialCount(sModel) : 0;
        if (n > 0) {
            gDebugViewMaterial += (sPressed & k_XPAD_RIGHT) ? 1 : -1;
            gDebugViewMaterial = (gDebugViewMaterial + n) % n;
            gDebugViewFlags |= DV_HIGHLIGHT;
        }
    } else if (sPressed & (k_XPAD_A | k_XPAD_LEFT | k_XPAD_RIGHT)) {
        gDebugViewFlags ^= item->flag;
    }
}

static void AssetInput(zModelViewPicker* p)
{
    if (sPressed & k_XPAD_UP)
        ChangeDigit(p, 1);
    if (sPressed & k_XPAD_DOWN)
        ChangeDigit(p, -1);
    if (sPressed & k_XPAD_LEFT)
        p->column = (p->column + MV_DIGITS - 1) % MV_DIGITS;
    if (sPressed & k_XPAD_RIGHT)
        p->column = (p->column + 1) % MV_DIGITS;

    // L / R (L2 / R2 when Z is held)
    if (sPressed & (k_XPAD_R1 | k_XPAD_R2))
        StepToNearest(p, 1);
    if (sPressed & (k_XPAD_L1 | k_XPAD_L2))
        StepToNearest(p, -1);

    if (sPressed & k_XPAD_A) {
        if (sMode == MV_MODE_MODL)
            LoadModel(p->id);
        else if (sMode == MV_MODE_LKIT)
            LoadLightKit(p->id);
        else
            LoadAnim(p->id);
    }
    if (sPressed & k_XPAD_D) { // B on a GameCube controller: let go of this mode's asset
        if (sMode == MV_MODE_MODL) {
            UnloadModel();
            sprintf(sMessage, "Model unloaded");
        } else if (sMode == MV_MODE_LKIT) {
            sLightKit = NULL;
            sLightKitID = 0;
            ApplyLightKit();
            sprintf(sMessage, "Light kit removed: the scene's lighting");
        } else {
            sAnim = NULL;
            sAnimID = 0;
            sprintf(sMessage, "Animation stopped");
        }
    }
}

static void ModelInput(F32 dt)
{
    // the model: rotate with the stick, zoom with the C-stick (clmpview's controls)
    if (sModel) {
        F32 x = Stick(sStickX), y = Stick(sStickY), c = Stick(sCY);
        sYaw = xClampAngle0_2PI(sYaw + x * xabs(x) * MV_TURN_SPEED * dt);
        sPitch += -y * xabs(y) * MV_TURN_SPEED * dt; // pushing up (negative) tips it toward you
        if (sPitch > 1.5f)
            sPitch = 1.5f;
        if (sPitch < -1.5f)
            sPitch = -1.5f;
        if (c != 0.0f) {
            sZoom *= xpow(2.0f, -c * MV_ZOOM_SPEED * dt); // up (negative) zooms in
            if (sZoom < 0.05f)
                sZoom = 0.05f;
            if (sZoom > 20.0f)
                sZoom = 20.0f;
        }
    }

    // the animation loops
    if (sAnim && sAnimDuration > 0.0f) {
        sAnimTime += dt;
        while (sAnimTime >= sAnimDuration)
            sAnimTime -= sAnimDuration;
    }
}

void zModelView_PadUpdate(F32 dt)
{
    static U32 sPrevOn[k_XPAD_MAX]; // each controller's real buttons last frame
    xPad* pad;
    S32 port = -1, i;
    U32 on, edge;

    if (!gModelViewEnabled) {
        sOpen = 0;
        return;
    }
    if (!xTRCPadGetPadPort(port, TRC_PadActive))
        port = 0;
    if (port < 0 || port >= k_XPAD_MAX)
        return;
    pad = &mPad[port];
    if (pad->state != ePad_Enabled)
        return;

    // Presses are found here, from the buttons as read now against last frame's. xPad's own
    // pressed can't be used: it compares against the on this function clears while the viewer
    // is open, so a held button would look newly pressed every frame.
    on = pad->on;
    edge = on & ~sPrevOn[port];
    sPrevOn[port] = on;

    // Z + Start
    if ((on & k_XPAD_E) && (edge & k_XPAD_START)) {
        sOpen = !sOpen;
        if (sOpen) {
            for (i = 0; i < MV_MODE_COUNT; i++) {
                BuildList(&sPick[i]);
                if (!sPick[i].id && sPick[i].count)
                    sPick[i].id = sPick[i].list[0];
            }
            sMessage[0] = '\0';
        } else {
            zDebugView_SetViewerModel(NULL);
            // the game sees no presses from buttons that were already down (xPad compares
            // against the cleared on of last frame)
            pad->pressed = 0;
            pad->on &= ~k_XPAD_START; // not a pause
            return;
        }
    }
    if (!sOpen)
        return;

    if (sModel && sModelScene != SceneID()) { // the scene changed under it
        sModel = NULL;
        sModelMat = NULL;
        sModelID = 0;
    }
    if ((sLightKit || sAnim) && sModelScene != SceneID()) { // their assets went with the scene
        sLightKit = NULL;
        sLightKitID = 0;
        sAnim = NULL;
        sAnimID = 0;
    }

    sOn = on;
    sPressed = edge;
    sStickX = pad->analog1.x;
    sStickY = pad->analog1.y;
    sCX = pad->analog2.x;
    sCY = pad->analog2.y;
    HandleInput(dt);

    // the game doesn't see this controller while the viewer is open
    pad->on = pad->pressed = pad->released = 0;
    pad->analog1.x = pad->analog1.y = 0;
    pad->analog2.x = pad->analog2.y = 0;
    memset(pad->value, 0, sizeof(pad->value));
    memset(pad->analog, 0, sizeof(pad->analog));
}

S32 zModelView_IsOpen()
{
    return sOpen;
}

// ----------------------------------------------------------------------------
// Drawing
// ----------------------------------------------------------------------------

// v in the camera's frame (x right, y up, z forward) to the world
static void CamToWorld(const xMat4x3* cam, F32 x, F32 y, F32 z, xVec3* out)
{
    out->x = cam->right.x * x + cam->up.x * y + cam->at.x * z;
    out->y = cam->right.y * x + cam->up.y * y + cam->at.y * z;
    out->z = cam->right.z * x + cam->up.z * y + cam->at.z * z;
}

static void PlaceModel(RwCamera* cam)
{
    const xMat4x3* cm = (const xMat4x3*)RwFrameGetLTM(RwCameraGetFrame(cam));
    xMat4x3* m = (xMat4x3*)sModelMat;
    F32 dist = MV_VIEW_DIST, far = RwCameraGetFarClipPlane(cam), s;
    F32 cy = icos(sYaw), sy = isin(sYaw), cp = icos(sPitch), sp = isin(sPitch);
    xVec3 c;

    if (dist > far * 0.5f)
        dist = far * 0.5f;
    s = dist * RwCameraGetViewWindow(cam)->y * MV_FILL / sSphere.radius / sZoom;

    // yaw about the camera's up, then pitch about its right: the model's axes in camera space
    CamToWorld(cm, cy * s, 0.0f, -sy * s, &m->right);
    CamToWorld(cm, sy * sp * s, cp * s, cy * sp * s, &m->up);
    CamToWorld(cm, sy * cp * s, -sp * s, cy * cp * s, &m->at);
    m->flags = 0;
    m->pad3 = 0;

    // the model's center at dist in front of the camera
    c.x = m->right.x * sSphere.center.x + m->up.x * sSphere.center.y + m->at.x * sSphere.center.z;
    c.y = m->right.y * sSphere.center.x + m->up.y * sSphere.center.y + m->at.y * sSphere.center.z;
    c.z = m->right.z * sSphere.center.x + m->up.z * sSphere.center.y + m->at.z * sSphere.center.z;
    m->pos.x = cm->pos.x + cm->at.x * dist - c.x;
    m->pos.y = cm->pos.y + cm->at.y * dist - c.y;
    m->pos.z = cm->pos.z + cm->at.z * dist - c.z;
}

static void Text(xfont& font, const char* s, F32 x, F32 y)
{
    font.irender(s, NSCREENX(x), NSCREENY(y));
}

static const char* NameOf(U32 id)
{
    const char* name = id ? xSTAssetName(id) : NULL;
    return (name && name[0]) ? name : "";
}

static xfont& MenuFont()
{
    static xfont font = xfont::create(1, NSCREENX(14.0f), NSCREENY(18.0f), 0.0f);
    return font;
}

static xfont& MenuHighlightFont()
{
    static xfont font = xfont::create(1, NSCREENX(14.0f), NSCREENY(18.0f), 0.0f);
    static S32 sInit;
    if (!sInit) {
        xColor yellow = { 0xFF, 0xE0, 0x40, 0xFF };
        font.color = yellow;
        sInit = 1;
    }
    return font;
}

// The debug display mode's menu (one line at a time: the picked one in yellow)
static void RenderMenu()
{
    char line[96];
    S32 i;
    F32 x = 32.0f, y = 32.0f;

    zRenderState(eRenderStateFont);
    MenuHighlightFont().start_render();
    Text(MenuHighlightFont(), "MODEL VIEWER (clmpview)              Z+START closes", x, y);
    y += 24.0f;
    Text(MenuHighlightFont(), "Mode: Debug displays   (Y: MODL > LKIT > ANIM > DEBUG)", x, y);
    MenuHighlightFont().stop_render();
    y += 30.0f;
    for (i = 0; i < MV_MENU_COUNT; i++) {
        S32 on = (gDebugViewFlags & sMenu[i].flag) != 0;
        xfont& font = i == sMenuSel ? MenuHighlightFont() : MenuFont();
        if (sMenu[i].flag == DV_HIGHLIGHT) {
            S32 n = ModelValid() ? zDebugView_MaterialCount(sModel) : 0;
            if (on && n)
                sprintf(line, "%c %s: %d of %d", i == sMenuSel ? '>' : ' ', sMenu[i].label, gDebugViewMaterial % n + 1, n);
            else
                sprintf(line, "%c %s: off", i == sMenuSel ? '>' : ' ', sMenu[i].label);
        } else {
            sprintf(line, "%c %s: %s", i == sMenuSel ? '>' : ' ', sMenu[i].label, on ? "on" : "off");
        }
        font.start_render();
        Text(font, line, x, y);
        font.stop_render();
        y += 20.0f;
    }
}

// Under the menu: the model's counts (with statistics on) and the menu's controls
static void RenderMenuFooter()
{
    char line[176];
    if ((gDebugViewFlags & DV_STATS) && ModelValid()) {
        zDebugViewStats st;
        zDebugView_GetStats(sModel, &st);
        sprintf(line, "Stats: %d atomics  %d vertices  %d triangles  %d materials  %d bones  %.1f ms",
                st.atomics, st.vertices, st.triangles, st.materials, st.bones, sFrameMs);
        MenuHighlightFont().start_render();
        Text(MenuHighlightFont(), line, 32.0f, 380.0f);
        MenuHighlightFont().stop_render();
    }
    MenuFont().start_render();
    Text(MenuFont(), "D-pad up/down: option   A: on/off   left/right: material   Y: next mode", 32.0f, 400.0f);
    Text(MenuFont(), "Stick: rotate   C-stick: zoom   X: reset view", 32.0f, 418.0f);
    MenuFont().stop_render();
}

// The displays in gameplay (the viewer closed): the lines on what was drawn, the counts
static void RenderGameplay()
{
    zDebugViewStats st;
    char line[160];

    zDebugView_DrawGameplay();
    if ((gDebugViewFlags & (DV_GAMEPLAY | DV_STATS)) != (DV_GAMEPLAY | DV_STATS))
        return;
    zDebugView_GetStats(NULL, &st);
    sprintf(line, "Models %d  Atomics %d  Vertices %d  Triangles %d  Materials %d  Bones %d   %.1f ms (%.0f fps)",
            st.models, st.atomics, st.vertices, st.triangles, st.materials, st.bones, sFrameMs,
            sFrameMs > 0.0f ? 1000.0f / sFrameMs : 0.0f);
    zRenderState(eRenderStateFont);
    {
        xfont& font = MenuFont();
        font.start_render();
        Text(font, line, 24.0f, 24.0f);
        font.stop_render();
    }
}

void zModelView_Render()
{
    RwCamera* cam;
    RwRGBA bg = { 32, 36, 44, 255 };
    char line[176], digits[MV_DIGITS * 3 + 1];
    zModelViewPicker* p = &sPick[sMode < MV_MODE_COUNT ? sMode : 0];
    S32 i, n, idx;
    F32 y;

    // the frame time, for the statistics
    {
        static iTime sLast;
        iTime now = iTimeGet();
        if (sLast)
            sFrameMs = iTimeDiffSec(sLast, now) * 1000.0f;
        sLast = now;
    }

    if (!sOpen) {
        zDebugView_SetViewerModel(NULL);
        if (globals.screen && globals.screen->icam)
            RenderGameplay();
        return;
    }
    if (!globals.screen || !(cam = globals.screen->icam))
        return;
    zDebugView_SetViewerModel(ModelValid() ? sModel : NULL);

    // the viewer's own screen, as clmpview clears to its background
    RwCameraEndUpdate(cam);
    RwCameraClear(cam, &bg, rwCAMERACLEARIMAGE | rwCAMERACLEARZ);
    RwCameraBeginUpdateWrapper(cam);

    if (ModelValid()) {
        PlaceModel(cam);
        PoseModel();
        // the bounds rigged models are culled by (animBound) come from xModelEval; without it
        // they're stale and the model blinks out. And drawn now, not into the scene's buckets,
        // which were drawn already this frame.
        xModelEval(sModel);
        zRenderState(eRenderStateOpaqueModels);
        {
            xModelInstance* m;
            for (m = sModel; m; m = m->Next)
                xModelRenderSingle(m);
        }
        zDebugView_DrawChain(sModel);
    }


    // the debug display mode: its menu in place of the asset text
    if (sMenuOpen) {
        if (!sShowText)
            return;
        RenderMenu();
        RenderMenuFooter();
        return;
    }

    // the text
    if (!sShowText)
        return;
    RefreshList(p);
    zRenderState(eRenderStateFont);
    {
        static xfont font = xfont::create(1, NSCREENX(14.0f), NSCREENY(18.0f), 0.0f);
        static xfont hl = xfont::create(1, NSCREENX(14.0f), NSCREENY(18.0f), 0.0f);
        xColor yellow = { 0xFF, 0xE0, 0x40, 0xFF };
        hl.color = yellow;

        hl.start_render();
        y = 32.0f;
        Text(hl, "MODEL VIEWER (clmpview)              Z+START closes", 32.0f, y);
        y += 24.0f;
        sprintf(line, "Mode: %s   (Y: MODL > LKIT > ANIM > DEBUG)", p->label);
        Text(hl, line, 32.0f, y);
        hl.stop_render();
        y += 22.0f;

        font.start_render();
        // the ID, the selected digit in brackets
        n = 0;
        for (i = 0; i < MV_DIGITS; i++) {
            char hex = "0123456789ABCDEF"[(p->id >> ((MV_DIGITS - 1 - i) * 4)) & 0xF];
            if (i == p->column)
                digits[n++] = '[';
            digits[n++] = hex;
            if (i == p->column)
                digits[n++] = ']';
        }
        digits[n] = '\0';
        sprintf(line, "ID: 0x%s   (%u)", digits, p->id);
        Text(font, line, 32.0f, y);
        y += 20.0f;

        sprintf(line, "Name: %s", NameOf(p->id)[0] ? NameOf(p->id) : "(no name in the open files)");
        Text(font, line, 32.0f, y);
        y += 20.0f;
        idx = FindInList(p, p->id);
        if (idx >= 0)
            sprintf(line, "%d of %d open - A %s", idx + 1, p->count,
                    sMode == MV_MODE_MODL ? "loads it" : (sMode == MV_MODE_LKIT ? "lights the model with it" : "plays it on the model"));
        else
            sprintf(line, "No asset of this type with this ID (%d open)", p->count);
        Text(font, line, 32.0f, y);
        y += 28.0f;

        // what's loaded
        if (ModelValid()) {
            sprintf(line, "Model: 0x%08X %s", sModelID, NameOf(sModelID));
            Text(font, line, 32.0f, y);
            y += 20.0f;
            sprintf(line, "  Atomics %d  Vertices %d  Triangles %d  Bones %d  Radius %.2f", sAtomics, sVerts, sTris,
                    sModel->BoneCount, sSphere.radius);
            Text(font, line, 32.0f, y);
            y += 20.0f;
            sprintf(line, "  PIPT: %d of %d atomics set by an entry (pipe flags 0x%08X, layer %d)", sPiptHits, sAtomics,
                    sModel->Pipe.Flags, sModel->Pipe.Layer);
            Text(font, line, 32.0f, y);
            y += 20.0f;
        } else {
            Text(font, "Model: none", 32.0f, y);
            y += 20.0f;
        }
        if (sLightKitID)
            sprintf(line, "Light kit: 0x%08X %s", sLightKitID, NameOf(sLightKitID));
        else
            sprintf(line, "Light kit: none (the scene's lighting)");
        Text(font, line, 32.0f, y);
        y += 20.0f;
        if (sAnimID) {
            sprintf(line, "Animation: 0x%08X %s  %.2f / %.2f s, %d bones", sAnimID, NameOf(sAnimID), sAnimTime,
                    sAnimDuration, sAnimBones);
            Text(font, line, 32.0f, y);
            y += 20.0f;
            if (ModelValid() && (sModel->BoneCount < 2 || sAnimBones > sModel->BoneCount)) {
                Text(font, "  (doesn't fit this model's skeleton: not shown)", 32.0f, y);
                y += 20.0f;
            }
        } else {
            Text(font, "Animation: none", 32.0f, y);
            y += 20.0f;
        }
        font.stop_render();

        if (sMessage[0]) {
            hl.start_render();
            Text(hl, sMessage, 32.0f, y + 6.0f);
            hl.stop_render();
        }

        if ((gDebugViewFlags & DV_STATS) && ModelValid()) {
            zDebugViewStats st;
            zDebugView_GetStats(sModel, &st);
            sprintf(line, "Stats: %d atomics  %d vertices  %d triangles  %d materials  %d bones  %.1f ms",
                    st.atomics, st.vertices, st.triangles, st.materials, st.bones, sFrameMs);
            hl.start_render();
            Text(hl, line, 32.0f, 380.0f);
            hl.stop_render();
        }

        font.start_render();
        Text(font, "D-pad: digit / column   L/R: prev/next asset   A: load   B: remove", 32.0f, 400.0f);
        Text(font, "Y: mode   Stick: rotate   C-stick: zoom   X: reset view   Z: hide text", 32.0f, 418.0f);
        font.stop_render();
    }
}
