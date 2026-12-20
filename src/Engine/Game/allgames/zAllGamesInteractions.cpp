// ADDED (evilengine, --allgames): Rise of the Underminer's lifts and ice bridges in the Ratatouille prototype
// (docs/allgames.md, stage 3), taken from its side of zInteraction.cpp. They're Ratatouille trigger interactions
// (zIN2Interaction, zInteraction.h); calls to Rise of the Underminer's zInteraction::Reset and ::Update go to
// zIN2Interaction::Reset and zTriggerInteraction::Update, which do the same. Changes are marked ADDED (evilengine.
#include "xCommon.h"
#include "zInteraction.h"

#if RAT && ALLGAMES_SUPPORT

#include "xAnim.h"
#include "xEnt.h"
#include "xEntMotion.h"
#include "xFont.h"
#include "xGroup.h"
#include "xHud.h"
#include "xMemory.h"
#include "xScene.h"
#include "xstransvc.h"
#include "xCollide.h"
#include "xModel.h"
#include "xSplineAsset.h"
#include "zCommonPlayer.h"
#include "zEntSimpleObj.h"
#include "zEntTrigger.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zNPCTypes.h" // ADDED (evilengine): PLAYER_TYPE_FROZONE
#include "zScene.h"
#include "zProgressScript.h"
#include "zEnv.h"
#include "zFrozoneIce.h"

#include <string.h>

namespace
{
    // Rise of the Underminer's (zInteraction.cpp); Ratatouille's file has its own sLiftBoneIndex
    S32 sLiftBoneIndex = 34;
    xVec3 sLiftBoneOffset = { 0.0f, 0.0f, 0.0f };
    zFrozoneIceConfig defaultBridgeConfig = { 10.0f, 1.2f, 1.8f, 2.0f, 5.0f, 0.4f, 1.0f, 0.75f, 0.2f, MeltType_NONE };
} // namespace

zIN2Interaction::zIN2Interaction(zIN2InteractionAsset* theAsset)
    : zTriggerInteraction((zInteractionAsset*)theAsset, (zEntTrigger*)zSceneFindObject(theAsset->triggerID))
{
}

// Rise of the Underminer's zInteraction::Reset
void zIN2Interaction::Reset()
{
    interactingPlayer = NULL;
    activated = GetIN2Asset()->initiallyActive;
    available = true;
    logoAlpha = 0.0f;
    baseFlags = GetIN2Asset()->baseFlags;
}

// Rise of the Underminer's zInteraction::StartInteracting
bool zIN2Interaction::StartInteracting(zCommonPlayer* player)
{
    if (!activated || !available) {
        return false;
    }
    if (CheckTrigger(player)) {
        DisplayHud(player);
        if (player->GetPlayerInput().pressed.interact) {
            Start(player);
            return true;
        }
    }
    return false;
}

void zIN2Interaction::DisplayHud(zCommonPlayer* player)
{
    if (player->brain_id == PLAYER_TYPE_FROZONE) {
        xprintf("Press/hold the action button to have Frozone interact\n");
    } else {
        xprintf("Press/hold the action button to have Mr.I interact\n");
    }
}

void zLift::SceneInit(zScene* zsc)
{
    S32 count = zsc->baseCount[eBaseTypeLift];
    zLift* liftList = (zLift*)zsc->baseList[eBaseTypeLift];
    for (S32 i = 0; i < count; i++) {
        xEnt* ent = liftList[i].object;
        if (ent->baseType == eBaseTypeStatic) {
            zEntSimpleObj* simp = (zEntSimpleObj*)ent;
            simp->sflags |= 0x8;
            simp->move = zEntSimpleObj_CustomMove;
        }
    }
}

void zLift::SceneReset(zScene* zsc)
{
    S32 count = zsc->baseCount[eBaseTypeLift];
    zLift* liftList = (zLift*)zsc->baseList[eBaseTypeLift];
    for (S32 i = 0; i < count; i++) {
        liftList[i].Reset();
    }
}

void zLift::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    new (&data) zLift((zLiftAsset*)&asset);
}

