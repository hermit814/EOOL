// ADDED (evilengine, --allgames): generated from Rise of the Underminer's in2/zFrozonePlayer.h, then adapted to build on
// Ratatouille's engine; changes are marked ADDED (evilengine. Part of the Rise of the Underminer player layer
// (namespace in2, see zIN2Player.h and docs/allgames.md).
#ifndef ZIN2_ZIN2FROZONEPLAYER_H
#define ZIN2_ZIN2FROZONEPLAYER_H

#if ALLGAMES_SUPPORT

#include "allgames/in2/zIN2Player.h"


namespace in2
{
class zFrozonePlayer : public zCommonPlayer
{
public:
    virtual void Exit();
    virtual void SetupRumbles();
    virtual void Rumble(U32 rumbleType);
    virtual S32* GetHeadBones();
    virtual xHierarchyBoundInitData* GetHierarchyBoundInitData() const;
    virtual void BeforeAnimMatrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone);
    virtual void Init(xEntAsset* asset);
    virtual F32 GetHierarchyMasterRadius() const;
    virtual void InitActions();
    virtual void Reset();
    virtual void RenderEffects();
    virtual void BoundUpdate(xVec3* _pos);
    virtual void UpdateAttackFX(F32 dt);
    virtual void Update(F32 dt);
    virtual void EndUpdate(F32 dt);
    virtual void HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void SetUpgrade(zCommonPlayerUpgradeType forThisType, zCommonPlayerUpgradeLevel level);
    virtual void LoadUpgrades();
    virtual void LoadSetupUpgrades();
    F32 GetFreezeRayRange() const;
    virtual void PlayGetHitSound();
};

void zPlayerFROCreatePartAtPort(S32 port);
void zPlayerFROSetLastUsedPad(S32 port);
S32 zPlayerFROGetLastUsedPad();

} // namespace in2

#endif

#endif
