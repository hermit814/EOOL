#include "xCommon.h"
#include "zPickup.h"

#include "zSparkEmitterAsset.h"
#include "zGlobals.h"
#include "zPlayer.h"
#include "zCommonPlayer.h"
#include "zUICustomLevelManager.h"
#include "zGame.h"
#include "zCam.h"
#include "zRenderState.h"
#include "zEvent.h"
#include "zBase.h"
#include "zScene.h"
#include "zHashes.h"
#include "xFX.h"
#include "xModelBucket.h"
#include "xSndMgr.h"
#include "xRand.h"
#include "xDebugTweak.h"
#include "xScene.h"
#include "xEvent.h"
#include "xEntMotion.h"
#include "xMovePoint.h"
#include "xHud.h"
#include "xFile.h"
#include "iModel.h"
#if RAT
#include "zContextObject.h"
#endif
#if ROTU || ALLGAMES_SUPPORT
#include "xSpacePartitionTree.h"
#include "zConfiguration.h"
#include "zEconomics.h"
#include "zUICustomArtworkManager.h"
#include "zUICustomHUD.h"
#endif
#if ALLGAMES_SUPPORT
#include "allgames/in2/zIN2Player.h" // ADDED (evilengine, --allgames)
#endif
#line 38
#if INCREDIBLES
#include "zDashPlayer.h"
#include "zMain.h"
#include "zMrIncrediblePlayer.h"
#include "zNPCTypes.h"
#endif

#include "decomp.h"

#if RAT || ROTU
xTWEAKABLE F32 kFlyToInterfaceTime = 0.7f;
#else
xTWEAKABLE F32 kFlyToInterfaceTime = 0.4f;
#endif
xTWEAKABLE F32 kFlyToInterfaceX = 0.53f;
#if RAT || ROTU
xTWEAKABLE F32 kFlyToInterfaceY = 0.43f;
#else
xTWEAKABLE F32 kFlyToInterfaceY = -0.17f;
#endif
xTWEAKABLE F32 kFlyToInterfaceZ = 1.0f;
#if RAT || ROTU
xTWEAKABLE F32 kFlyToInterfaceScale = 0.06f;
#else
xTWEAKABLE F32 kFlyToInterfaceScale = 0.19f;
#endif
xTWEAKABLE F32 SpawnDelayTime = 0.1f;
xTWEAKABLE F32 SPIRAL_DECAY_TIME = 2.0f;
xTWEAKABLE F32 SPIRAL_DECAY_STEP = 0.2f;

static xMat3x3 sPickupOrientation = {
    { 1.0f, 0.0f, 0.0f }, 0,
    { 0.0f, 1.0f, 0.0f }, 0,
    { 0.0f, 0.0f, 1.0f }, 0
};

xTWEAKABLE F32 PICKUP_FADE_DIST = 20.0f;
xTWEAKABLE F32 PICKUP_CULL_DIST = 100.0f;
F32 PICKUP_FADE_DIST_SQR;
F32 PICKUP_CULL_DIST_SQR;

zPickup::Table* zPickup::table;
zPickup* zPickup::extras;
zPickup::InstanceAsset* zPickup::extra_assets;
S32 zPickup::extras_used;
S32 zPickup::extras_max;
zSparkEmitterAsset* zPickup::sparkEmitterAsset;
F32 zPickup::lastdt;
xFXRibbon zPickup::ribbon[4];
F32 zPickup::spiralDecay;
#if IN_JUL19
bool gSavedState[256];
#endif

static const xFXRibbon::curve_node ribbon_curve[2] = {
    { 0.0f, { 0xFF, 0x00, 0x00, 0xFF }, 0.05f },
    { 1.0f, { 0x00, 0x00, 0xFF, 0x20 }, 1.0f }
};

inline zPickup* zPickup::PickupsBegin()
{
    return (zPickup*)globals.sceneCur->baseList[eBaseTypeInPickup];
}

inline zPickup* zPickup::PickupsEnd()
{
    return PickupsBegin() + globals.sceneCur->baseCount[eBaseTypeInPickup];
}

void zPickup::SceneSetup()
{
    U32 size;
    table = (Table*)xSTFindAsset(xStrHash("PICKUPTYPES"), &size);
    if (table) {
        xTableAssetValidate_L(129, *table, size, Table, TableEntry, "Pickup Table");

        PICKUP_FADE_DIST_SQR = xsqr(PICKUP_FADE_DIST);
        PICKUP_CULL_DIST_SQR = xsqr(PICKUP_CULL_DIST);

#if !IN_JUL19
        SetupExtras();
#endif

#if RAT || ROTU
        static zSparkEmitterAsset _sparkEmitterAsset;
        sparkEmitterAsset = &_sparkEmitterAsset;
        sparkEmitterAsset->SetDefaults();
#endif

#if DEBUG || RELEASE
        xTWEAK("Widgets|Pickups|kFlyToInterfaceTime", &kFlyToInterfaceTime, -9.99f, 9.99f, NULL, NULL, 0);
        xTWEAK("Widgets|Pickups|FlyToInterfaceX", &kFlyToInterfaceX, -9.99f, 9.99f, NULL, NULL, 0);
        xTWEAK("Widgets|Pickups|FlyToInterfaceY", &kFlyToInterfaceY, -9.99f, 9.99f, NULL, NULL, 0);
        xTWEAK("Widgets|Pickups|FlyToInterfaceZ", &kFlyToInterfaceZ, -9.99f, 9.99f, NULL, NULL, 0);
        xTWEAK("Widgets|Pickups|FlyToInterfaceScale", &kFlyToInterfaceScale, -9.99f, 9.99f, NULL, NULL, 0);
        xTWEAK("Widgets|Pickups|SpawnDelayTime", &SpawnDelayTime, -9.99f, 9.99f, NULL, NULL, 0);
#endif
    }
}