zLift::zLift(zLiftAsset* theAsset) : zIN2Interaction(theAsset)
{
    eventFunc = EventCB;
    type = eInteractionTypeLift;

    if (linkCount)
        link = (xLinkAsset*)(GetAsset() + 1);
    else
        link = NULL;

    object = (xEnt*)zSceneFindObject(GetAsset()->liftObject);
    object->moreFlags |= 0x100;

    if (GetAsset()->forwardScript) {
        forward = (zProgressScript*)zSceneFindObject(GetAsset()->forwardScript);
    } else {
        forward = NULL;
    }

    stand = (pointer_asset*)xSTFindAsset(GetAsset()->standPointer);

    Reset();
}

void zLift::ResetLift()
{
    info.lift.origHeight = object->model->Mat->pos.y;
    runFlags = 0;
}

void zLift::ResetTilt()
{
    xMat4x3* mat = (xMat4x3*)object->model->Mat;
    xMat3x3Copy(&info.tilt.origMat, mat);

    xVec3 dir;
    dir.y = 0.0f;
    F32 radYaw = DEG2RAD(stand->yaw);
    dir.x = isin(radYaw);
    dir.z = icos(radYaw);

    F32 rightDot = xabs(xVec3Dot(&mat->right, &dir));
    F32 atDot = xabs(xVec3Dot(&mat->at, &dir));

    xVec3 offset;
    xVec3Sub(&offset, &stand->loc, &mat->pos);

    if (rightDot < atDot) {
        if (xVec3Dot(&mat->at, &offset) > 0.0f) {
            xVec3Init(&info.tilt.rotVec, -1.0f, 0.0f, 0.0f);
        } else {
            xVec3Init(&info.tilt.rotVec, 1.0f, 0.0f, 0.0f);
        }
    } else {
        if (xVec3Dot(&mat->right, &offset) > 0.0f) {
            xVec3Init(&info.tilt.rotVec, 0.0f, 0.0f, 1.0f);
        } else {
            xVec3Init(&info.tilt.rotVec, 0.0f, 0.0f, -1.0f);
        }
    }
}

void zLift::Reset()
{
    zIN2Interaction::Reset();
    liftState = eLiftStateIdle;

    if (GetAsset()->liftFlags & k_ZLIFT_TILT) {
        ResetTilt();
    } else {
        ResetLift();
    }
}

void zLift::Start(zCommonPlayer* player)
{
    if (player->GotoInteraction(this, stand)) {
        interactingPlayer = player;
    }
}

void zLift::Stop()
{
    if (liftState == eLiftStateStruggle) {
        liftState = eLiftStateDrop;
    }

    zInteraction::Stop();
}

void zLift::Completed()
{
    liftState = eLiftStateIdle;
    interactingPlayer = NULL;
    activated = false;
    zEntEvent(this, eEventSuccess);
    runFlags |= k_ZLIFT_COMPLETED;
}

void zLift::Ready()
{
    zLiftAsset* asset = GetAsset();
    liftState = eLiftStateStruggle;
    if (forward) {
        zProgressScript_JumpTo(forward, 0.0f);
    }

    speed = 0.0f;

    xMat4x3 tmpMat;
    xMat4x3Mul(&tmpMat, (xMat4x3*)&CURPLAYERS[0]->model->Mat[sLiftBoneIndex],
               (xMat4x3*)CURPLAYERS[0]->model->Mat);

    xVec3 hand;
    xMat3x3RMulVec(&hand, &tmpMat, &sLiftBoneOffset);
    xVec3AddTo(&hand, &tmpMat.pos);

    xMat3x3 objMat;
    xMat3x3Normalize(&objMat, (xMat3x3*)object->model->Mat);
    xVec3SubFrom(&hand, (xVec3*)&object->model->Mat->pos);

    contactOffset.x = xVec3Dot(&hand, &objMat.right);
    contactOffset.y = xVec3Dot(&hand, &objMat.up);
    contactOffset.z = xVec3Dot(&hand, &objMat.at);

    EvaluateContact();

    zEntEvent(this, eEventStart);
}

void zLift::EvaluateContact()
{
    xMat4x3 tmpMat;
    xMat4x3Mul(&tmpMat, (xMat4x3*)&interactingPlayer->model->Mat[sLiftBoneIndex],
               (xMat4x3*)interactingPlayer->model->Mat);

    xMat3x3RMulVec(&contactPoint, &tmpMat, &sLiftBoneOffset);
    xVec3AddTo(&contactPoint, &tmpMat.pos);
}

