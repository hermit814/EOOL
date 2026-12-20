#ifndef ZNPC_H
#define ZNPC_H

#include "xBase.h"
#include "xVec3.h"
#include "xMath3.h"
#if RAT
#include "zNPCAssetIN2.h"
#if ALLGAMES_SUPPORT
#include "zNPCAsset.h" // ADDED (evilengine, --allgames): zNPCAsset for Rise of the Underminer's NPCs
#endif
#else
#include "xEnt.h"
#include "zAnimFx.h"
#include "zNPCAsset.h"
#endif
#line 14

#if !RAT
#define zNPCAssetIN2 zNPCAsset // ALIAS (evilengine)
#define zNPCBaseIN2 zNPCBase // ALIAS (evilengine)
#endif

struct xModelAssetInfo;

struct zStoredSpawn
{
    S32 valid;
    xBase* from;
    xBase* to;
    U32 toEvent;
    F32 toParam[4];
    xBase* toParamWidget;
    U32 toParamWidgetID;
};

namespace zNPC {

class zNPCBaseIN2;

class zNPCInstance : public xBase
{
protected:
    struct instance_flags
    {
        bool living : 1;
        bool activated : 1;
        bool visibilityCull : 1;
        U32 pad : 29;
    };

    zNPCBaseIN2* npc_data;
    U32 type;
    zNPCAssetIN2* npc_asset;
    S32 npc_asset_size;
    const xModelAssetInfo* model_asset;
    xVec3 last_pos;
    xVec3 last_orientation;
    bool canAttack;
    bool canDetect;
    bool canChase;
    bool hasNuke;
    bool ignoreAllDamage;
    bool inSpawnState;
    bool noMoreSpawning;
    xVec3 moveRadiusCenter;
    bool hasManualMoveRadiusCenter;
    xVec3 manualMoveRadiusCenter;
    F32 moveRadius2;
    F32 moveInnerRadius2;
    instance_flags flags;

public:
    void set_data(zNPCBaseIN2* data);
    zNPCInstance(const xModelAssetInfo* model_asset, U32 type, zNPCAssetIN2* npc_asset, S32 npc_asset_size);
    void Reset();
    void SetMovementRadius(F32 inRadius);
    void SetManualMovementRadiusCenter(xVec3* inCenter);
    void ExitingSpawnState();
    F32 get_update_dist2() const;
    F32 get_surrender_dist2() const;
    bool StoreSpawnInfo(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    void RespawnFromStoredInfo();
    bool ShouldHaveData();

    virtual void create_data(void* mem) = 0;

    zStoredSpawn storedSpawn;

    void reset_last_frame()
    {
        xVec3Copy(&last_pos, &npc_asset->ent_asset.pos);
        xVec3Copy(&last_orientation, &npc_asset->ent_asset.ang);
    }

    zNPCBaseIN2* get_data() { return npc_data; }
    zNPCBaseIN2* surrender_data()
    {
        zNPCBaseIN2* old_data = npc_data;
        npc_data = NULL;
        return old_data;
    }

    void SetSpawnState(bool inState) { inSpawnState = inState; }
    bool InSpawnState() { return inSpawnState; }

    instance_flags get_flags() const { return flags; }
    void set_living(bool living) { flags.living = living; }
    void set_activated(bool activated) { flags.activated = activated; }
    void squelch_spawning(bool toSquelch) { noMoreSpawning = toSquelch; }
    void set_visibility_cull(bool vbcull) { flags.visibilityCull = vbcull; }
    U32 get_type() const { return type; }
#if ROTU
    xVec3* get_last_pos_ptr() { return &last_pos; }
#endif

    zNPCAssetIN2* get_npc_asset() const
    {
        return npc_asset;
    }
    S32 get_npc_asset_size() const
    {
        return npc_asset_size;
    }

    const xVec3& get_last_pos() const { return last_pos; }
    const xVec3& get_last_orientation() const { return last_orientation; }
    void update_matrix(const xMat4x3& orientation)
    {
        xVec3Copy(&last_pos, &orientation.pos);
        xMat3x3GetEuler(&orientation, &last_orientation);
    }
    bool CanAttack() { return canAttack; }
    bool CanDetect() { return canDetect; }
    bool CanChase() { return canChase; }
    bool HasNuke() { return hasNuke; }
    F32 GetMoveRadius2() { return moveRadius2; }
    xVec3 GetMoveRadiusCenter() { return moveRadiusCenter; }
    F32 GetMoveInnerRadius2() { return moveInnerRadius2; }

    bool ShouldIgnoreAllDamage() { return ignoreAllDamage; }
    void SetAttack(bool value) { canAttack = value; }
    void SetDetect(bool value) { canDetect = value; }
    void SetChase(bool value) { canChase = value; }
    void SetNuke(bool value) { hasNuke = value; }
    void SetIngoreAllDamage(bool value) { ignoreAllDamage = value; }
};

#if !RAT
class zNPCBaseIN2 : public xEnt
{
protected:
    zNPCInstance* inst;

public:
    virtual void change_instance(zNPCInstance* new_inst)
    {
        if (inst) {
            inst->surrender_data();
        }

        inst = new_inst;
        reset();

        if (inst->get_flags().visibilityCull) {
            xEntVisibilityCullOn(this);
        } else {
            xEntVisibilityCullOff(this);
        }

        if (!inst->get_flags().living || !inst->get_flags().activated) {
            deactivate();
        } else {
            activate();
        }
    }
    zNPCBaseIN2()
#if DEBUG || RELEASE
        : npc_selection(false)
#endif
    {
    }
    virtual ~zNPCBaseIN2() {}
    virtual void init(zNPCInstance*) {}
    virtual void timestep(xScene*, F32) {}
    virtual void activate() {}
    virtual void deactivate() {}
    virtual void preupdate(F32) {}
    virtual void reset()
    {
        if (inst) {
            xBaseInit(this, &inst->get_npc_asset()->ent_asset);
            if (linkCount < 1) {
                link = NULL;
            } else {
                char* ptr = (char*)inst->get_npc_asset();
                ptr += inst->get_npc_asset_size();
                S32 amt_linkdata = linkCount * sizeof(xLinkAsset);
                xASSERT_FMT_L(152, ((amt_linkdata % 4)==0), "0x%08X", id);
                amt_linkdata = (amt_linkdata + 3) & ~3;
                link = (xLinkAsset*)(ptr - amt_linkdata);
            }
        }
    }
    virtual void update_bounds() {}
    virtual void scene_setup() {}
    virtual void render_npc() {}
    virtual void render_npc_freezing() {}
    virtual void render_extra() {}
    virtual void post_render_cleanup() {}
    virtual bool systemEvent(xBase*, xBase*, U32, const F32*, xBase*, U32) { return true; }
    virtual U32 get_throw_anim_code() { return 0; }
    virtual F32 get_shadow_strength() { return 1.0f; }
    virtual xSndHandle play_sound(zAnimFxSoundGroup*) { return XSNDMGR_INVALID_SND_HANDLE; }
    virtual void destroy() {}
    virtual void kill() {}

    U32 get_type() const { return inst->get_type(); }
    zNPCInstance* get_instance() const { return inst; }

    virtual void set_instance(zNPCInstance* inPtr) { inst = inPtr; }
    virtual bool CanBeTargeted() { return true; }
    virtual void ExitingSpawnState() {}
    virtual void ProjectileCollisionOn() {}
    virtual void ProjectileCollisionOff() {}
    virtual void PastUpdateDistCleanup() {}
    virtual void VisibilityCullCleanup() {}

#if DEBUG || RELEASE
    virtual void ForceEnterDeathState() {}
#endif

#if DEBUG || RELEASE
    bool npc_selection;
#endif
};

inline void zNPCInstance::set_data(zNPCBaseIN2* data)
{
    data->change_instance(this);
    npc_data = data;
}
#endif

}

#if RAT && ALLGAMES_SUPPORT
// ADDED (evilengine, --allgames): Rise of the Underminer's NPC code expects zNPCBaseIN2 whole here, as it is there
#include "zNPCBaseIN2.h"
#endif
#line 244

#endif