void zPickup::SceneExit()
{
    for (U32 i = 0; i < 4; i++) {
        ribbon[i].clear();
    }
}

#if !IN_JUL19
void zPickup::ResetAll()
{
    ResetExtras();
}
#endif

void zPickup::InitDynamic(xBase& obj, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(168, asset, asset_size, InstanceAsset, InstanceAsset::type_name());
    ((zPickup&)obj).Init((InstanceAsset&)asset);
}

#if RAT || ROTU
bool zPickup::Init(InstanceAsset& asset_)
#else
void zPickup::Init(InstanceAsset& asset_)
#endif
{
    U32 tmpSize;
    xASSERT_L(175, table!=NULL);

    this->asset = &asset_;
    xBaseInit(this, asset);
    link = linkCount ? (const xLinkAsset*)(asset + 1) : NULL;

    xASSERT_FMT_L(182, state == eOff, "Initializing a Pickup that is not off!");
    xASSERT_FMT_L(183, model == NULL, "Pickup model not NULL, and it should be!");
#if RAT || ROTU
    xASSERT_FMT_L(184, effect_model == NULL, "Pickup effect_model not NULL, and it should be!");

    state = eOff;
    model = effect_model = NULL;
#endif

    tableEntry = FindTableEntry(asset->typeHash);
    xASSERT_FMT_L(191, tableEntry, "Asset \"%s\"(0x%08x) has an invalid type of pickup with hash: 0x%08x", xSceneID2Name(xglobals->sceneCur, asset->id), asset->id, asset->typeHash);
#if RAT || ROTU
    if (!tableEntry) {
        CheckIntegrity();
        return false;
    }
#elif !IN_JUL19
    if (!tableEntry) {
        return;
    }
#endif
    if (!tableEntry->bInitialized) {
        tableEntry->flyingSoundGroupHandle = xSndMgrGetSoundGroup(tableEntry->flyingSoundGroupID);
        tableEntry->usedSoundGroupHandle = xSndMgrGetSoundGroup(tableEntry->usedSoundGroupID);
        tableEntry->cantUseSoundGroupHandle = xSndMgrGetSoundGroup(tableEntry->cantUseSoundGroupID);
        tableEntry->bInitialized = 1;
    }

    xASSERT_MSG_L(205, tableEntry, "Unable to find pickup type in pickup table (PICKUPTYPES)");

    eventFunc = zPickupEventCB;

    RpAtomic* modelData = (RpAtomic*)xSTFindAsset(tableEntry->modelID, &tmpSize);

    model = xModelInstanceAlloc(modelData, this, 0);
#if RAT || ROTU
    CheckIntegrity();

    xModelInstanceSetIDSafeDesign_L(218, model, tableEntry->modelID);
    if (!model) {
        CheckIntegrity();
        return false;
    }
#endif
    model->Flags &= (U16)~ModelInstance_Eval;
    model->Flags |= (U16)ModelInstance_ExternalColor;
    model->modelID = tableEntry->modelID;

#if RAT || ROTU
    if (tableEntry->pulseModelID) {
        modelData = (RpAtomic*)xSTFindAsset(tableEntry->pulseModelID, &tmpSize);

        effect_model = xModelInstanceAlloc(modelData, this, 0);
        xASSERT_DESIGN_L(235, effect_model, "Cannot allocate memory for pickup pulse model instance");
        xModelInstanceSetIDSafe_L(236, effect_model, tableEntry->pulseModelID);
        if (!effect_model) {
            CheckIntegrity();
            return true;
        }
        effect_model->Flags &= (U16)~ModelInstance_Eval;
        effect_model->Flags |= (U16)ModelInstance_ExternalColor;
        effect_model->modelID = tableEntry->modelID;
    } else {
        effect_model = NULL;
    }

    if (asset->typeHash == HASH_Gallery) {
        static xFXRibbon::config_type cfg;
        cfg.flags = 1;
        cfg.blend_src = rwBLENDSRCALPHA;
        cfg.blend_dst = rwBLENDONE;
        cfg.life_time = 1.0f;
        cfg.pivot = 0.5f;
        cfg.curve = ribbon_curve;
        cfg.curve_size = ARRAY_LENGTH(ribbon_curve);
        cfg.raster = xFXRibbon::get_raster("fx_streak1");

        for (U32 i = 0; i < 4; i++) {
            ribbon[i].set_config(&cfg);
        }
    }
#elif !IN_JUL19
    if (tableEntry->pulseModelID) {
        modelData = (RpAtomic*)xSTFindAsset(tableEntry->pulseModelID, &tmpSize);
    }

    effect_model = xModelInstanceAlloc(modelData, this, 0);
    effect_model->Flags &= (U16)~ModelInstance_Eval;
    effect_model->Flags |= (U16)ModelInstance_ExternalColor;
    effect_model->modelID = tableEntry->modelID;
#endif

    Reset();
    fx = NULL;
#if RAT || ROTU
    CheckIntegrity();
    return true;
#endif
}