void zLift::Update(F32 dt)
{
    zTriggerInteraction::Update(dt);

    zLiftAsset* asset = GetAsset();

    if (interactingPlayer) {
        DisplayHud(interactingPlayer);
    }

    if (liftState == eLiftStateIdle) {
        if (!interactingPlayer) {
            StartInteracting((zCommonPlayer*)CURPLAYERS.GetMrI());
        }
    } else if (liftState == eLiftStateStruggle) {
        if (interactingPlayer->GetPlayerInput().on.interact) {
            xAnimSingle* single = interactingPlayer->model->Anim->Single;
            F32 dur = single->State->Data->Duration;
            single->Time += asset->progressSpeed * dt;
            if (single->Time > dur) {
                single->Time = dur;
                liftState = eLiftStateToss;
                if (forward) {
                    zProgressScript_MoveTo(forward, 100.0f);
                }

                zEntEvent(this, eEventThrown);
            }
        } else {
            zEntEvent(this, eEventFailure);
            Stop();
            return;
        }

        EvaluateContact();

        if (asset->liftFlags & k_ZLIFT_TILT) {
            CalcTilt();
            MoveTilt();
        } else {
            MoveLift();
        }
    } else if (liftState == eLiftStateToss) {
        if (asset->liftFlags & k_ZLIFT_TILT) {
            info.tilt.currAngle += DEG2RAD(asset->tossSpeed) * dt;
            F32 rFinal = DEG2RAD(asset->finalPos);
            if (info.tilt.currAngle > rFinal) {
                info.tilt.currAngle = rFinal;
                MoveTilt();
                Completed();
            } else {
                MoveTilt();
            }
        } else {
            contactPoint.y += asset->tossSpeed * dt;
            MoveLift();
            if (object->model->Mat->pos.y - info.lift.origHeight > asset->finalPos) {
                object->model->Mat->pos.y = asset->finalPos + info.lift.origHeight;
                Completed();
            }
        }
    } else if (liftState == eLiftStateDrop) {
        if (asset->liftFlags & k_ZLIFT_TILT) {
            speed -= DEG2RAD(asset->dropGravity) * dt;
            info.tilt.currAngle += speed * dt;
            if (info.tilt.currAngle < 0.0f) {
                info.tilt.currAngle = 0.0f;
                MoveTilt();
                liftState = eLiftStateIdle;
                if (forward) {
                    zProgressScript_JumpTo(forward, 0.0f);
                }

                zEntEvent(this, eEventStopMoving);
            } else {
                MoveTilt();
            }
        } else {
            speed -= asset->dropGravity * dt;
            contactPoint.y += speed * dt;
            MoveLift();
            if (object->model->Mat->pos.y < info.lift.origHeight) {
                object->model->Mat->pos.y = info.lift.origHeight;
                liftState = eLiftStateIdle;
                if (forward) {
                    zProgressScript_JumpTo(forward, 0.0f);
                }

                zEntEvent(this, eEventStopMoving);
            }
        }
    }
}

void zLift::MoveLift()
{
    xMat3x3 mat;
    xMat3x3Normalize(&mat, (xMat3x3*)object->model->Mat);

    F32 offsetY = mat.right.y * contactOffset.x;
    offsetY += mat.up.y * contactOffset.y;
    offsetY += mat.at.y * contactOffset.z;
    object->model->Mat->pos.y = contactPoint.y - offsetY;
}

void zLift::CalcTilt()
{
    zLiftRotate* rot = &info.tilt;
    xVec3 local, contact;

    xVec3Sub(&contact, &contactPoint, (xVec3*)&object->model->Mat->pos);

    local.x = xVec3Dot(&rot->origMat.right, &contact);
    local.y = xVec3Dot(&rot->origMat.up, &contact);
    local.z = xVec3Dot(&rot->origMat.at, &contact);
    local.AddScale(rot->rotVec, -xVec3Dot(&local, &rot->rotVec));

    xVec3SMul(&contact, &rot->rotVec, -xVec3Dot(&contactOffset, &rot->rotVec));
    xVec3AddTo(&contact, &contactOffset);

    xVec3SMulBy(&contact, 1.0f / xVec3Length(&contact));
    xVec3SMulBy(&local, 1.0f / xVec3Length(&local));

    rot->currAngle = xacos(xVec3Dot(&contact, &local));

    xVec3 cross;
    xVec3Cross(&cross, &contact, &local);
    if (xVec3Dot(&cross, &rot->rotVec) < 0.0f) {
        rot->currAngle = -rot->currAngle;
    }
}

