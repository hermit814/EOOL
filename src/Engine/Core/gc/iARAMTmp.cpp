#include "xCommon.h"
#include "iARAMTmp.h"

#include "iSystem.h"
#include "iTime.h"
#include "iTRC.h"
#include "xstransvc.h"
#include "xutil.h"
#if !IN_JUL19
#include "zScene.h"
#endif

#include <string.h>

#define MAX_MEMBLOCKS 32

struct memBlock
{
    U32 base;
    U32 size;
    volatile U32 addr;
    void* aram;
    ARQRequest xfer;
#if DEBUG || RELEASE
    U32 crc;
#endif
};

#if IN_JUL19
static memBlock blockList[MAX_MEMBLOCKS];
static U32 numBlocks;
#else
struct tempTransfer
{
    memBlock blockList[MAX_MEMBLOCKS];
    U32 numBlocks;
    U32 type;
};

#define MAX_TEMP_TRANSFERS ((U32)2) // GUESSED NAME

static tempTransfer activeTransfers[MAX_TEMP_TRANSFERS];
#endif

static void transferDoneCB(u32 pointerToARQRequest)
{
    ARQRequest* arq = (ARQRequest*)pointerToARQRequest;
    memBlock* bp = (memBlock*)arq->owner;
    if (bp->addr == 0) {
        bp->addr = OSRoundUp32B(bp->base);
    } else {
#if DEBUG || RELEASE
        U32 crc = xUtil_crc_update(0, (char*)bp->base, bp->size);
        OSReport("ARAM crc check:  before %08X after %08X\n", bp->crc, crc);
        xASSERT_L(86, crc == bp->crc);
#endif
        bp->addr = 0;
    }
}

