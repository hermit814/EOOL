#include "xCommon.h"
#include "zPortal.h"

#include "containers.h"
#include "xFont.h"
#include "zBase.h"
#include "zEconomics.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zPlayer.h"
#include "zScene.h"
#if !RAT && !ROTU
#include "zMain.h"
#endif
#if IN_JUL19
#include "zGame.h"
#include "zUIIncredibles.h"
#endif
#if ROTU
#include "zHashes.h"
#include "zUICustomLevelManager.h"
#endif

void zPortalInit(void* portal, void* passet)
{
    zPortalInit((zPortal*)portal, (xPortalAsset*)passet);
}

void zPortalInit(zPortal* portal, xPortalAsset* passet)
{
    xBaseInit(portal, passet);

    xASSERT_L(42, portal->baseType == eBaseTypePortal);

    portal->passet = passet;
    portal->eventFunc = zPortalEventCB;

    if (portal->linkCount)
        portal->link = (xLinkAsset*)(portal->passet + 1);
}

void zPortalReset(zPortal* ent)
{
    xASSERT_L(53, ent);
    xASSERT_L(54, ent->passet);

    xBaseReset(ent, ent->passet);
}

void zPortalSave(zPortal* ent, xSerial* s)
{
    xBaseSave(ent, s);

    xASSERT_L(75, ent);
    xASSERT_L(76, s);
}

void zPortalLoad(zPortal* ent, xSerial* s)
{
    xBaseLoad(ent, s);

    xASSERT_L(93, ent);
    xASSERT_L(94, s);
}

void zPortalEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32)
{
    xASSERT_L(113, to);
    switch (toEvent) {
#if IN_JUL19
    case UNUSED_eEventLevelEnd:
        zUIIncrediblesSetPauseType(PAUSE_NORMAL);
        zGamePause();
        break;
#endif
    case eEventReset:
#if RAT || ROTU
    case eEventDebugReset:
#endif
        zPortalReset((zPortal*)to);
        break;
    case eEventTeleportPlayer:
#if RAT
        zSceneSwitch((zPortal*)to, toParam[0] != 0.0f, toParam[1] != 0.0f, 0);
#elif ROTU
        if (CURPLAYERS.GetMrI()->IsDead() && CURPLAYERS.GetFrozone()->IsDead()) {
            break;
        }

        // BUG: playerNum unset when sameScene and no player widget
        S32 playerNum;

        if (*(const U32*)&toParam[4] == HASH_MRI_PLYR) {
            playerNum = 0;
        } else if (*(const U32*)&toParam[4] == HASH_FRO_PLYR) {
            playerNum = 1;
        } else if (toParam[1] == 0.0f) {
            playerNum = 0;
        }

        zSceneSwitch((zPortal*)to, toParam[0] != 0.0f, toParam[1] != 0.0f, playerNum);
#else
        if (ZPLAYER->IsDead()) {
            break;
        }

#if IN_JUL19
        zSceneSwitch((zPortal*)to, 0);
#else
        if ((globals.demoType != zDT_PUBLICITY && globals.demoType != zDT_E3) ||
            ((zPortal*)to)->passet->sceneID == globals.sceneCur->sceneID) {
            zSceneSwitch((zPortal*)to, toParam[0] != 0.0f);
        }
#endif
#endif

#if RAT || ROTU
        if (toParam[1] == 0.0f) {
#if ROTU
            if (!zUIIncrediblesSceneIsCompleted(zUIIncrediblesGetCurrentSceneNumber())) {
#endif
                globals.economics->GiveLevelCompletionBonus();
#if ROTU
            }
#endif
        }
#endif

#if ROTU
        CURPLAYERS[playerNum]->Portaling(((zPortal*)to)->passet->sceneID);
#endif
        break;
    }
}
