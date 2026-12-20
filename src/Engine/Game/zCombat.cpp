#include "xCommon.h"
#include "zCombat.h"

#include "xCollideSweptSphere.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEnt.h"
#include "xFX.h"
#include "xGrid.h"
#include "xHud.h"
#include "xRumbleEmitter.h"
#include "xRumbleManager.h"
#include "xSndMgr.h"
#include "xSurface.h"
#include "xstransvc.h"
#if !RAT && !ROTU
#if !IN_JUL19
#include "zBulletTime.h"
#endif
#endif
#include "zCommonPlayer.h"
#include "zDestructible.h"
#include "zEntButton.h"
#include "zEntSimpleObj.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zNPCCommon.h"
#include "zPad.h"
#include "zReactiveAnimation.h"
#include "zScene.h"
#include "zShrapnel.h"
#include "zSurface.h"
#if RAT
#include "zINPC.h"
#else
#include "zCombatCombo.h"
#endif
#if CRASH_SUPPORT
#include "crash/zGoolCollide.h" // ADDED (evilengine, --crash)
#endif
#line 39
#if INCREDIBLES
#include "zCheat.h"
#include "zCombo.h"
#include "zMain.h"
#include "zNPCBossOmnidroid.h"
#include "zUIIncredibles.h"
#endif
#if ROTU
#include "zBulletTime.h"
#include "zNPCTypes.h"
#endif
#if RAT && ALLGAMES_SUPPORT
#include "zCombatCombo.h" // ADDED (evilengine, --allgames)
#endif
#line 50

#include <stdio.h>
#include <string.h>

#if DEBUG || RELEASE
#define EXTRA_DEBUG_BOUNDS 16 // GUESSED NAME
#else
#define EXTRA_DEBUG_BOUNDS 0 // GUESSED NAME
#endif

namespace {

bool hasAddedToCount;

#if DEBUG || RELEASE
const char* combatBoundsDrawString[4] = { "None", "Outer", "All", "All Force" };
S32 drawCombatBounds;
bool drawCombatAttack;

void ExplodeCombatTweaks(const tweak_info& info)
{
    ((zCombat*)info.context)->ExplodeCombatTweaks(info.name.text, info.name.size);
}
#endif

inline void GetBonePos(xVec3& pos, S32 boneNumber, const xMat4x3* mats)
{
    pos = mats[boneNumber + 1].pos;

    if (boneNumber != -1) {
        xMat3x3RMulVec(&pos, mats, &pos);
        xVec3Add(&pos, &pos, &mats->pos);
    }
}

} // namespace

void zCombatInit()
{
    zCombatEffects::init_emitters();
    zCombatEffects::init_slam_drop_ribbon();
    zCombatEffects::init_slam_land_ribbon();
    zCombatEffects::PunchEffect::Init();

    xTWEAK_SELECT("Debugging Options|Draw Combat Bounds", &drawCombatBounds, combatBoundsDrawString,
                  NULL, ARRAY_LENGTH(combatBoundsDrawString), NULL, NULL, 0);
#if RAT || ROTU
    xTWEAK_BOOL("Debugging Options|Draw Combat Attack", &drawCombatAttack, NULL, NULL, 0);
#endif
}

bool zCombat::CheckForCollisionWrapper::operator()(xEnt& ent) const
{
    if (attacker != &ent) {
        xSweptSphereResetCollision(sphere);
        combat->CheckForCollision(attacker, &ent, sphere, move_dir);
    }
    return true;
}

S32 zCombat::Setup(const xHierarchyBoundInitData* initHierarchy, U32 boundsNumber)
{
    if (initHierarchy) {
        return xHierarchyBoundSetup(&bounds, initHierarchy, EXTRA_DEBUG_BOUNDS);
    }

    return xHierarchyBoundSetup(&bounds, boundsNumber + EXTRA_DEBUG_BOUNDS);
}

#if RAT
void zCombat::Init(const xHierarchyBoundInitData* initHierarchy, F32 masterRadius, const zCombatAttack* stateTable,
                   U16 stateTableSize, S32 hitPoints, F32 scale, const char* baseName, const char** boneNames,
                   S32 boneCount)
#elif ROTU
void zCombat::Init(const xHierarchyBoundInitData* initHierarchy, F32 masterRadius, const zCombatAttack* stateTable,
                   U16 stateTableSize, S32 hitPoints, const char*, const char**, S32, F32 scale)
#else
void zCombat::Init(const xHierarchyBoundInitData* initHierarchy, F32 masterRadius, const zAttackTableState* stateTable,
                   U16 stateTableSize, S32 hitPoints, const char*, const char**, S32, F32 scale)
#endif
{
    if (initHierarchy) {
#if RAT
        xHierarchyBoundInit(&bounds, initHierarchy, masterRadius, scale);
#else
        xHierarchyBoundInit(&bounds, initHierarchy, masterRadius, 0, scale);
#endif

#if (DEBUG || RELEASE) && RAT
        if (baseName && (boneNames || boneCount != -1)) {
            char name[128];

            if (initHierarchy) {
                sprintf(name, "%s|Combat|Bounds", baseName);
                xHierarchyBoundAddDebugTweaks(&bounds, name, boneNames, boneCount);
            }
        }
#endif
    } else {
        xHierarchyBoundClear(&bounds);
    }

    this->stateTable = stateTable;
    this->stateTableSize = stateTableSize;
    currentHitPoints = hitPoints;
    maximumHitPoints = hitPoints;
    animationState = NULL;
    runningAttack = NULL;
#if RAT || ROTU
    forceReset = false;
#else
    moveState = MS_NONE;
#endif

#if DEBUG || RELEASE
    DEBUG_bones = NULL;
    DEBUG_boneCount = -1;
    DEBUG_ent = NULL;
#endif
}

#if RAT || ROTU
void zCombat::PreUpdate(xEnt*, F32)
{
}
#else
void zCombat::PreUpdate(xEnt* ent, F32)
{
    switch (moveState) {
    case MS_NONE:
        break;
    case MS_HOLD:
        ent->frame->mode |= 0x10000;
        break;
    case MS_SETVEL:
        if (ent != ZPLAYER || !ZPLAYER->IsNearLedge()) {
            ent->frame->mode |= k_XENT_SET_VEL;
            xVec3Copy(&ent->frame->vel, &moveStateVelocity);
        }
        break;
    }
}
#endif

bool zCombat::ShouldRunEffect()
{
    return runningAttack->effectStart != runningAttack->effectEnd && runningAttackTimer >= runningAttack->effectStart &&
           (runningAttack->effectEnd <= runningAttack->effectStart || runningAttackTimer <= runningAttack->effectEnd);
}

#if RAT || ROTU
zCombatAttack* zCombat::FindAttackState(U32 id)
{
    const zCombatAttack* result = NULL;

    for (S32 i = 0; i < stateTableSize; i++) {
        if (id == stateTable[i].state) {
            result = &stateTable[i];
        }
    }

    return (zCombatAttack*)result;
}
#else
zAttackTableState* zCombat::FindAttackState(U32 id)
{
    const zAttackTableState* result = NULL;
    S32 low = 0, high = stateTableSize;

    while (low < high) {
        S32 mid = (low + high) / 2;
        if (id == stateTable[mid].state) {
            result = &stateTable[mid];
        }

        if (id < stateTable[mid].state) {
            high = mid;
        } else {
            low = mid + 1;
        }
    }

    return (zAttackTableState*)result;
}
#endif