#if IN_JUL19
U32 iARAMTmpBegin(U32 type, U32 max)
#else
U32 iARAMTmpBegin(U32 type, U32 max, bool doTRCCheck)
#endif
{
#if !IN_JUL19
    if (!xSTIsLoaded() || zSceneIsLoadingPackFile()) {
        return 0;
    }
    S32 which;
    for (which = 0; which < MAX_TEMP_TRANSFERS; which++) {
        if (activeTransfers[which].type == type) {
            xFAIL_MSG_L(124, "You can't begin temp transfers on the same type at the same time");
            return 0;
        }
        if (activeTransfers[which].type == 0) {
            break;
        }
    }
    if (which == MAX_TEMP_TRANSFERS) {
        xFAIL_MSG_L(135, "You are trying to exceed the limit of max temp ARAM storages... Up the limit or don't request that many");
        return 0;
    }
    activeTransfers[which].type = type;
#endif

    iTime t0 = iTimeGet();

    ARQInit();

#if !IN_JUL19
    memBlock* blockList = activeTransfers[which].blockList;
    U32& numBlocks = activeTransfers[which].numBlocks;

    // BUG: clears only the first 4 bytes
#endif
    memset(blockList, 0, sizeof(blockList));
    numBlocks = 0;
    S32 num = xSTAssetCountByType(type);

    S32 total = 0;
    S32 i, j;
#if IN_JUL19
    for (i = 0; i < num; i++) {
#else
    S32 totalSize = 0;
    for (i = 0; i < num && totalSize < max; i++) {
#endif
        PKRAssetTOCInfo ainfo;
        xSTGetAssetInfoByType(type, i, &ainfo);

        U32 base = (U32)ainfo.mempos;
        U32 size = ainfo.size;
        U32 alignedBase = base & ~31;
        size += base - alignedBase;
        base = alignedBase;
        size = OSRoundUp32B(size);
#if !IN_JUL19
        totalSize += size;
#endif

        memBlock* bp = &blockList[numBlocks];
        for (j = numBlocks; --bp, j--;) {
            if (base > bp->base && base - (bp->base + bp->size) < 16) {
                bp->size = base + size - bp->base;
                break;
            }

            if (base > bp->base && base < bp->base + bp->size) {
                bp->size = base + size - bp->base;
                break;
            }

            if (bp->base > base && bp->base - (base + size) < 16) {
                bp->size = bp->base + bp->size - base;
                bp->base = base;
                break;
            }

#if IN_JUL19
            if (bp->base > base && bp->base < base + size) {
                bp->size = base + size - bp->base;
                break;
            }
#else
            if (bp->base > base && bp->base <= base + size) {
                bp->size = bp->base + bp->size - base;
                bp->base = base;
                break;
            }
#endif
        }
        if (j < 0) {
#if IN_JUL19
            bp = &blockList[numBlocks];
            bp->base = base;
            bp->size = size;
            numBlocks++;
#else
            if (numBlocks < MAX_MEMBLOCKS) {
                bp = &blockList[numBlocks];
                bp->base = base;
                bp->size = size;
                numBlocks++;
            } else {
                totalSize -= size;
            }
#endif
        }
    }

    memBlock* bp = blockList;
    for (i = 0; i < numBlocks; i++, bp++) {
#if IN_JUL19
        OSReport("block %08X - %08X (%6.0f KB)\n", bp->base, bp->base + bp->size - 1, bp->size / 1024.0f);
#endif
        total += bp->size;
        S32 size = OSRoundUp32B(bp->size);

        bp->aram = iSystemARAMAlloc(size);

        DCFlushRange((void*)bp->base, size);

#if DEBUG || RELEASE
        bp->crc = xUtil_crc_update(0, (char*)bp->base, bp->size);
#endif

        U32 owner = (U32)bp;
        ARQPostRequest(&bp->xfer, owner, ARQ_TYPE_MRAM_TO_ARAM, ARQ_PRIORITY_HIGH, bp->base,
                       (U32)bp->aram, size, transferDoneCB);

        while (bp->addr == 0) {
#if !IN_JUL19
            if (doTRCCheck) {
                iTRC_CHECK_L(286);
            }
#endif
        }
    }

    iTime t1 = iTimeGet();

#if IN_JUL19
    OSReport("%d bytes flushed to ARAM in %d ticks (%6.2f MB/sec)\n", total, (S32)(t1 - t0),
             total / 1048576.0f / iTimeDiffSec(t0, t1));
#else
    if (total == 0) {
        activeTransfers[which].type = 0;
    }
    xASSERT_FMT_L(300, numBlocks != MAX_MEMBLOCKS || total >= max, "We hit the limit on max memblocks, so we could only get %i / %i. Consider increasing the max", total, max);
#endif

    return total;
}

#if IN_JUL19
void* iARAMTmpMalloc(U32 size)
#else
void* iARAMTmpMalloc(U32 type, U32 size)
#endif
{
#if !IN_JUL19
    S32 which;
    for (which = 0; which < MAX_TEMP_TRANSFERS; which++) {
        if (activeTransfers[which].type == type) {
            break;
        }
    }
    if (which == MAX_TEMP_TRANSFERS) {
        xFAIL_MSG_L(319, "You are trying to malloc from a type of asset that hasn't been moved over to ARAM");
        return (void*)0xBEEEEEEF;
    }
#endif

    size = OSRoundUp32B(size);
    memBlock* bestBlockPtr = NULL;
    S32 bestBlockIndex = -1;
#if IN_JUL19
    memBlock* bp = blockList;
    for (S32 i = 0; i < numBlocks; i++, bp++) {
#else
    memBlock* bp = activeTransfers[which].blockList;
    for (S32 i = 0; i < activeTransfers[which].numBlocks; i++, bp++) {
#endif
        if (bp->addr + size <= bp->base + bp->size) {
#if RAT || ROTU
            if (bestBlockPtr == NULL || bp->size < bestBlockPtr->size) {
                bestBlockIndex = i;
                bestBlockPtr = bp;
            }
#else
#if IN_JUL19
            S32 curr = bp->base + bp->size - bp->addr;
            OSReport("iARAMTmpMalloc:  %6.2f KB  block %d curr %d / %6.0f KB => new %d / %6.0f KB\n", size / 1024.0f, i,
                     curr, curr / 1024.0f, curr - size, (S32)(curr - size) / 1024.0f);
#else
            (void)bp->addr;
#endif
            U32 addr = bp->addr;
            bp->addr += size;
            return (void*)addr;
#endif
        }
    }

    if (bestBlockPtr) {
        U32 addr = bestBlockPtr->addr;
        bestBlockPtr->addr += size;
        return (void*)addr;
    }

    return (void*)0xBEEEEEEF;
}

#if IN_JUL19
void iARAMTmpFree(void*)
#else
void iARAMTmpFree(U32, void*)
#endif
{
}

#if !IN_JUL19
S32 iARAMTmpInARAMTemp(U32 type, void* ptr)
{
    S32 which;
    for (which = 0; which < MAX_TEMP_TRANSFERS; which++) {
        if (activeTransfers[which].type == type) {
            break;
        }
    }
    if (which == MAX_TEMP_TRANSFERS) {
        return FALSE;
    }
    memBlock* bp = activeTransfers[which].blockList;
    for (S32 i = 0; i < activeTransfers[which].numBlocks; i++, bp++) {
        if ((U32)ptr >= bp->base && (U32)ptr < bp->base + bp->size)
            return TRUE;
    }
    return FALSE;
}
#endif

#if IN_JUL19
void iARAMTmpEnd()
#else
void iARAMTmpEnd(U32 type, bool doTRCCheck)
#endif
{
#if !IN_JUL19
    S32 which;
    for (which = 0; which < MAX_TEMP_TRANSFERS; which++) {
        if (activeTransfers[which].type == type) {
            break;
        }
    }
    if (which == MAX_TEMP_TRANSFERS) {
        xFAIL_MSG_L(395, "You are trying end an ARAMtmp for a type that isn't in ARAM...");
        return;
    }
#endif

    iTime t0 = iTimeGet();

#if IN_JUL19
    memBlock* bp = blockList;
    S32 total = 0;
    for (S32 i = 0; i < numBlocks; i++, bp++) {
#else
    activeTransfers[which].type = 0;
    memBlock* bp = activeTransfers[which].blockList;
    S32 total = 0;
    for (S32 i = 0; i < activeTransfers[which].numBlocks; i++, bp++) {
#endif
        DCInvalidateRange((void*)bp->base, bp->size);

        U32 owner = (U32)bp;
        ARQPostRequest(&bp->xfer, owner, ARQ_TYPE_ARAM_TO_MRAM, ARQ_PRIORITY_HIGH, (U32)bp->aram,
                       bp->base, bp->size, transferDoneCB);

        total += bp->size;

        while (bp->addr != 0) {
#if !IN_JUL19
            if (doTRCCheck) {
                iTRC_CHECK_L(437);
            }
#endif
        }

        iSystemARAMFree(bp->aram);
    }

    iTime t1 = iTimeGet();
#if IN_JUL19
    OSReport("%d bytes recovered from ARAM in %d ticks (%6.2f MB/sec)\n", total, (S32)(t1 - t0),
             total / 1048576.0f / iTimeDiffSec(t0, t1));
#endif
}
