#include "xCommon.h"
#include "zAnimList.h"

#include "xAnim.h"
#include "xstransvc.h"
#include "zAnimCustom.h"
#include "zAnimListAsset.h"

#if CRASH_SUPPORT
// ANIM, SKA and ANM assets alike (SKA and ANM in ANIM's format)
#include "crash/zAnimConvert.h"
#define zAnimListFindAnim(aid, size) zAnimConvert_FindAnim((aid), (size))
#else
#define zAnimListFindAnim(aid, size) xSTFindAsset((aid), (size))
#endif

static S32 nals;
static U32* aids;
static xAnimTable** atbls;
static S32* anused;

static char* astnames[20] = {
    "stop0", "stop1", "stop2", "stop3", "stop4", "stop5", "stop6", "stop7", "stop8", "stop9",
    "loop0", "loop1", "loop2", "loop3", "loop4", "loop5", "loop6", "loop7", "loop8", "loop9"
};

static U32 AlwaysConditional(xAnimTransition*, xAnimSingle*, void*) { return TRUE; }

static void AddAnimCustom(zAnimListAsset* a)
{
    for (S32 i = 0; i < ZANIMLIST_NUM; i++) {
        if (a->ids[i] && a->stateHashes[i]) {
            U32 size;
            void* buf = zAnimListFindAnim(a->ids[i], &size);
            if (buf) {
                xAnimFile* afile = xAnimFileNew(buf, "");
                afile->ID = a->ids[i];
                zAnimCustomAdd(a->stateHashes[i], afile, a->hasPhysics[i]);
            }
        }
    }
}

void zAnimListInit()
{
    nals = xSTAssetCountByType('ALST');

    if (nals) {
        aids = (U32*)xMEMALLOC_L(nals * sizeof(U32), 0, eMemMgrTag_Anim, 0, 81);
        xASSERT_L(82, aids);
        atbls = (xAnimTable**)xMEMALLOC_L(nals * sizeof(xAnimTable*), 0, eMemMgrTag_Anim, 0, 83);
        xASSERT_L(84, atbls);
        anused = (S32*)xMEMALLOC_L(nals * sizeof(S32), 0, eMemMgrTag_Anim, 0, 85);
        xASSERT_L(86, anused);

        for (S32 i = 0; i < nals; i++) {
            U32 size;
            zAnimListAsset* zala = (zAnimListAsset*)xSTFindAssetByType('ALST', i, &size);
            xASSERT_L(91, zala);
            PKRAssetTOCInfo ainfo;
            xSTGetAssetInfoByType('ALST', i, &ainfo);

#if RAT || ROTU
            if (zala->stateHashes[0] != 0xA0F81E55) {
                AddAnimCustom(zala);
#if CRASH_SUPPORT
                // lists with state names of their own (custom player animations) also get a
                // table, so simple objects and platforms using them can play them
#else
                continue;
#endif
            }
#endif

            xAnimTable* atbl = xAnimTableNew("");
            xASSERT_L(103, atbl);

            aids[i] = ainfo.aid;
            atbls[i] = atbl;
            anused[i] = 0;

            xASSERT_FMT_L(109, zala->ids[0] != 0, "Anim list 0x%08X (%s) has no animations", ainfo.aid, ainfo.assetname);
            void* buf = zala->ids[0] == 0 ? NULL : zAnimListFindAnim(zala->ids[0], &size);
            if (buf) {
                xAnimFile* afile = xAnimFileNew(buf, "");
                xASSERT_L(113, afile);

                xAnimTableNewState(atbl, "idle", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
                xAnimTableAddFile(atbl, afile, "idle");

#if CRASH_SUPPORT
                // the first slot can be played by AnimPlay / AnimPlayLoop too (argument 1),
                // like the others: once, back to idle, or looping
                xAnimTableNewState(atbl, astnames[0], AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
                xAnimTableNewTransition(atbl, astnames[0], "idle", AlwaysConditional, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0, 0.0f);
                xAnimTableAddFile(atbl, afile, astnames[0]);
                xAnimTableNewState(atbl, astnames[ZANIMLIST_NUM], AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
                xAnimTableAddFile(atbl, afile, astnames[ZANIMLIST_NUM]);
#endif

                anused[i]++;
            }
            S32 idle_exists = (S32)buf;

            for (S32 j = 1; j < ZANIMLIST_NUM; j++) {
                if (zala->ids[j]) {
                    buf = zAnimListFindAnim(zala->ids[j], &size);
                    if (buf) {
                        xAnimFile* afile = xAnimFileNew(buf, "");
                        xASSERT_L(128, afile);

                        if (idle_exists) {
                            xAnimTableNewState(atbl, astnames[j], AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
                            xAnimTable* table = atbl;
                            xAnimTableNewTransition(table, astnames[j], "idle", AlwaysConditional, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0, 0.0f);
                        } else {
                            xAnimTableNewState(atbl, astnames[j], AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
                        }

                        xAnimTableAddFile(atbl, afile, astnames[j]);

                        xAnimTableNewState(atbl, astnames[j + ZANIMLIST_NUM], AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
                        xAnimTableAddFile(atbl, afile, astnames[j + ZANIMLIST_NUM]);

                        anused[i]++;
                    }
                }
            }
        }
    }
}

void zAnimListExit()
{
#if CRASH_SUPPORT
    zAnimConvert_FreeFound();
#endif
    nals = 0;
    aids = NULL;
    atbls = NULL;
    anused = NULL;
}

xAnimTable* zAnimListGetTable(U32 id)
{
    for (S32 i = 0; i < nals; i++) {
        if (id == aids[i]) {
            return atbls[i];
        }
    }
    return NULL;
}

S32 zAnimListGetNumUsed(U32 id)
{
    for (S32 i = 0; i < nals; i++) {
        if (id == aids[i]) {
            return anused[i];
        }
    }
    return 0;
}