void zPickup::Reset()
{
#if RAT || ROTU
    available = true;
#endif
    state = eResting;
    Pos() = asset->pos;
    model->Scale = 0.0f;
#if !IN_JUL19
    glow_time = tableEntry->pulseTime;
#endif

#if RAT || ROTU
    if (asset->typeHash == HASH_Gallery) {
        if (zUIIncrediblesFindCurrentScene()->flags & SCENEFLAGS_GALLERY) {
            state = eOff;
            available = false;
            spiralDecay = 0.0f;
        }
    }
#endif
}

void zPickupEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    xASSERT_L(304, to);
    xASSERT_L(305, to->baseType == eBaseTypeInPickup);
#if RAT
    ((zPickup*)to)->EventCB(from, to, toEvent, toParam, toParamWidget, toParamWidgetID);
#else
    ((zPickup*)to)->EventCB(from, toEvent, toParam, toParamWidget, toParamWidgetID);
#endif
}

#if RAT
void zPickup::EventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase*, U32)
#else
void zPickup::EventCB(xBase*, U32 toEvent, const F32*, xBase*, U32)
#endif
{
    switch (toEvent) {
    case eEventVisible:
    case eEventCollision_Visible_On:
    case eEventFastVisible:
        state = eResting;
        break;
    case eEventInvisible:
    case eEventCollision_Visible_Off:
    case eEventFastInvisible:
        state = eOff;
        break;
    case eEventReset:
#if RAT || ROTU
    case eEventDebugReset:
#endif
        Reset();
        break;
    case eEventPickup:
        if (state == eResting)
            BeUsed();
        break;
#if RAT
    case eEventContextFX:
        zContextObjectManager::AddEntFX((xEnt*)to);
        break;
#endif
    }
}

#if RAT || ROTU
void zPickup::TryBeGrabbedAll(zPlayer* currentPlayer)
#else
void zPickup::TryBeGrabbedAll()
#endif
{
#if IN_JUL19
    for (zPickup* it = PickupsBegin(); it != PickupsEnd(); it++) {
        if (it->IsNearPlayer(2.0f)) {
            if (it->CanBeUsed()) {
                it->BeGrabbed();
            }
        }
    }
#else
    zPickup* it = PickupsBegin(), *end = PickupsEnd();
    for (S32 i = 0; i < 2; i++) {
        for (; it != end; it++) {
#if RAT || ROTU
#if ROTU
            if (it->asset->typeHash == HASH_Gallery) {
#endif
            if (it->IsNearPlayer(currentPlayer, 2.0f)) {
                if (it->CanGalleryPickupBeUsed(currentPlayer)) {
                    it->BeGrabbedNoFly(currentPlayer);
                    it->player = currentPlayer;
                    zUIIncrediblesFindCurrentScene()->flags |= SCENEFLAGS_GALLERY;
                    zEntEvent(it, eEventPickup);
                }
            }
#if ROTU
            }
#endif
#else
            if (it->IsNearPlayer(2.0f)) {
                if (it->CanBeUsed()) {
                    it->BeGrabbed();
                }
            }
#endif
        }
        it = extras;
        end = it + extras_used;
    }
#endif
}

#if RAT || ROTU
inline bool zPickup::IsNearPlayer(zPlayer* player, F32 range) const
#else
inline bool zPickup::IsNearPlayer(F32 range) const
#endif
{
#if RAT || ROTU
    F32 playerDist2 = player->bound.sph.center.Distance2(Pos());
#else
    F32 playerDist2 = (ZPLAYER->bound.sph.center - Pos()).length2();
#endif
    return playerDist2 <= xsqr(range);
}

