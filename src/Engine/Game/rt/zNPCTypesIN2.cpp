#include "xCommon.h"
#include "zNPCTypesIN2.h"

#include "xBase.h"
#include "xEntMotion.h"
#include "xPad.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "zNPCTypes.h"
#if ALLGAMES_SUPPORT
#include "zNPCBomber.h"
#endif
#line 10

const zNPCTypeInfo* zNPCTypesGetInfo()
{
    static const zNPCTypeInfo info[] = {
        { NPC_TYPE_THIEF, NULL, NULL, NULL, NULL, NULL },
        { NPC_TYPE_CHEF, NULL, NULL, NULL, NULL, NULL },
#if ALLGAMES_SUPPORT
        // ADDED (evilengine, --allgames): Rise of the Underminer's, as its zNPCTypesGetInfo has them
        { NPC_TYPE_HUMANOID, NULL, NULL, NULL, NULL, NULL },
        { NPC_TYPE_RAT, NULL, NULL, NULL, NULL, NULL },
        { NPC_TYPE_CHICKEN, NULL, NULL, NULL, NULL, NULL },
        { NPC_TYPE_DRILLER, NULL, NULL, NULL, NULL, NULL },
        { NPC_TYPE_SHOOTER, NULL, NULL, NULL, NULL, NULL },
        { NPC_TYPE_BOMBER, NULL, NULL, zNPC::zNPCBomber::StaticSceneSetup, NULL, zNPC::zNPCBomber::SceneExit },
        { NPC_TYPE_ROBOTTANK, NULL, NULL, NULL, NULL, NULL },
        { NPC_TYPE_ENFORCER, NULL, NULL, NULL, NULL, NULL },
        { NPC_TYPE_SCIENTIST, NULL, NULL, NULL, NULL, NULL },
        { NPC_TYPE_BOSSUNDERMINERDRILL, NULL, NULL, NULL, NULL, NULL },
        { NPC_TYPE_BOSSUNDERMINERUM, NULL, NULL, NULL, NULL, NULL },
#endif
#line 16
        {}
    };

    return info;
}