void zLift::MoveTilt()
{
    zLiftRotate* rot = &info.tilt;

    xMat3x3 mat;
    xMat3x3Rot(&mat, &rot->rotVec, rot->currAngle);
    xMat3x3Mul((xMat3x3*)object->model->Mat, &mat, &rot->origMat);
}

void zLift::EventCB(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventActivate:
        activated = true;
        break;

    case eEventDeactivate:
        activated = false;
        break;

    case eEventAvailable:
        available = true;
        break;

    case eEventUnavailable:
        available = false;
        break;

    case eEventStop:
        Stop();
        break;
    }
}

void zLift::EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                    U32 toParamWidgetID)
{
    ((zLift*)to)->EventCB(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zIceBridge::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    new (&data) zIceBridge((zIceBridgeAsset*)&asset);
}

zIceBridge::zIceBridge(zIceBridgeAsset* theAsset) : zIN2Interaction(theAsset)
{
    eventFunc = EventCB;
    type = eInteractionTypeIceBridge;

    if (linkCount)
        link = (xLinkAsset*)(GetAsset() + 1);
    else
        link = NULL;

    object = (xEnt*)zSceneFindObject(GetAsset()->bridgeObject);
    path = (xNurbs*)xSTFindAsset(GetAsset()->pathID);
    stand = (pointer_asset*)xSTFindAsset(GetAsset()->standPointer);

    config = defaultBridgeConfig;
    config.path_width = GetAsset()->pathWidth;

    zIN2Interaction::Reset();
}

void zIceBridge::Start(zCommonPlayer* player)
{
    if (player->GotoInteraction(this, stand)) {
        interactingPlayer = player;
    }
}

void zIceBridge::Stop()
{
    if (bridgeState != eIceBridgeStateIdle) {
        if (time < GetAsset()->buildTime) {
            zFrozoneIceBridgeMelt();
            bridgeState = eIceBridgeStateIdle;
            collisionPending = false;
        } else {
            activated = false;
        }
    }

    zInteraction::Stop();
}

void zIceBridge::Completed()
{
    zFrozoneIceBridgeMelt();
    bridgeState = eIceBridgeStateIdle;
    zInteraction::Stop();
    activated = false;
    object->model->Flags &= (U16)~ModelInstance_ExternalColor;
    object->model->Alpha = 1.0f;
    zEntEvent(this, eEventSuccess);
}

void zIceBridge::Update(F32 dt)
{
    zTriggerInteraction::Update(dt);

    if (interactingPlayer) {
        DisplayHud(interactingPlayer);
    }

    if (bridgeState == eIceBridgeStateIdle) {
        if (!interactingPlayer) {
            StartInteracting((zCommonPlayer*)CURPLAYERS.GetFrozone());
        }
        return;
    }

    F32 buildTime = GetAsset()->buildTime;
    if (time < buildTime) {
        if (!interactingPlayer->GetPlayerInput().on.interact) {
            Stop();
            return;
        }

        if (time + dt >= buildTime) {
            collisionPending = true;
            xEntShow(object);
            object->model->Flags |= ModelInstance_ExternalColor;
            object->model->Alpha = 0.0f;
        }
    }

    time += dt;

    if (time >= GetAsset()->buildTime) {
        F32 alpha = time - GetAsset()->buildTime;
        if (alpha >= 1.0f) {
            Completed();
        } else {
            object->model->Alpha = alpha;
        }
    } else {
        F32 percent = time / GetAsset()->buildTime;
        F32 range = path->end() - path->start();
        path->evaluate(path->end() - percent * range, endPos); // ADDED (evilengine): Ratatouille's xNurbs::evaluate
        zFrozoneIceBridgeMove(endPos, endPos, false);
    }
}

void zIceBridge::PostUpdate(F32)
{
    if (!collisionPending) {
        return;
    }

    const xSphere* spheres[5];
    S32 count = CURPLAYERS.GetMrI()->GetCollisionSpheres(spheres);

    xSphere avg = { 0.0f, 0.0f, 0.0f, 0.0f };
    bool hit = false;

    for (S32 i = 0; i < count; i++) {
        const xSphere* sphere = spheres[i];
        avg.center.Add(sphere->center);

        xBound bound;
        xBoundFromSphere(bound, *sphere);
        if (xBoundHitsBound(object->bound, bound)) {
            xCollis coll;
            memset(&coll, 0, sizeof(coll));
            if (xSphereHitsModel(sphere, object->model, &coll)) {
                hit = true;
                break;
            }
        }
    }

    if (!hit && count != 0) {
        avg.r = 0.6f;
        avg.center.Scale(1.0f / count);

        xBound bound;
        xBoundFromSphere(bound, avg);
        if (xBoundHitsBound(object->bound, bound)) {
            xCollis coll;
            memset(&coll, 0, sizeof(coll));
            if (xSphereHitsModel(&avg, object->model, &coll)) {
                hit = true;
            }
        }
    }

    if (!hit) {
        collisionPending = false;
        object->chkby = k_XENT_COLLTYPE_UNK_0x80 | k_XENT_COLLTYPE_PC | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_DYN |
                        k_XENT_COLLTYPE_TRIG;
        object->penby = k_XENT_COLLTYPE_PC | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_DYN;
        object->bupdate(object, (xVec3*)&object->model->Mat->pos);
    }
}

void zIceBridge::Ready()
{
    zEntEvent(this, eEventStart);
    bridgeState = eIceBridgeStateBuild;
    time = 0.0f;
    zFrozoneIceSetConfig(&config);
    zFrozoneIceBridgeStart(true);
    path->evaluate(path->end(), endPos); // ADDED (evilengine): Ratatouille's xNurbs::evaluate
    collisionPending = false;
}

void zIceBridge::SceneReset(zScene* zsc)
{
    S32 count = zsc->baseCount[eBaseTypeIceBridge];
    zIceBridge* bridgeList = (zIceBridge*)zsc->baseList[eBaseTypeIceBridge];
    for (S32 i = 0; i < count; i++) {
        bridgeList[i].Reset();
    }
}

void zIceBridge::EventCB(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventActivate:
        activated = true;
        break;

    case eEventDeactivate:
        activated = false;
        break;

    case eEventAvailable:
        available = true;
        break;

    case eEventUnavailable:
        available = false;
        break;

    case eEventStop:
        Stop();
        break;
    }
}