#if RAT || ROTU
bool zPickup::CanBeUsed(zPlayer* player) const
#else
bool zPickup::CanBeUsed() const
#endif
{
#if RAT || ROTU
    if (!available) {
        return false;
    }
#endif
    if (state != eResting) {
        return false;
    }
#if RAT || ROTU
    if (player->IsDead()) {
        return false;
    }
    if (tableEntry->healthGain && player->NeedsHealth()) {
        return true;
    }
    if (tableEntry->powerGain) {
        return true;
    }
#else
    if (ZPLAYER->IsDead()) {
        return false;
    }
    if (tableEntry->healthGain && ZPLAYER->NeedsHealth()) {
        return true;
    }
    if (tableEntry->powerGain && ZPLAYER->NeedsIncrediPower()) {
        return true;
    }
#endif
#if IN_JUL19
    if (tableEntry->saveFlag && !gSavedState[tableEntry->saveFlag]) {
#else
    if (tableEntry->saveFlag) {
#endif
        return true;
    }
    return false;
}

#if RAT || ROTU
bool zPickup::CanGalleryPickupBeUsed(zPlayer* player) const
{
    if (!available) {
        return false;
    }
    if (state != eResting) {
        return false;
    }
    if (player->IsDead()) {
        return false;
    }
    return true;
}
#endif

void zPickup::BeUsed()
{
#if RAT || ROTU
    if (etype == eHealth) {
        player->GiveHealth(tableEntry->healthGain * pointsMultiplier, true);
    } else {
        ((zCommonPlayer*)player)->GiveExperiencePoints(tableEntry->powerGain * pointsMultiplier);
    }

    state = eOff;
#else
#if IN_JUL19
    ZPLAYER->GiveHealth(tableEntry->healthGain);
    stats::add("Health", MIN(tableEntry->healthGain, ZPLAYER->GetCombat()->maximumHitPoints - tableEntry->healthGain));
#else
    ZPLAYER->GiveHealth(tableEntry->healthGain, true);
    if (ZPLAYER->GetCombat()) {
        stats::add("Health", MIN(tableEntry->healthGain, ZPLAYER->GetCombat()->maximumHitPoints - tableEntry->healthGain));
    }
#endif

    ZPLAYER->GiveIncrediPower(tableEntry->powerGain, true);

#if IN_JUL19
    if (tableEntry->saveFlag) {
        gSavedState[tableEntry->saveFlag] = true;
    }
#endif

    state = eOff;
    zEntEvent(this, eEventPickup);
#endif

    if (tableEntry->usedSoundGroupHandle != ISND_INVALID_SND_GROUP_HANDLE) {
        xSndMgrPlay(tableEntry->usedSoundGroupHandle, 0, NULL);
    }
}

#if RAT || ROTU
void zPickup::BeGrabbed(zPlayer*)
#else
void zPickup::BeGrabbed()
#endif
{
    grabPos = Pos();
    state = eFlyingToPlayer;
    timer = 0.0f;

    if (tableEntry->flyingSoundGroupHandle != ISND_INVALID_SND_GROUP_HANDLE) {
        xSndMgrPlay(tableEntry->flyingSoundGroupHandle, 0, NULL);
    }

#if !RAT && !ROTU
    ZPLAYER->pOneLinerSys->Inform(eOL_PICKUP, (void*)NULL, -1.0f);
#endif
}

void zPickup::BeGrabbedNoFly(zPlayer*)
{
    grabPos = Pos();
    state = eOff;
    timer = 0.0f;
    if (tableEntry->usedSoundGroupHandle != ISND_INVALID_SND_GROUP_HANDLE) {
        xSndMgrPlay(tableEntry->usedSoundGroupHandle, 0, NULL);
    }

#if ROTU
    zPlayer::GiveGalleryPickupPoints(1);
    zUIIncrediblesUnlockBonus(zPlayer::GetGalleryPickupPoints());
#endif
    xVec3 dir = { 0.0f, 1.0f, 0.0f };

    spiralDecay = SPIRAL_DECAY_TIME;
}

void zPickup::Update(F32 dt)
{
#if RAT || ROTU
    CheckIntegrity();
    lastdt = dt;

    if (!available) {
        return;
    }
#endif
    if (zGameIsPaused()) {
        return;
    }
    if (state == eOff) {
        return;
    }

#if RAT || ROTU
    if (delay >= 0.0f) {
        delay -= dt;
        return;
    }
#endif

    switch (state) {
    case eResting:
        UpdateFX(dt);
        break;
    case eFlyingToPlayer:
    {
#if RAT || ROTU
        timer += dt;
        F32 grabDist = player->bound.sph.r;
        xVec3 playerPos = player->bound.sph.center, toPlayer;
        toPlayer.Sub(playerPos, Pos());
#else
#if !IN_JUL19
        if (ZPLAYER->brain_id == PLAYER_TYPE_DASH_COSTUMED || ZPLAYER->brain_id == PLAYER_TYPE_DASH_REGULAR ||
            (globals.sceneCur->sceneID == IDTAG('O','M','0','4') && ((zMrIncrediblePlayer*)ZPLAYER)->zip.buddy)) {
            timer += dt;
            if (timer < 0.5f) {
                Pos() = ZPLAYER->frame->mat.pos;
            } else {
                state = eFlyingToInterface;
                timer = kFlyToInterfaceTime;
            }
            break;
        }
#endif
        timer += dt;
        F32 grabDist = ZPLAYER->bound.sph.r;
        xVec3 playerPos = ZPLAYER->bound.sph.center;
        xVec3 toPlayer = playerPos - Pos();
#endif
        F32 distToPlayer = toPlayer.normalize();
        if (distToPlayer > grabDist) {
            F32 timeToPlayer = 0.5f - timer;
#if IN_JUL19
            F32 speed = timeToPlayer > 0.0f ? distToPlayer / timeToPlayer : 20.0f;
#else
            F32 speed = timeToPlayer > 0.0f ? distToPlayer / timeToPlayer : 60.0f;
#endif
            if (speed < 2.4f) {
                speed = 2.4f;
            }
#if RAT || ROTU
            Pos().AddScale(toPlayer, speed * dt);
#else
            Pos() += toPlayer * speed * dt;
#endif
        } else {
            state = eFlyingToInterface;
            timer = 0.0f;
        }
        break;
    }
    }

#if RAT || ROTU
    CheckIntegrity();
#endif
}

void zPickup::UpdateFX(F32)
{
}

void zPickup::RenderAll()
{
#if IN_JUL19
    zPickup* end = PickupsEnd();
    for (zPickup* it = PickupsBegin(); it < end; it++) it->Render();
#else
#if RAT || ROTU
    zRenderState(eRenderStateDefault);
#else
    zRenderState(SDRS_Default);
#endif

    zPickup* it = PickupsBegin(), *end = PickupsEnd();
    for (S32 i = 0; i < 2; i++) {
        for (; it != end; it++) it->Render();
        it = extras;
        end = it + extras_used;
    }
#endif
}
void zPickup::RenderPostPickedupFX(F32 dist)
{
    xVec3 pos;
    pos = Pos();
    pos.AddScale(sPickupOrientation.at, dist);
    ribbon[0].insert(pos, sPickupOrientation.up, 1.0f, 1.0f, 0);
    ribbon[1].insert(pos, sPickupOrientation.at, 1.0f, 1.0f, 0);

    pos = Pos();
    xVec3 at;
    at = sPickupOrientation.at;
    at.negate();
    pos.AddScale(at, dist);
    ribbon[2].insert(pos, sPickupOrientation.up, 1.0f, 1.0f, 0);
    ribbon[3].insert(pos, at, 1.0f, 1.0f, 0);
}

void zPickup::Render()
{
#if RAT || ROTU
    if (!available) {
        return;
    }
#endif

    if (state == eOff) {
#if RAT || ROTU
        if (spiralDecay >= EPSILON) {
            spiralDecay -= SPIRAL_DECAY_STEP;
            if (spiralDecay >= 0.0f) {
                if (asset->typeHash == HASH_Gallery) {
                    RenderPostPickedupFX(spiralDecay);
                }
                model->Scale.assign(spiralDecay / SPIRAL_DECAY_TIME);
                xModelBucket_Add(model, true);
            } else {
                spiralDecay = 0.0f;
            }
        }
#endif
        return;
    }

    F32 distanceFadeAlpha;
    if (DistanceCull((xVec3&)model->Mat->pos, distanceFadeAlpha))
        return;
#if RAT || ROTU
    if (effect_model) {
        xMat4x3Copy((xMat4x3*)effect_model->Mat, (xMat4x3*)model->Mat);
    }
#elif !IN_JUL19
    xMat4x3Copy((xMat4x3*)effect_model->Mat, (xMat4x3*)model->Mat);
#endif

    *(xMat3x3*)model->Mat = sPickupOrientation;
    if (xModelSphereCull(iModelWorldBoundSphere(model->Data, model->Mat))) {
        return;
    }

#if IN_JUL19
    model->Alpha = distanceFadeAlpha;
    iModelRender(model->Data, model->Mat);
#else
#if RAT || ROTU
    model->Alpha = 0.3f * distanceFadeAlpha;
    xModelBucket_Add(model, true);

    if (effect_model) {
#else
    model->Scale.assign(0.0f);

    if ((state == eFlyingToPlayer &&
         (ZPLAYER->brain_id == PLAYER_TYPE_DASH_COSTUMED || ZPLAYER->brain_id == PLAYER_TYPE_DASH_REGULAR)) ||
        (globals.sceneCur->sceneID == IDTAG('O','M','0','4') && ((zMrIncrediblePlayer*)ZPLAYER)->zip.buddy)) {
        if (ZPLAYER->brain_id == PLAYER_TYPE_DASH_COSTUMED || ZPLAYER->brain_id == PLAYER_TYPE_DASH_REGULAR) {
            (xVec3&)model->Mat->pos += ((zDash::player*)ZPLAYER)->get_velocity() * globals.update_dt;
        }

        F32 u = timer / 0.5f;
        u *= u;
        model->Scale = 11.0f * u + 1.0f;
        model->Alpha = 1.0f - u;
        if (model->Scale.y) {
            model->Mat->pos.y -= model->Scale.y - 1.0f;
        }
        effect_model->Mat->pos = model->Mat->pos;
    } else {
        model->Alpha = distanceFadeAlpha;
    }
    xModelBucket_Add(model, true);
#endif
        glow_time -= globals.update_dt;
        while (glow_time < 0.0f) {
            glow_time += tableEntry->pulseTime;
        }

        F32 u = 1.0f - glow_time / tableEntry->pulseTime;
        if (model->Scale.y) {
            effect_model->Mat->pos.y -= model->Scale.y * (u * tableEntry->pulseMoveDown);
        } else {
            effect_model->Mat->pos.y -= u * tableEntry->pulseMoveDown;
        }

        F32 old_alpha = model->Alpha;
        xVec3 effect_scale;
        effect_scale.assign(u * tableEntry->pulseAddScale + 1.0f);
        effect_model->Alpha = 1.0f - u;

#if RAT || ROTU
        xVec3 delta;
        delta.Sub((xVec3&)effect_model->Mat->pos, globals.cam->mat.pos);
#else
        xVec3 delta = (xVec3&)effect_model->Mat->pos - globals.cam->mat.pos;
#endif
        delta.y = 0.0f;
        F32 ds2 = xsqr(delta.x) + xsqr(delta.z);
        if (ds2 < 0.1f)
            return;
        ds2 = 1.0f / xsqrt(ds2);
        delta.x *= ds2;
        delta.z *= ds2;

        xMat4x3* frame = xModelGetFrame(effect_model);
        frame->up = g_Y3;
        frame->at = delta;
        xVec3Cross(&frame->right, &g_Y3, &frame->at);

        if (model->Scale.y) {
            xVec3ScaleC(effect_scale, model->Scale.y);
        }

        xMat3x3 scale_mat;
        xMat3x3Scale(&scale_mat, &effect_scale);
        xMat3x3Mul((xMat3x3*)effect_model->Mat, &scale_mat, (xMat3x3*)effect_model->Mat);

        effect_model->RedMultiplier = tableEntry->red;
        effect_model->BlueMultiplier = tableEntry->blue;
        effect_model->GreenMultiplier = tableEntry->green;
        xModelBucket_Add(effect_model, true);
#if RAT || ROTU
    }

    if (asset->typeHash == HASH_Gallery) {
        RenderPostPickedupFX(SPIRAL_DECAY_TIME);
    }
#endif
#endif
}

bool zPickup::DistanceCull(xVec3& pos, F32& distanceFadeAlpha)
{
    xMat4x3 mat = zCamGetMatrix();
    F32 distSqr = xVec3Dist2(&pos, &mat.pos);
    if (distSqr > PICKUP_CULL_DIST_SQR) {
        return true;
    }

    if (distSqr > PICKUP_FADE_DIST_SQR) {
        distanceFadeAlpha = 1.0f - (distSqr - PICKUP_FADE_DIST_SQR) / (PICKUP_CULL_DIST_SQR - PICKUP_FADE_DIST_SQR);
    } else {
        distanceFadeAlpha = 1.0f;
    }
    return false;
}

void zPickup::UpdateFlyToInterfaceAll(F32 dt)
{
#if IN_JUL19
    for (zPickup* it = PickupsBegin(); it < PickupsEnd(); it++) {
        if (it->state == eFlyingToInterface) {
            it->FlyToInterface(dt);
        }
    }
#else
    zPickup* it = PickupsBegin(), *end = PickupsEnd();
    for (S32 i = 0; i < 2; i++) {
        for (; it != end; it++) {
            if (it->state == eFlyingToInterface) {
                it->FlyToInterface(dt);
            }
        }
        it = extras;
        end = it + extras_used;
    }
#endif
}

void zPickup::FlyToInterface(F32 dt)
{
#if RAT || ROTU
    if (delay > 0.0f) {
        return;
    }
#endif

    timer += dt;
    F32 timeToDest = kFlyToInterfaceTime - timer;
    if (timeToDest <= 0.0f) {
        BeUsed();
        return;
    }

#if RAT || ROTU
    xVec3 destPos, screenPos;
    if (flyToRight) {
        screenPos.x = -kFlyToInterfaceX + 0.01f * xrand_RandomFloat();
    } else {
        screenPos.x = kFlyToInterfaceX + 0.01f * xrand_RandomFloat();
    }
    screenPos.y = kFlyToInterfaceY + 0.01f * xrand_RandomFloat();
    screenPos.z = kFlyToInterfaceZ + 0.01f * xrand_RandomFloat();

    xMat4x3ToWorld(&destPos, &globals.cam->mat, &screenPos);

    if (Pos().y - destPos.y < -12.0f) {
        Pos().y = -12.0f + destPos.y;
    }
    xVec3 vec;
    vec.Sub(destPos, Pos());
    F32 distToDest = vec.normalize();
    if (distToDest > 17.0f) {
        Pos().AddScale(destPos, vec, -17.0f);
    }

    F32 speed = distToDest / timeToDest;
    Pos().AddScale(vec, dt * speed);
#else
    xVec3 destPos;
    xVec3 screenPos = { kFlyToInterfaceX, kFlyToInterfaceY, kFlyToInterfaceZ };

    xMat4x3ToWorld(&destPos, &globals.cam->mat, &screenPos);

    xVec3 vec = destPos - Pos();
    F32 distToDest = vec.normalize();

    F32 speed = distToDest / timeToDest;
    Pos() += vec * dt * speed;
#endif

    F32 percent = timer / kFlyToInterfaceTime;
    model->Scale.assign(percent * (kFlyToInterfaceScale - 1.0f) + 1.0f);
}

void zPickup::UpdateAll(F32 dt)
{
#if RAT || ROTU
    CheckIntegrity();
#endif

    xMat3x3RMulRotY(&sPickupOrientation, &sPickupOrientation, M_PI * dt);
    sPickupOrientation.flags = 3;

#if IN_JUL19
    for (zPickup* it = PickupsBegin(); it < PickupsEnd(); it++) it->Update(dt);
#else
    zPickup* it = PickupsBegin(), *end = PickupsEnd();
    for (S32 i = 0; i < 2; i++) {
        for (; it != end; it++) it->Update(dt);
        it = extras;
        end = it + extras_used;
    }

    UpdateExtras(dt);
#endif
}

zPickup::TableEntry* zPickup::FindTableEntry(U32 typeHash)
{
    for (U32 i = 0; i < table->numRows; i++) {
        TableEntry* entry = &table->entries[i];
        if (entry->typeHash == typeHash) {
            return entry;
        }
    }
    return NULL;
}

#if RAT
#if DEBUG || RELEASE
DECOMP_FORCEACTIVE(
    "(U32)zEconomics::lastUpgradeValue >= currentExp",
    "zPlayerContainer.h",
    "index >= 0 && index < numPlayers")
#else
DECOMP_FORCEACTIVE(zPickup::InstanceAsset::type_name())
#endif
#endif
#if ROTU || ALLGAMES_SUPPORT // ADDED (evilengine, --allgames): Rise of the Underminer's NPCs drop these
#line 931
bool zPickup::GenerateExtra(U32 typeHash, eType etype, const xVec3& loc, U32 points, zPlayer* toPlayer)
{
    CheckIntegrity();

    F32 delay = 0.0f;
    bool flyToRight = toPlayer->IsUsingRightHUD();
    S32 pointsMultiplier = 2;
    U32 oddPoints = points & 1;
    points = (points + 1) / 2;
    U32 lastPoint = points - 1;

    for (U32 i = 0; i < points; i++) {
        if (oddPoints && i == lastPoint) {
            pointsMultiplier = 1;
        }

        zPickup& pickup = extras[extras_used];
        InstanceAsset& asset = extra_assets[extras_used];
        bool noPickupAvailable = false;
        if (extras_used >= extras_max) {
            noPickupAvailable = true;
        } else {
            pickup.pointsMultiplier = pointsMultiplier;
            memset(&asset, 0, sizeof(InstanceAsset));
            asset.baseType = eBaseTypeInPickup;
            asset.baseFlags = k_XBASE_IS_ENABLED | k_XBASE_IS_VALID | k_XBASE_IS_VISIBLE_IN_CUTSCENES | k_XBASE_NO_UPDATE_CULL;
            asset.type = xStrHash(InstanceAsset::type_name());
            asset.version = InstanceAsset::VERSION;
            asset.typeHash = typeHash;
            asset.pos.x = loc.x + 0.5f * xrand_RandomFloat();
            asset.pos.y = loc.y + 0.1f * xrand_RandomFloat();
            asset.pos.z = loc.z + 0.5f * xrand_RandomFloat();
            if (!pickup.Init(asset)) {
                noPickupAvailable = true;
            }
        }

        extras_used++;

        if (noPickupAvailable) {
            extras_used--;
            TableEntry* tableEntry = FindTableEntry(typeHash);
            if (etype == eHealth) {
                toPlayer->GiveHealth(tableEntry->healthGain * pointsMultiplier, true);
            } else {
                ((zCommonPlayer*)toPlayer)->GiveExperiencePoints(tableEntry->powerGain * pointsMultiplier);
            }
            continue;
        }

        if (toPlayer) {
            if (pickup.CanBeUsed(toPlayer)) {
                pickup.BeGrabbed(toPlayer);
                pickup.player = toPlayer;
                pickup.state = eFlyingToInterface;
                pickup.timer = 0.0f;
                pickup.delay = delay;
                pickup.flyToRight = flyToRight;
                pickup.etype = etype;
            } else {
                pickup.state = eOff;
                break;
            }
        }

        delay += SpawnDelayTime;
    }

    CheckIntegrity();
    return true;
}

bool zPickup::SpawnExtra(U32 type, eType etype, const xVec3& loc, xEnt* killer, FlyToHUD flyToHUD, U32 points, SplitXP splitXP)
{
    CheckIntegrity();

    F32 playerPointsPercentage[PLAYER_COUNT] = { 0.0f, 0.0f };
    zCommonPlayer* player0 = (zCommonPlayer*)CURPLAYERS[0];
    zCommonPlayer* player1 = (zCommonPlayer*)CURPLAYERS[1];

    if (etype == eNuke) {
        if (!killer) {
            CheckIntegrity();
            return false;
        }

        U32 p0Nukes = player0->GetNukes();
        U32 p1Nukes = player1->GetNukes();
        U32 p0NukeCapacity = player0->GetNukeCapacity();
        U32 p1NukeCapacity = player1->GetNukeCapacity();
        S32 p = -1;
        if (killer == player0 && p0Nukes != p0NukeCapacity) {
            player0->GiveNuke(1);
#if ALLGAMES_SUPPORT
            if (in2::pUICustomHUDManager) { // ADDED (evilengine, --allgames): only Rise of the Underminer's scenes have it
                in2::pUICustomHUDManager->PowerUpMRIAdd(p0Nukes + 1);
            }
#else
#line 1024
            pUICustomHUDManager->PowerUpMRIAdd(p0Nukes + 1);
#endif
#line 1025
            p = 0;
        } else if (p1Nukes != p1NukeCapacity) {
            player1->GiveNuke(1);
#if ALLGAMES_SUPPORT
            if (in2::pUICustomHUDManager) { // ADDED (evilengine, --allgames): only Rise of the Underminer's scenes have it
                in2::pUICustomHUDManager->PowerUpFROAdd(p1Nukes + 1);
            }
#else
#line 1028
            pUICustomHUDManager->PowerUpFROAdd(p1Nukes + 1);
#endif
#line 1029
            p = 1;
        }

        if (extras_used >= extras_max) {
            CheckIntegrity();
            return false;
        }

        zPickup& pickup = extras[extras_used];
        InstanceAsset& asset = extra_assets[extras_used];
        extras_used++;

        memset(&asset, 0, sizeof(InstanceAsset));
        asset.baseType = eBaseTypeInPickup;
        asset.baseFlags = k_XBASE_IS_ENABLED | k_XBASE_IS_VALID | k_XBASE_IS_VISIBLE_IN_CUTSCENES | k_XBASE_NO_UPDATE_CULL;
        asset.type = xStrHash(InstanceAsset::type_name());
        asset.version = InstanceAsset::VERSION;
        asset.typeHash = type;
        asset.pos.x = loc.x + 0.5f * xrand_RandomFloat();
        asset.pos.y = loc.y + 0.1f * xrand_RandomFloat();
        asset.pos.z = loc.z + 0.5f * xrand_RandomFloat();
        if (!pickup.Init(asset)) {
            extras_used--;
            CheckIntegrity();
            return false;
        }

        if (p != -1) {
            zPlayer* pPlayer = CURPLAYERS[p];
            if (flyToHUD) {
                pickup.BeGrabbed(pPlayer);
                pickup.player = pPlayer;
                pickup.state = eFlyingToInterface;
                pickup.timer = 0.0f;
                pickup.delay = 0.0f;
                pickup.flyToRight = pPlayer->IsUsingRightHUD();
            }
        } else {
            pickup.state = eOff;
        }
    } else {
        if (etype == eExperience) {
            if (splitXP) {
                if (points & 1) {
                    points++;
                }
                playerPointsPercentage[0] = 0.5f;
                playerPointsPercentage[1] = 0.5f;
            } else if (killer == CURPLAYERS[0]) {
                playerPointsPercentage[0] = 1.0f;
                playerPointsPercentage[1] = 0.0f;
            } else if (killer == CURPLAYERS[1]) {
                playerPointsPercentage[0] = 0.0f;
                playerPointsPercentage[1] = 1.0f;
            } else {
                playerPointsPercentage[0] = 0.5f;
                playerPointsPercentage[1] = 0.5f;
            }
        } else if (etype == eHealth) {
            if (!killer) {
                CheckIntegrity();
                return false;
            }
            if (CURPLAYERS[0]) {
                playerPointsPercentage[0] = 1.0f - ((zCommonPlayer*)CURPLAYERS[0])->GetHealthPercentage();
            }
            if (CURPLAYERS[1]) {
                playerPointsPercentage[1] = 1.0f - ((zCommonPlayer*)CURPLAYERS[1])->GetHealthPercentage();
            }
        }

        U32 playerPoints[PLAYER_COUNT];
        playerPoints[0] = points * playerPointsPercentage[0];
        playerPoints[1] = points * playerPointsPercentage[1];

        if (etype == eExperience) {
            if (CURPLAYERS[0]) {
                U32 currentExp = ((zCommonPlayer*)CURPLAYERS[0])->GetExperiencePoints();
                if (currentExp + playerPoints[0] > (U32)zEconomics::lastUpgradeValue) {
                    playerPoints[0] = zEconomics::lastUpgradeValue - currentExp;
                }
            }
            if (CURPLAYERS[1]) {
                U32 currentExp = ((zCommonPlayer*)CURPLAYERS[1])->GetExperiencePoints();
                if (currentExp + playerPoints[1] > (U32)zEconomics::lastUpgradeValue) {
                    playerPoints[1] = zEconomics::lastUpgradeValue - currentExp;
                }
            }
        }

#if RAT && ALLGAMES_SUPPORT
        // ADDED (evilengine, --allgames): two shares, as in Rise of the Underminer (Ratatouille's PLAYER_COUNT counts its
        // player kinds); with one player, the second share isn't made
        for (S32 p = 0; p < 2 && p < CURPLAYERS.size(); p++) {
            GenerateExtra(type, etype, loc, playerPoints[p], flyToHUD == eFlyToHUD ? CURPLAYERS[p] : NULL);
        }
#else
#line 1119
        for (S32 p = 0; p < PLAYER_COUNT; p++) {
            GenerateExtra(type, etype, loc, playerPoints[p], flyToHUD == eFlyToHUD ? CURPLAYERS[p] : NULL);
        }
#endif
#line 1122
    }

    CheckIntegrity();
    return true;
}
#elif !IN_JUL19
bool zPickup::SpawnExtra(U32 type, const xVec3& loc)
{
    if (extras_used >= extras_max) {
        return false;
    }
    if (!xModelInstanceAvailable(0, 2)) {
        return false;
    }

    zPickup& pickup = extras[extras_used];
    InstanceAsset& asset = extra_assets[extras_used];
    extras_used++;

    memset(&asset, 0, sizeof(InstanceAsset));
    asset.baseType = eBaseTypeInPickup;
    asset.baseFlags = k_XBASE_IS_ENABLED | k_XBASE_IS_VALID | k_XBASE_IS_VISIBLE_IN_CUTSCENES | k_XBASE_NO_UPDATE_CULL;
    asset.type = xStrHash(InstanceAsset::type_name());
    asset.version = InstanceAsset::VERSION;
    asset.typeHash = type;
    asset.pos = loc;
    pickup.Init(asset);
    return true;
}
#endif
#line 1152

#if !IN_JUL19
void zPickup::DestroyExtra()
{
#if RAT || ROTU
    xASSERT_L(1186, (this >= extras) && (this < (extras + extras_used)));
    if (model) {
        xModelInstanceFree_L(model, true, 1189);
        model = NULL;
    }
    if (effect_model) {
        xModelInstanceFree_L(effect_model, true, 1194);
        effect_model = NULL;
    }
#else
    xModelInstanceFree(model, true);
    xModelInstanceFree(effect_model, true);
#endif
}

void zPickup::SetupExtras()
{
#if RAT || ROTU
    extras_max = 100;
#else
    switch (globals.sceneCur->sceneID) {
    case IDTAG('H','S','0','1'):
    case IDTAG('N','I','0','3'):
    case IDTAG('N','J','0','3'):
        extras_max = 16;
        break;
    default:
        extras_max = 0;
        break;
    }
#endif
    if (extras_max > 0) {
        extras = xMEMNEW(eMemMgrTag_Throwable) zPickup[extras_max];
        extra_assets = xMEMNEW(eMemMgrTag_Throwable) InstanceAsset[extras_max];
    }
    extras_used = 0;
}

void zPickup::ResetExtras()
{
    zPickup* it = extras, *end = it + extras_used;
    for (; it != end; it++) {
        it->DestroyExtra();
#if RAT || ROTU
        it->state = eOff;
#endif
    }

    extras_used = 0;
#if RAT || ROTU
    it = extras;
    end = it + extras_max;
    for (; it != end; it++) {
        it->model = NULL;
        it->effect_model = NULL;
        it->state = eOff;
    }
#endif
}

void zPickup::UpdateExtras(F32)
{
#if RAT || ROTU
    CheckIntegrity();
#endif

    for (S32 i = 0; i < extras_used;) {
        if (extras[i].state == eOff) {
            extras[i].DestroyExtra();
            extras_used--;
            if (i != extras_used) {
                extras[i] = extras[extras_used];
                extra_assets[i] = extra_assets[extras_used];
                extras[i].asset = &extra_assets[i];
#if RAT || ROTU
                extras[extras_used].state = eOff;
                extras[extras_used].model = NULL;
                extras[extras_used].effect_model = NULL;
#endif
            }
        } else {
            i++;
        }
    }

#if RAT || ROTU
    CheckIntegrity();
#endif
}
#endif