void zCombat::PostUpdate(xEnt* ent, F32 dt)
{
    zCombatEffects::update_hit_effects(dt);

#if !RAT && !ROTU
    moveState = MS_NONE;
#endif

    for (S32 i = 0; i < bounds.count; i++) {
        xHierarchyNode& node = bounds.nodes[i];
        GetBonePos(node.sphere.center, node.bone, (xMat4x3*)ent->model->Mat);
    }
    bounds.master.center = *xEntGetCenter(ent);

#if DEBUG || RELEASE
    if (drawCombatBounds == 3) {
        if (lastBoundUpdateTime != globals.boundUpdateTime) {
            UpdateBounds(ent);
        }
    }
#endif
    hitting = false;

    dt *= ent->model->Anim->Single->CurrentSpeed;

    if (runningAttack) {
#if RAT || ROTU
        if (runningAttack->rumbleEffect.emitterID && runningAttackTimer < runningAttack->rumbleEffect.startTime &&
            runningAttackTimer + dt >= runningAttack->rumbleEffect.startTime) {
            xRumble::effect* rumble = (xRumble::effect*)zSceneFindObject(runningAttack->rumbleEffect.emitterID);

            xRumble::Manager::Get().Add(mPad, rumble);
        }
        if (runningAttack->shrapnelEffect.id && runningAttackTimer < runningAttack->shrapnelEffect.startTime &&
            runningAttackTimer + dt >= runningAttack->shrapnelEffect.startTime) {
            if (!runningAttack->shrapnelEffect.asset) {
                ((zCombatAttack*)runningAttack)->shrapnelEffect.asset = (zShrapnelAsset*)xSTFindAsset(runningAttack->shrapnelEffect.id);
            }

            if (runningAttack->shrapnelEffect.asset && runningAttack->shrapnelEffect.asset->initCB) {
                runningAttack->shrapnelEffect.asset->initCB(runningAttack->shrapnelEffect.asset,
                                                            ent->model, NULL, NULL, NULL);
            }
        }
#else
        if (runningAttack->rumbleEmitterID && runningAttackTimer < runningAttack->rumbleStartTime &&
            runningAttackTimer + dt >= runningAttack->rumbleStartTime) {
            xRumble::effect* rumble = (xRumble::effect*)zSceneFindObject(runningAttack->rumbleEmitterID);

            xRumble::Manager::Get().Add(xglobals->pad0, rumble);
        }

        if (runningAttack->shrapID && runningAttackTimer < runningAttack->shrapStartTime &&
            runningAttackTimer + dt >= runningAttack->shrapStartTime) {
            if (!runningAttack->shrapAsset) {
                ((zAttackTableState*)runningAttack)->shrapAsset = (zShrapnelAsset*)xSTFindAsset(runningAttack->shrapID);
            }

            if (runningAttack->shrapAsset && runningAttack->shrapAsset->initCB) {
                runningAttack->shrapAsset->initCB(runningAttack->shrapAsset, ent->model, NULL, NULL);
            }
        }
#endif
    }

    bool needToContinue = false, resetSphere = false;
    const xAnimState* curState = ent->model->Anim->Single->State;
#if RAT || ROTU
    if (animationState != curState || forceReset) {
#else
    if (animationState != curState) {
#endif
        animationState = curState;
        if (animationState->UserFlags & 0x08000000) {
#if !IN_JUL19
            if (!runningAttack) {
                resetSphere = true;
            }
#endif

#if RAT || ROTU
            const zCombatAttack* temp = FindAttackState(animationState->ID);
#else
            const zAttackTableState* temp = FindAttackState(animationState->ID);
#endif
#if IN_JUL19
            if (temp) {
#else
            if (!runningAttack || temp) {
#endif
                runningAttackTimer = ent->model->Anim->Single->Time;
                needToContinue = true; runningAttack = temp;
                currentDamage = runningAttack->damage;
            } else {
                runningAttackTimer += dt;
            }
        } else {
            if (runningEffect)
                StopEffect(ent);
            if (runningBlur) {
                StopBlur(ent);
            }
            runningAttackTimer = 0.0f;
            hitObjectCount = 0;
            hitEnv = false;
#if !IN_JUL19
            hitObject = false;
#if RAT || ROTU
            if (ent->baseType == eBaseTypePlayer)
                hasAddedToCount = false;
#else
            if (ent == ZPLAYER)
                hasAddedToCount = false;
#endif
#endif
            runningAttack = NULL;
#if !RAT && !ROTU
            disableMovement = false;
#endif
            runningEffect = false;
            runningBlur = false;
            lastNPCDamaged = NULL;
#if RAT || ROTU
            forceReset = false;
#endif

            if (animationState->UserFlags & 0x04000000) {
                runningAttackTimer = ent->model->Anim->Single->Time;
                runningAttack = FindAttackState(animationState->ID);
                xASSERT_L(336, runningAttack);
#if IN_JUL19
                if (runningAttack && runningAttack->drainRate > 0.0f) {
                    stats::add("Incredi Moves", 1.0f);
                } else {
                    stats::add("Normal Attacks", 1.0f);
                }
#endif

                if (!runningAttack) {
                    xASSERT_FMT_L(341, 0, "Warning: cannot find animation state %s in state definition\n",
                                  animationState->Name);
                } else {
                    currentDamage = runningAttack->damage;
                }
            }

            resetSphere = true;
        }
    } else {
        if ((animationState->UserFlags & 0x08000000) && runningAttack && animationState->ID != runningAttack->state) {
            runningAttackTimer += dt;
        } else {
            F32 newTime = ent->model->Anim->Single->Time;
            if (runningAttackTimer > newTime) {
                needToContinue = true;
            }
            runningAttackTimer = ent->model->Anim->Single->Time;
        }
    }

    if (!runningAttack) {
        return;
    }

#if !RAT && !ROTU
    if (runningAttackTimer < runningAttack->holdTime) {
        moveState = MS_HOLD;
    } else if (runningAttackTimer >= runningAttack->holdTime &&
               runningAttackTimer - runningAttack->holdTime < runningAttack->moveTime) {
        if ((runningAttack->moveDistanceZ != 0.0f || runningAttack->moveDistanceY != 0.0f) && !disableMovement) {
            F32 moveTime = runningAttack->moveTime - runningAttack->holdTime;
            F32 velocityZ = runningAttack->moveDistanceZ / moveTime;
            F32 velocityY = runningAttack->moveDistanceY / moveTime;
            F32 timeLeft = runningAttackTimer - moveTime;

            if (timeLeft < dt && timeLeft > 0.0f) {
                F32 scale = timeLeft / dt;
                velocityZ *= scale;
                velocityY *= scale;
            }

            xVec3SMul(&moveStateVelocity, &ent->frame->mat.at, velocityZ);
            moveStateVelocity.y += velocityY;
            moveState = MS_SETVEL;
        }
    }
#endif

    for (S32 i = 0; i < MAX_HIT_BONES; i++) {
#if RAT || ROTU
        if (runningAttack->hitBones[i].bone == 0xffff)
            continue;
#else
        if (runningAttack->hitBone[i].bone == 0xffff)
            continue;
#endif
        location[i].previousSphere = location[i].sphere;
        location[i].sphere.r = runningAttack->attackRadius;
        xMat4x3* mat = (xMat4x3*)ent->model->Mat;
#if RAT || ROTU
        UpdateSphere(&location[i].sphere, runningAttack->hitBones[i].bone, mat,
                     &runningAttack->hitBones[i].boneOffset);
#else
        if (runningAttack->hitBone[i].atomic) {
            xModelInstance* model = ent->model;
            for (S32 j = 0; j < runningAttack->hitBone[i].atomic; j++) {
                model = model->Next;
            }

            mat = (xMat4x3*)model->Mat;
        }

        UpdateSphere(&location[i].sphere, runningAttack->hitBone[i].bone, mat, &runningAttack->hitBone[i].boneOffset);
#endif

        if (resetSphere)
            location[i].previousSphere = location[i].sphere;
    }

    bool ranAttack = false;
    if (runningAttackTimer >= runningAttack->attackStart &&
        (runningAttack->attackEnd <= runningAttack->attackStart || runningAttackTimer <= runningAttack->attackEnd)) {
        ranAttack = true;
#if RAT || ROTU
        if (ent->baseType == eBaseTypePlayer && !hasAddedToCount && ((zCommonPlayer*)ent)->Get_usingPower()) {
            hasAddedToCount = true;
        }
#elif !IN_JUL19
        if (ent == ZPLAYER && !hasAddedToCount && ((zCommonPlayer*)ZPLAYER)->Get_usingPower()) {
            hasAddedToCount = true;
            stats::add("Incredi Moves", 1.0f);
        }
#endif

        if (runningAttack->damage >= 0) {
            CheckForHit(ent);
        }
    }

    if (ShouldRunEffect()) {
        if (!runningEffect) {
            StartEffect(ent);
            runningEffect = true;
        } else {
            if (needToContinue)
                ContinueEffect();
            UpdateEffect(ent, dt);
        }
    } else if (runningEffect) {
        StopEffect(ent);
        runningEffect = false;
    }

    UpdateBlur(ent, dt);

#if DEBUG || RELEASE
    if (drawCombatAttack) {
        if (ranAttack)
            xDrawSetColor(255, 0, 0);
        else
            xDrawSetColor(0, 255, 0);

        for (S32 i = 0; i < MAX_HIT_BONES; i++) {
#if RAT || ROTU
            if (runningAttack->hitBones[i].bone != 0xffff) {
#else
            if (runningAttack->hitBone[i].bone != 0xffff) {
#endif
                xDrawSphere2(&location[i].previousSphere.center, location[i].previousSphere.r, 0xc);
                xDrawSphere2(&location[i].sphere.center, location[i].sphere.r, 0xc);
            }
        }
    }
#endif
}

#if DEBUG || RELEASE
void zCombat::SetupTweaks(const char* base, xEnt* ent, const char** bones, S32 boneCount)
{
    DEBUG_bones = bones;
    DEBUG_boneCount = boneCount;
    DEBUG_ent = ent;

    static tweak_callback cb = tweak_callback::create_expand(::ExplodeCombatTweaks);
    xTWEAK_BRANCH(base, &cb, this, 2);
}

void zCombat::ExplodeCombatTweaks(const char* base, S32 baseSize)
{
    char buffer[128];
    strncpy(buffer, base, baseSize);

    strcpy(buffer + baseSize, "|CurrentHitPoints");
    xTWEAK(buffer, &currentHitPoints, 0, 0x7fff, NULL, NULL, 2);
    strcpy(buffer + baseSize, "|MaximumHitPoints");
    xTWEAK(buffer, &maximumHitPoints, 0, 0x7fff, NULL, NULL, 2);
    strcpy(buffer + baseSize, "|flag RunningEffect");
    xTWEAK_BOOL(buffer, &runningEffect, NULL, NULL, 3);
    strcpy(buffer + baseSize, "|flag RunningBlur");
    xTWEAK_BOOL(buffer, &runningBlur, NULL, NULL, 3);
    strcpy(buffer + baseSize, "|flag Hitting");
    xTWEAK_BOOL(buffer, &hitting, NULL, NULL, 3);
    strcpy(buffer + baseSize, "|RunningAttackTimer");
    xTWEAK(buffer, &runningAttackTimer, 0.0f, 1000.0f, NULL, NULL, 2);
    strcpy(buffer + baseSize, "|Bounds");
    xHierarchyBoundAddDebugTweaks(&bounds, buffer, DEBUG_bones, DEBUG_boneCount);

#if RAT || ROTU
    for (S32 i = 0; i < stateTableSize; i++) {
        zCombatAttack* asset = (zCombatAttack*)&stateTable[i];
        char statename[64];
        xAnimState* state = (DEBUG_ent == NULL || DEBUG_ent->model == NULL || DEBUG_ent->model->Anim == NULL) ? NULL : xAnimTableGetStateID(DEBUG_ent->model->Anim->Table, asset->state);

        if (!state)
            sprintf(statename, "%08X", asset->state);
        else
            strcpy(statename, state->Name);

        sprintf(buffer + baseSize, "|States|%s|AttackStart", statename);
        xTWEAK(buffer, &asset->attackStart, 0.0f, 1000.0f, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|AttackEnd", statename);
        xTWEAK(buffer, &asset->attackEnd, 0.0f, 1000.0f, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|AttackRadius", statename);
        xTWEAK(buffer, &asset->attackRadius, 0.0f, 1000.0f, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|EffectStart", statename);
        xTWEAK(buffer, &asset->effectStart, 0.0f, 1000.0f, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|EffectEnd", statename);
        xTWEAK(buffer, &asset->effectEnd, 0.0f, 1000.0f, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|Damage", statename);
        xTWEAK(buffer, &asset->damage, 0, 0x7fff, NULL, NULL, 2);

        for (S32 i = 0; i < MAX_HIT_BONES; i++) {
            sprintf(buffer + baseSize, "|States|%s|BoneOffset%d", statename, i + 1);
            xTWEAK_VEC3(buffer, &asset->hitBones[i].boneOffset, NULL, NULL, 2);
            sprintf(buffer + baseSize, "|States|%s|Bone%d", statename, i + 1);
            if (!DEBUG_bones)
                xTWEAK(buffer, &asset->hitBones[i].bone, 0, (DEBUG_ent && DEBUG_ent->model) ? (U16)DEBUG_ent->model->BoneCount : (U16)99, NULL, NULL, 2);
            else
                xTWEAK_SELECT(buffer, &asset->hitBones[i].bone, DEBUG_bones, NULL, DEBUG_boneCount, NULL, NULL, 2);
        }

        sprintf(buffer + baseSize, "|States|%s|Effect", statename);
        xTWEAK(buffer, &asset->effect, 0, zAE_COUNT, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|Hit Effect", statename);
        xTWEAK(buffer, &asset->hitEffect, 0, 10, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|Blur|Start", statename);
        xTWEAK(buffer, &asset->blurEffect.start, 0.0f, 1000.0f, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|Blur|End", statename);
        xTWEAK(buffer, &asset->blurEffect.end, -1.0f, 1000.0f, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|Blur|Life", statename);
        xTWEAK(buffer, &asset->blurEffect.life, 0.0f, 1000.0f, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|Blur|Alpha", statename);
        xTWEAK(buffer, &asset->blurEffect.alpha, 0.0f, 1000.0f, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|Blur|FadeInTime", statename);
        xTWEAK(buffer, &asset->blurEffect.fadeInTime, 0.0f, 1000.0f, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|Blur|FadeOutTime", statename);
        xTWEAK(buffer, &asset->blurEffect.fadeOutTime, 0.0f, 1000.0f, NULL, NULL, 2);
    }
#endif
}
#endif

#if IN_JUL19
#define MAX_DAMAGE_INFO_STACK 2 // GUESSED NAME
#else
#define MAX_DAMAGE_INFO_STACK 4 // GUESSED NAME
#endif

namespace {

zCombatDamageInfo* damage_info_stack[MAX_DAMAGE_INFO_STACK];
S32 damage_info_stack_count;

void PushDamageInfo(const zCombatDamageInfo* info)
{
    if (damage_info_stack_count >= MAX_DAMAGE_INFO_STACK) {
        xFAIL_L(562);

        damage_info_stack_count++;

        return;
    }

    damage_info_stack[damage_info_stack_count] = (zCombatDamageInfo*)info;

    damage_info_stack_count++;
}

void PopDamageInfo()
{
    xASSERT_L(582, damage_info_stack_count > 0);

    damage_info_stack_count--;
}

} // namespace

zCombatDamageInfo* zCombatGetActiveDamageInfo()
{
    if (damage_info_stack_count > MAX_DAMAGE_INFO_STACK) {
        return NULL;
    }

    return damage_info_stack[damage_info_stack_count - 1];
}

void zCombatDamage(xEnt* ent, const zCombatDamageInfo& damageInfo)
{
    PushDamageInfo(&damageInfo);

#if RAT && ALLGAMES_SUPPORT
    // ADDED (evilengine, --allgames): only Ratatouille's NPC entities have its NPC logic (zINPC); an eBaseTypeNPC is
    // one of the IN2 NPCs (Rise of the Underminer's), which gives damage the way that game's do
    if (damageInfo.from && damageInfo.from->baseType == eBaseTypeNPCEntity) {
        zINPC::NPCGivesDamage((xEnt*)damageInfo.from, ent, damageInfo);
    }
#elif RAT
#line 647
    if (damageInfo.from) {
        switch (damageInfo.from->baseType) {
        case eBaseTypeNPC:
        case eBaseTypeNPCEntity:
            zINPC::NPCGivesDamage((xEnt*)damageInfo.from, ent, damageInfo);
            break;
        }
    }
#endif
#line 656

    switch (ent->baseType) {
    case eBaseTypePlayer:
        if (damageInfo.from) {
            zEntEvent(damageInfo.from, eEventPlayerHit);
        }
        ((zPlayer*)ent)->Damage(damageInfo);
        break;
#if RAT && ALLGAMES_SUPPORT
    // ADDED (evilengine, --allgames): Ratatouille's NPC entities as before; an IN2 NPC (eBaseTypeNPC) takes damage as in
    // Rise of the Underminer (below)
    case eBaseTypeNPCEntity:
        if (damageInfo.from && damageInfo.from->baseType == eBaseTypePlayer) {
            zINPC::NPCGetsDamage(ent, damageInfo);
        }
        break;
#endif
#if RAT && !ALLGAMES_SUPPORT
#line 665
    case eBaseTypeNPC:
    case eBaseTypeNPCEntity:
        if (damageInfo.from && damageInfo.from->baseType == eBaseTypePlayer) {
            zINPC::NPCGetsDamage(ent, damageInfo);
        }
        break;
#elif ROTU || ALLGAMES_SUPPORT
    case eBaseTypeNPC:
    {
        zCommonPlayer* player = (zCommonPlayer*)damageInfo.from;
        if (player && player->baseType == eBaseTypePlayer) {
            if (((zNPC::zNPCCommon*)ent)->GetNPCType() != eNPCType_Scientist && !((zNPC::zNPCCommon*)ent)->IsShielding()) {
                player->finishingMove = TRUE;
            }
        }

        ((zNPC::zNPCCommon*)ent)->damage(damageInfo);

        if (damageInfo.from && damageInfo.from->baseType == eBaseTypePlayer) {
            if (zccombo.getEnabled()) {
                zccombo.add(z_HIT_LIGHT);
            }
        }
        break;
    }
#else
    case eBaseTypeNPC:
        if (damageInfo.from == ZPLAYER) {
            stats::add("Damage Delt", damageInfo.damage);
        }

        ((zNPC::common*)ent)->damage(damageInfo);

        if (damageInfo.from == ZPLAYER) {
            if (zccombo.getEnabled()) {
                zccombo.add(z_HIT_LIGHT);
            }
        }
        break;
#endif
#line 705
    case eBaseTypeButton:
        zEntButton_Press((zEntButton*)ent, damageInfo.source == zHS_MELEE_BACK ? 2 : 1);
        break;
    case eBaseTypeStatic:
        if (zReactiveIsReactive(*ent)) {
#if IN_JUL19
            zReactiveDamage(*(zEntSimpleObj*)ent, zHS_GENERAL, 0.0f);
#else
            zReactiveDamage(*(zEntSimpleObj*)ent, damageInfo.source, 0.0f);
#endif
        }
    default:
#if ROTU
        if (damageInfo.from && damageInfo.from->baseType == eBaseTypePlayer) {
            zDestructible* destructible = zDestructibleGetFromEntity(ent);
            if (destructible && destructible->hit_pts > destructible->cur_hit_pts) {
                ((zCommonPlayer*)damageInfo.from)->finishingMove = TRUE;
            }
        }
#endif

        F32 params[4] = { damageInfo.damage, damageInfo.source, damageInfo.knockback.x, damageInfo.knockback.z };

#if RAT || ROTU
        U32 toEvent;
        switch (damageInfo.source) {
        case zHS_THROW:
            toEvent = eEventHit_Throw;
            break;
#if RAT
        case zHS_INCREDISLAM_FALL_LEVEL1:
            toEvent = eEventHit_Melee;
            break;
#endif
        default:
            toEvent = eEventHit;
        }

        zEntEvent(damageInfo.from, ent, toEvent, params);
#else
        zEntEvent(damageInfo.from, ent, eEventHit, params);
#endif
    }

    PopDamageInfo();
}

#if RAT || ROTU
U32 zCombatGetHitTarget(xEnt* attacker, xEnt* target)
{
    zHitTarget hitTarget = zHT_GENERAL;
    if (attacker) {
        hitTarget = (zHitTarget)zCombatGetHitTarget(&attacker->frame->mat.pos, target);
    }
    return hitTarget;
}

U32 zCombatGetHitTarget(xVec3* attackerPos, xEnt* target)
{
    zHitTarget hitTarget = zHT_GENERAL;

    if (attackerPos && target && target->frame) {
        xVec3 attack_dir;
        xVec3SubMacro(&attack_dir, &target->frame->mat.pos, attackerPos);
        attack_dir.y = 0.0f;

        if (xfeq0(attack_dir.x) && xfeq0(attack_dir.z)) {
            hitTarget = zHT_FRONT;
        } else {
            attack_dir.safe_normalize(xVec3::m_Null);

            F32 dot = attack_dir.dot(target->frame->mat.at);

            if (dot > 0.7071f) {
                hitTarget = zHT_BACK;
            }
            else if (dot < -0.7071f) {
                hitTarget = zHT_FRONT;
            }
            else if (attack_dir.dot(target->frame->mat.right) > 0.0f) {
                hitTarget = zHT_RIGHT;
            } else {
                hitTarget = zHT_LEFT;
            }
        }
    }

    return hitTarget;
}
#endif

void zCombat::UpdateSphere(xSphere* sphere, S32 boneNumber, const xMat4x3* mats, const xVec3* boneOffset)
{
    xVec3 offset;
    xMat3x3RMulVec(&offset, &mats[boneNumber + 1], boneOffset);
#if RAT || ROTU
    xVec3 bone;
    bone.Add(mats[boneNumber + 1].pos, offset);
#else
    xVec3 bone = mats[boneNumber + 1].pos + offset;
#endif
    xMat3x3RMulVec(&sphere->center, mats, &bone);
    xVec3Add(&sphere->center, &sphere->center, &mats->pos);
}

void zCombat::UpdateBounds(xEnt* ent)
{
    const xVec3* pos = xEntGetPos(ent);
#if RAT || ROTU
    const xVec3* playerCenter = xEntGetCenter(CURPLAYERS[0]);
#else
    const xVec3* playerCenter = xEntGetCenter(ZPLAYER);
#endif
    xVec3 objectDirection;
    xVec3Sub(&objectDirection, pos, playerCenter);
    F32 length2 = xVec3Length2(&objectDirection);

#if DEBUG || RELEASE
    if (drawCombatBounds && length2 < xsqr(5.0f)) {
        bool rs = bounds.tweakInfo.rootSelected;

        switch (drawCombatBounds) {
        case 1:
            xDrawSetColor(rs ? 255 : 0, rs ? 255 : 255, rs ? 255 : 0);
            xDrawSphere(&bounds.master);
            break;
        case 2:
        case 3:
            xHierarchyBoundDraw(&bounds, rs ? 255 : 0, rs ? 255 : 0, rs ? 255 : 0, 0x80, 0, 0xff, 0,
                                0xff, bounds.tweakInfo.hilight, 255, 255, 255, 255);
            break;
        }
    }
#endif

    lastBoundUpdateTime = globals.boundUpdateTime;
}

void zCombat::SendObjectHit(xEnt* attacker, xEnt* target, xSurface* surface, zHitTarget hitTarget, const xVec3* direction,
                            const xVec3* hit_loc, const xVec3* hit_norm, const xVec3* move_dir, bool hitEffect)
{
    xASSERT_ONCE_L(816, hitObjectCount < MAX_HIT_OBJECTS);
    if (hitObjectCount >= MAX_HIT_OBJECTS) {
        return;
    }

#if RAT || ROTU
    if (target && !(runningAttack->flags & zASF_MULTI_HIT)) {
#else
    if (!(runningAttack->flags & zASF_MULTI_HIT)) {
#endif
        for (S32 i = 0; i < hitObjectCount; i++) {
            if (hitObjects[i] == target) return;
        }
#if RAT || ROTU
        hitObjects[hitObjectCount] = target;

        hitObjectCount++;
#else
        hitObjects[hitObjectCount++] = target;
#endif
    }

#if !IN_JUL19
    bool connect = false;
#endif
#if RAT || ROTU
    if (hitEffect) {
        zCombatEffects::hit_effect(runningAttack, surface, hit_loc, hit_norm, move_dir, target,
                                   connect);
        if (runningAttack->hitCB) {
            runningAttack->hitCB(attacker, runningAttack, target, hit_loc, hit_norm);
        }
    }
#endif

    if (target) {
        xVec3 dir;
        if (runningAttack->velocityAway > EPSILON || runningAttack->velocityAway < -EPSILON ||
            runningAttack->velocityUp > EPSILON || runningAttack->velocityUp < -EPSILON) {
            xASSERT_FMT_L(849, runningAttack, "Sending an object hit with no running attack");
#if IN_JUL19
            dir = *xEntGetPos(target) - *xEntGetPos(attacker);
#else
            xVEC3SUB(dir, *xEntGetCenter(target), *xEntGetCenter(attacker));
#endif
            dir.y = 0.0f;
            dir.safe_normalize(xVec3::m_Null);
            dir *= runningAttack->velocityAway;
            xVEC3ADDSCALETO(dir, xVec3::m_UnitAxisY, runningAttack->velocityUp);
        } else {
            xVec3SMul(&dir, direction, 7.0f);
            dir.y = 7.0f;
        }

        zCombatDamageInfo params(attacker, currentDamage, (zHitSource)runningAttack->source, hitTarget, dir, *hit_loc, *direction);

#if RAT || ROTU
        if (attacker->baseType == eBaseTypePlayer) {
#if ROTU
            if (target->baseType == eBaseTypeNPC && ((zNPC::zNPCCommon*)target)->giveBonus() &&
                ((zCommonPlayer*)attacker)->Get_usingPower()) {
                zBulletTime_Activate(true, false);
                zBulletTime_SetTimer(zBulletTime_GetOriginalTimer());
            }
#endif

            if (hitEffect) {
                if (target->baseType == eBaseTypeNPC)
                    connect = true;
                else if (zDestructibleGetFromEntity(target))
                    connect = true;
                else
                    connect = false;
            }
        }
#else
        if (attacker == ZPLAYER) {
#if IN_JUL19
            if (ZPLAYER->chronosTimer > 0.0f) {
#else
            if (gCheats.chronos) {
#endif
                params.damage = 1000;
            }

#if IN_JUL19
            if (target->baseType == eBaseTypeNPC) {
#else
            if (target->baseType == eBaseTypeNPC && ((zNPC::common*)target)->giveBonus()) {
#endif
                zCombo_Add(runningAttack->comboBonus, (zComboType)runningAttack->comboType);
                S32 powerMult = zCombo_GetPowerMult();
                ZPLAYER->GiveIncrediPower(runningAttack->powerBonus * powerMult, false);

#if !IN_JUL19
                if (((zCommonPlayer*)ZPLAYER)->Get_usingPower()) {
                    zBulletTime_Activate(true, false);
                    zBulletTime_SetTimer(zBulletTime_GetOriginalTimer());
                }
#endif
            }

#if IN_JUL19
            stats::add("Attack Hits", 1.0f);
#else
            if (hitEffect) {
                if (target->baseType == eBaseTypeNPC)
                    connect = !((zNPC::common*)target)->commonFlags.invincible;
                else if (zDestructibleGetFromEntity(target))
                    connect = true;
                else if (target->baseType == eBaseTypeRubbleChunk)
                    connect = true;
                else if (target->baseType == eBaseTypeOmnidroidal)
                    connect = hack_omnidroid_check_hit_connect(*target, params);
                else
                    connect = false;
            }

            if (connect) {
                stats::add("Attack Hits", 1.0f);
            }
#endif
        }
#endif

        zCombatDamage(target, params);

#if !RAT && !ROTU
        if (attacker == ZPLAYER && (runningAttack->flags & zASF_DRAIN_POWER)) {
            ZPLAYER->TakeIncrediPower(runningAttack->drainRate);
        }
#endif

        if (runningAttack->flags & zASF_DAMAGE_FALLOFF) {
            currentDamage -= (S16)(currentDamage / 3);
        }
    }
#if !RAT && !ROTU
    if (hitEffect) {
#if IN_JUL19
        zCombatEffects::hit_effect(runningAttack, surface, hit_loc, hit_norm, move_dir, target);
#else
        zCombatEffects::hit_effect(runningAttack, surface, hit_loc, hit_norm, move_dir, target, connect);
#endif
    }
#endif
    hitting = true;
}

void zCombat::CheckForCollision(xEnt* attacker, xEnt* target, xSweptSphere* sphere, const xVec3* hitDirection)
{
#if RAT || ROTU
    bool isPlayer = attacker->baseType == eBaseTypePlayer;
#else
    bool isPlayer = attacker == ZPLAYER;
#endif

    if (!xEntIsVisible(target)) {
        return;
    }
    if (isPlayer && !(target->chkby & k_XENT_COLLTYPE_PC) && !zReactiveIsReactive(*target)) {
        return;
    }
    if (target->baseType == eBaseTypeNPC && target == lastNPCDamaged) {
        return;
    }

    bool hitIt = false;
    zHitTarget hitTarget;
    xASSERT_L(904, attacker != target);
    zCombat* targetCombat = zCombatGetFrom(target);

    if (target->miscflags & 0x10) {
        hitIt = xSweptSphereToBound(sphere, &target->bound) != 0;
        if (hitIt) {
            xSweptSphereResetCollision(sphere);
#if RAT || ROTU
            hitIt = xSweptSphereToModel(sphere, target->model->Data, target->model->Mat, false) != 0;
#else
            hitIt = xSweptSphereToModel(sphere, target->model->Data, target->model->Mat) != 0;
#endif
        }
        hitTarget = zHT_GENERAL;
    } else if (targetCombat && xHierarchyBoundIsValid(&targetCombat->bounds)) {
        S8 subsphere;
        U16 hitTargetU16;

        if (globals.boundUpdateTime != targetCombat->lastBoundUpdateTime) {
            targetCombat->UpdateBounds(target);
        }
#if RAT
        hitIt = xHierarchyBoundTest(&targetCombat->bounds, sphere, &hitTargetU16, &subsphere,
                                    false);
#elif ROTU
        hitIt = xHierarchyBoundTest(&targetCombat->bounds, sphere, &hitTargetU16, &subsphere,
                                    target->baseType == eBaseTypeNPC && (runningAttack->flags & zASF_NPC_SKIP_MASTER_CHECK));
#else
        hitIt = xHierarchyBoundTest(&targetCombat->bounds, sphere, &hitTargetU16, &subsphere);
#endif
        hitTarget = (zHitTarget)hitTargetU16;

        if (hitIt) {
#if ROTU
            hitTarget = (zHitTarget)zCombatGetHitTarget(attacker, target);
#else
            if (attacker && attacker->frame && target && target->frame) {
                xVec3 attack_dir;
                xVec3SubMacro(&attack_dir, &target->frame->mat.pos, &attacker->frame->mat.pos);
                attack_dir.y = 0.0f;

                if (xfeq0(attack_dir.x) && xfeq0(attack_dir.z)) {
                    hitTarget = zHT_FRONT;
                } else {
                    attack_dir.safe_normalize(xVec3::m_Null);

                    F32 dot = attack_dir.dot(target->frame->mat.at);

                    if (dot > 0.7071f) {
                        hitTarget = zHT_BACK;
                    }
                    else if (dot < -0.7071f) {
                        hitTarget = zHT_FRONT;
                    }
                    else if (attack_dir.dot(target->frame->mat.right) > 0.0f) {
                        hitTarget = zHT_RIGHT;
                    } else {
                        hitTarget = zHT_LEFT;
                    }
                }
            }
#endif
        }
    } else {
        hitTarget = zHT_ENTITY;
        if (xSweptSphereToBound(sphere, &target->bound)) {
            hitIt = true;
            if (target->moreFlags & k_MORE_FLAGS_MODEL_COLL) {
                if (!target->collModel) {
                    target->collModel = target->model;
                }
                xSweptSphereResetCollision(sphere);
#if RAT || ROTU
                if (!xSweptSphereToModel(sphere, target->collModel->Data, target->model->Mat, false)) {
#else
                if (!xSweptSphereToModel(sphere, target->collModel->Data, target->model->Mat)) {
#endif
                    hitIt = false;
                }
            }
        }
    }

    if (hitIt) {
        xSweptSphereGetResults(sphere);
        xVec3 direction, hitLoc, hitNorm;
        hitLoc = sphere->worldContact;
        hitNorm = sphere->worldNormal;
        xVec3Sub(direction, sphere->worldContact, sphere->worldPos);
        xVec3Normalize(&direction, &direction);

#if !RAT && !ROTU
        if (target->baseType == eBaseTypeNPC || target->baseType == eBaseTypePlayer) {
            disableMovement = true;
        }
#endif
        bool hitEffect = true;
        if (target->baseType == eBaseTypeNPC) {
            lastNPCDamaged = target;
        }
#if IN_JUL19
        else if (target->baseType == eBaseTypeStatic && ((zEntSimpleObj*)target)->reactiveAnimationData) {
            hitEffect = false;
        }
#else
        else if (!(target->penby & k_XENT_COLLTYPE_PC)) {
            hitEffect = false;
        }
#endif
#if RAT || ROTU
        else if (!zDestructibleGetFromEntity(target)) {
            hitEnv = true;
        }
#elif IN_JUL19
        else if (!zDestructibleGetFromEntity(target) && target->baseType != eBaseTypeNPCAdditionalObj) {
            hitEnv = true;
            disableMovement = true;
        }
#else
        else if (!zDestructibleGetFromEntity(target) && target->baseType != eBaseTypeNPCAdditionalObj &&
                 target->baseType != eBaseTypeRubbleChunk && target->baseType != eBaseTypeOmnidroidal) {
            hitEnv = true;
            disableMovement = true;
        }
#endif
        if (hitEffect && isPlayer) {
#if RAT || ROTU
            ((zPlayer*)attacker)->AttackHit(false);
#elif IN_JUL19
            ZPLAYER->AttackHit();
#else
            ZPLAYER->AttackHit(false);
#endif
        }

#if !IN_JUL19
        hitObject = true;
#endif

#if RAT
        SendObjectHit(attacker, target, target->model ? target->model->Surf : NULL, hitTarget, &direction, &hitLoc, &hitNorm, hitDirection, hitEffect);
#else
        SendObjectHit(attacker, target, target->model->Surf, hitTarget, &direction, &hitLoc, &hitNorm, hitDirection, hitEffect);
#endif
    }
}

void zCombat::CheckForCollisionEnv(xEnt* attacker, xEnv* env, xSweptSphere* sphere, const xVec3* hitDirection)
{
    if (xSweptSphereToEnv(sphere, env)) {
        xASSERT_FMT_L(1037, !(runningAttack->flags & zASF_USE_ENV_COLLISION_CB) || envCollisionCB,
                      "The running attack says to use the collision callback but there is no one defined");
        xSweptSphereGetResults(sphere);

        xVec3 hdng;
        xVec3Sub(hdng, sphere->worldContact, sphere->worldPos);
        xVec3Normalize(&hdng, &hdng);
#if IN_JUL19
        xSurface* pXSurface = zSurfaceGetSurface(sphere);
        SendObjectHit(attacker, NULL, pXSurface, zHT_ENV, &hdng, &sphere->worldContact, &sphere->worldNormal, hitDirection, true);
        zSurfaceProps* prop = (zSurfaceProps*)pXSurface->moprops;
        if (prop && prop->asset) {
            zSurfAssetIN* pZSurface = prop->asset;
            if (pZSurface->impact_sound) {
                xSndGroupHandle pSmackSound = xSndMgrGetSoundGroup(pZSurface->impact_sound);
                xSndMgrPlay(pSmackSound, 0, &sphere->worldContact);
            }
        }
#endif
#if RAT || ROTU
        if (attacker->baseType == eBaseTypePlayer) {
            ((zPlayer*)attacker)->AttackHit(true);
        }
#else
        if (attacker == ZPLAYER) {
#if IN_JUL19
            ZPLAYER->AttackHit();
#else
            ZPLAYER->AttackHit(true);
#endif
        }
#endif
#if !IN_JUL19
        bool oldHitEnv = hitEnv;
#endif
        if (!(runningAttack->flags & zASF_USE_ENV_COLLISION_CB) || envCollisionCB(attacker, sphere, env)) {
            hitEnv = true;
        }
#if !IN_JUL19
        bool firstContact = !oldHitEnv && hitEnv;
        if (firstContact) {
            xSurface* pXSurface = zSurfaceGetSurface(sphere);
            SendObjectHit(attacker, NULL, pXSurface, zHT_ENV, &hdng, &sphere->worldContact, &sphere->worldNormal, hitDirection, true);
            zSurfaceProps* prop = (zSurfaceProps*)pXSurface->moprops;
            if (prop && prop->asset) {
                zSurfAssetIN* pZSurface = prop->asset;
                if (pZSurface->impact_sound) {
                    xSndGroupHandle pSmackSound = xSndMgrGetSoundGroup(pZSurface->impact_sound);
                    xSndMgrPlay(pSmackSound, xSnd_UNIQUE, &sphere->worldContact);
                }
            }
        }
#endif
        xSweptSphereResetCollision(sphere);
    }
}

void zCombat::SweepSphere(xEnt* attacker, xVec3* pos1, xVec3* pos2, F32 radius)
{
    xVec3 moveDirection;
    F32 moveMagnitude2;
    xVec3* moveDirectionPtr;

    if (*pos1 == *pos2) {
        moveDirection.assign(0.0f, -1.0f, 0.0f);
        moveMagnitude2 = 1.0f;
        moveDirectionPtr = NULL;
    } else {
        xVEC3SUB(moveDirection, *pos2, *pos1);
        moveMagnitude2 = moveDirection.length2();
        moveDirectionPtr = &moveDirection;
    }

    moveDirection *= 1.0f / xsqrt(moveMagnitude2);

    xSweptSphere swept;

#if RAT || ROTU
    xSweptSpherePrepare(&swept, pos1, pos2, radius, 0);
#else
    xSweptSpherePrepare(&swept, pos1, pos2, radius);
#endif
#if IN_JUL19
    swept.detect_initial_penetration = true;
#else
    xSweptSphereDetectInitialPenetration(swept);
#endif

    xSphere previousSphere, sphere;
    previousSphere.center = *pos1;
    previousSphere.r = radius;
    sphere.center = *pos2;
    sphere.r = radius;

#if RAT || ROTU
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        if (attacker != CURPLAYERS[i]) {
            CheckForCollision(attacker, CURPLAYERS[i], &swept, moveDirectionPtr);
        }
    }
#else
    if (attacker != ZPLAYER) {
        CheckForCollision(attacker, ZPLAYER, &swept, moveDirectionPtr);
    }
#endif

    xBound tempBound;
    xBoundFromBox(tempBound, swept.box);
    CheckForCollisionWrapper callback(attacker, &swept, this, moveDirectionPtr);

    xGridCheckBound(npcs_grid, tempBound, swept.qcd, callback);
    xGridCheckBound(colls_grid, tempBound, swept.qcd, callback);
    xGridCheckBound(colls_oso_grid, tempBound, swept.qcd, callback);

    CheckForCollisionEnv(attacker, globals.sceneCur->env, &swept, moveDirectionPtr);
#if CRASH_SUPPORT
    // ADDED (evilengine, --crash): players' and NPCs' attacks hit GOOL objects as Crash's spin does
    if (attacker && (attacker->baseType == eBaseTypePlayer || attacker->baseType == eBaseTypeNPC
#if RAT
                     || attacker->baseType == eBaseTypeNPCEntity
#endif
                     ))
        zGoolAttackSweep(attacker, this, runningAttack, runningAttackTimer, pos1, pos2, radius);
#endif
#line 1280
}

void zCombat::CheckForHit(xEnt* attacker)
{
    for (S32 i = 0; i < MAX_HIT_BONES; i++) {
#if RAT || ROTU
        if (runningAttack->hitBones[i].bone != 0xffff) {
#else
        if (runningAttack->hitBone[i].bone != 0xffff) {
#endif
            F32 radius = location[i].previousSphere.r;
            if (location[i].sphere.r > radius) {
                radius = location[i].sphere.r;
            }
            SweepSphere(attacker, &location[i].previousSphere.center, &location[i].sphere.center,
                        radius);
        }
    }
}

void zCombat::StartEffect(xEnt* attacker)
{
    if (runningAttack->effect & zAE_SIMPLE_STREAK) {
#if RAT || ROTU
        if (attacker == CURPLAYERS[0] || attacker == CURPLAYERS[1]) {
            zCommonPlayerUpgradeLevel meleeUpgrade = ((zCommonPlayer*)attacker)->GetUpgradeLevel(ezCommonPlayerUpgradeType_Melee);
            if (meleeUpgrade == ezCommonPlayerUpgradeLevel_Level2)
                punchEffect.Start(runningAttack);
        } else {
            punchEffect.Start(runningAttack);
        }
#else
        punchEffect.Start(runningAttack);
#endif
    }
    if (runningAttack->effect & zAE_TWO_BONE_STREAK) {
        xFAIL_MSG_L(1196, "Sorry, two bone streak is not currently supported.");
    }
    if (runningAttack->effect & zAE_FIST_CONE) {
        xFAIL_MSG_L(1199, "Sorry, fist_cone is not currently supported.");
    }
    if (runningAttack->effect & zAE_BODY_SLAM_RINGS) {
        zCombatEffects::start_slam_drop_ribbon();
        effectParam = 1;
    }
    if (runningAttack->effect & zAE_BODY_SLAM_DROP) {
        zCombatEffects::start_slam_drop_ribbon();
    }
    if (runningAttack->effect & zAE_BODY_SLAM_LAND) {
        zCombatEffects::start_slam_land_ribbon();
    }
}

void zCombat::StopEffect(xEnt*)
{
    if ((runningAttack->effect & zAE_SIMPLE_STREAK) || (runningAttack->effect & zAE_TWO_BONE_STREAK)) {
        punchEffect.Stop();
    }
}
void zCombat::RenderEffectModel(xEnt*)
{
    if (runningAttack && ShouldRunEffect()) {
        punchEffect.RenderModels();
    }
}
void zCombat::RenderAfterEffect(xEnt*)
{
    punchEffect.RenderEffects();
}

void zCombat::UpdateEffect(xEnt* attacker, F32 dt)
{
    if (runningAttack->effect & zAE_SIMPLE_STREAK) {
        F32 startDiff = runningAttackTimer - runningAttack->effectStart;
        punchEffect.Update(runningAttack, attacker, MIN(startDiff, dt));
    }
    if (runningAttack->effect & zAE_BODY_SLAM_RINGS) {
        static xFXRing sBodySlamRing[3] = {
            { 0xD7763300, 1.0f, { 0.0f, 0.0f, 0.0f }, 0.0f, 0.5f, 6.0f, M_PI_2, -M_PI_2, 0.5f, -0.25f, { 0xff, 0xff, 0xff, 0xff }, 32, 3, 1 },
            { 0xD7763300, 1.5f, { 0.0f, 0.0f, 0.0f }, 0.0f, 0.75f, 7.0f, M_PI_2, -M_PI_2, 0.375f, -0.1875f, { 0x7f, 0x7f, 0x7f, 0x7f }, 32, 2, 1 },
            { 0xD7763300, 2.0f, { 0.0f, 0.0f, 0.0f }, 0.0f, 1.0f, 8.0f, M_PI_2, -M_PI_2, 0.25f, -0.125f, { 0x3f, 0x3f, 0x3f, 0x3f }, 32, 1, 1 },
        };

        if (effectParam) {
            const xVec3* center = xEntGetPos(attacker);
            F32 radius = location[0].sphere.r;

            sBodySlamRing[0].ring_radius = 0.5f * (radius / 2.0f);
            xFXRingCreate(center, &sBodySlamRing[0]);

            sBodySlamRing[1].ring_radius = 0.75f * (radius / 2.0f);
            xFXRingCreate(center, &sBodySlamRing[1]);

            sBodySlamRing[2].ring_radius = radius / 2.0f;
            xFXRingCreate(center, &sBodySlamRing[2]);

            effectParam = 0;
        }
    }

    if (runningAttack->effect & zAE_BODY_SLAM_DROP) {
        zCombatEffects::update_slam_drop_ribbon(*xEntGetPos(attacker), dt);
    }
    if (runningAttack->effect & zAE_BODY_SLAM_LAND) {
        zCombatEffects::update_slam_land_ribbon(*xEntGetPos(attacker), dt);
    }
}

void zCombat::ContinueEffect()
{
    if (runningAttack->effect & zAE_SIMPLE_STREAK) {
        punchEffect.Continue(runningAttack);
    }
}

void zCombat::StartBlur(xEnt* attacker)
{
    xASSERT_L(1329, attacker->baseType == eBaseTypePlayer);
#if RAT || ROTU
    if (!((zPlayer*)attacker)->mblur_active()) {
        if (!((zPlayer*)attacker)->mblur_activate(0.0f, 0.0f))
            return;
    }
    ((zPlayer*)attacker)->mblur_set_lifetime(runningAttack->blurEffect.life, runningAttack->blurEffect.fadeInTime);
    ((zPlayer*)attacker)->mblur_set_alpha(runningAttack->blurEffect.alpha, runningAttack->blurEffect.fadeInTime);
#else
    if (!ZPLAYER->mblur_active()) {
        if (!ZPLAYER->mblur_activate(0.0f, 0.0f))
            return;
    }
    ZPLAYER->mblur_set_lifetime(runningAttack->blurLife, runningAttack->blurFadeInTime);
    ZPLAYER->mblur_set_alpha(runningAttack->blurAlpha, runningAttack->blurFadeInTime);
#endif
    runningBlur = true;
}

void zCombat::StopBlur(xEnt* attacker)
{
#if RAT || ROTU
    if (attacker->baseType != eBaseTypePlayer)
        return;
    if (((zPlayer*)attacker)->mblur_active()) {
        ((zPlayer*)attacker)->mblur_set_lifetime(0.0f, runningAttack->blurEffect.fadeOutTime);
        ((zPlayer*)attacker)->mblur_set_alpha(0.0f, runningAttack->blurEffect.fadeOutTime);
    }
#else
    if (attacker != ZPLAYER)
        return;
    if (ZPLAYER->mblur_active()) {
        ZPLAYER->mblur_set_lifetime(0.0f, runningAttack->blurFadeOutTime);
        ZPLAYER->mblur_set_alpha(0.0f, runningAttack->blurFadeOutTime);
    }
#endif
    runningBlur = false;
}

void zCombat::UpdateBlur(xEnt* attacker, F32)
{
#if RAT || ROTU
    if (attacker->baseType != eBaseTypePlayer) {
        return;
    }
    bool run = runningAttack->blurEffect.life > 0.0f && runningAttack->blurEffect.start != runningAttack->blurEffect.end &&
               runningAttackTimer >= runningAttack->blurEffect.start &&
               (runningAttack->blurEffect.end <= runningAttack->blurEffect.start || runningAttackTimer <= runningAttack->blurEffect.end);
#else
    if (attacker != ZPLAYER) {
        return;
    }
    bool run = runningAttack->blurLife > 0.0f && runningAttack->blurStart != runningAttack->blurEnd &&
               runningAttackTimer >= runningAttack->blurStart &&
               (runningAttack->blurEnd <= runningAttack->blurStart || runningAttackTimer <= runningAttack->blurEnd);
#endif

    if (run && !runningBlur)
        StartBlur(attacker);
    else if (!run && runningBlur)
        StopBlur(attacker);
}