void zIceBridge::EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                         U32 toParamWidgetID)
{
    ((zIceBridge*)to)->EventCB(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

// The lifts' and ice bridges' part of the interaction manager, as in Rise of the Underminer's zInteraction.cpp.
// Ratatouille's scene has no interaction post-update, so the bridges' (which turns a finished bridge's collision on)
// runs at the end of the update.
void zAllGames_InteractionSceneInit(zScene* zsc)
{
    zLift::SceneInit(zsc);
}

void zAllGames_InteractionSceneReset(zScene* zsc)
{
    zLift::SceneReset(zsc);
    zIceBridge::SceneReset(zsc);
}

void zAllGames_InteractionUpdate(F32 dt)
{
    zScene* zsc = globals.sceneCur;
    S32 count = zsc->baseCount[eBaseTypeLift];
    zLift* liftList = (zLift*)zsc->baseList[eBaseTypeLift];
    for (S32 i = 0; i < count; i++) {
        liftList[i].Update(dt);
    }
    count = zsc->baseCount[eBaseTypeIceBridge];
    zIceBridge* bridgeList = (zIceBridge*)zsc->baseList[eBaseTypeIceBridge];
    for (S32 i = 0; i < count; i++) {
        bridgeList[i].Update(dt);
    }
    for (S32 i = 0; i < count; i++) {
        bridgeList[i].PostUpdate(dt);
    }
}

void zAllGames_InteractionRender()
{
    zScene* zsc = globals.sceneCur;
    S32 count = zsc->baseCount[eBaseTypeLift];
    zLift* liftList = (zLift*)zsc->baseList[eBaseTypeLift];
    for (S32 i = 0; i < count; i++) {
        liftList[i].Render();
    }
    count = zsc->baseCount[eBaseTypeIceBridge];
    zIceBridge* bridgeList = (zIceBridge*)zsc->baseList[eBaseTypeIceBridge];
    for (S32 i = 0; i < count; i++) {
        bridgeList[i].Render();
    }
}

#endif
