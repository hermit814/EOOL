#ifndef ZNPCGROUP_H
#define ZNPCGROUP_H

#include "xBase.h"
#include "xDynAsset.h"

namespace zNPC {

#if !RAT && !ROTU
struct common;
#endif

struct group_asset : xDynAsset
{
    static const S32 VERSION = 1;

    S32 max_attackers;
};

class group : public xBase
{
public:
    static void init(xBase& data, xDynAsset& asset, size_t asset_size);

#if RAT || ROTU
    inline bool can_attack(); // UNUSED
    inline void attack();
    inline void finished_attack();
#else
    bool can_attack()
    {
        return attacking_count < asset->max_attackers;
    }

    void attack()
    {
        attacking_count++;
    }

    void finished_attack()
    {
        attacking_count--;
    }
#endif

protected:
    const group_asset* asset;
    S32 attacking_count;

    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                        U32 toParamWidgetID);
    void handle_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                      U32 toParamWidgetID);
};

#if !RAT && !ROTU
struct group_attack
{
    bool attacking;

    group_attack()
    {
        attacking = false;
    }

    void attack(common* owner);
    void finished_attack(common* owner);
    void exit_state(common* owner);

    bool is_attacking()
    {
        return attacking;
    }
};
#endif

}

#endif
