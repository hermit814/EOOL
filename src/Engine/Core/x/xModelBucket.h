#ifndef XMODELBUCKET_H
#define XMODELBUCKET_H

#include "xModelPipe.h"

#include <rpworld.h>

struct xModelInstance;

struct xModelBucket
{
    RpAtomic* Data;
    RpAtomic* OriginalData;
    union
    {
        xModelInstance* List;
        xModelBucket** BackRef;
    };
    S32 ClipFlags;
    xModelPipe Pipe;
};

#if DEBUG || RELEASE
extern bool sRenderModels;
extern bool sRenderAlpha;
extern bool sRenderClones;
extern RpAtomic* gxModelBucketProfileModel;
extern U32 gxModelBucketProfileCount;
#endif

#if DEBUG || RELEASE || IN_JUL19
U32 xModelBucket_HackPipeFlags(RpAtomic* data, U32 pipeFlags, U32 aid);
#else
inline U32 xModelBucket_HackPipeFlags(RpAtomic* data, U32 pipeFlags, U32 aid)
{
    return pipeFlags;
}
#endif
void xModelBucket_PreCountReset();
void xModelBucket_PreCountBucket(RpAtomic* data, xModelPipe& pipe, U32 subObjects);
void xModelBucket_PreCountAlloc(S32 maxAlphaModels);
void FullAtomicDupe(RpAtomic* atomic, S32 count, RpAtomic** output);
void xModelBucket_SetMaterialFX(RpAtomic* model, xModelPipe& pipe);
void xModelBucket_InsertBucket(RpAtomic* data, xModelPipe& pipe, U32 subObjects);
void xModelBucket_Init();
xModelBucket** xModelBucket_GetBuckets(RpAtomic* data);
void xModelBucket_Begin();
#if !RAT && !ROTU
#define xModelBucket_Add(minst, unused) xModelBucket_Add(minst) // ALIAS (evilengine)
#endif
void xModelBucket_Add(xModelInstance* minst, bool);
#if !RAT && !ROTU
#define xModelBucket_AddAlphaFade(minst, alphaFade, unused) xModelBucket_AddAlphaFade(minst, alphaFade) // ALIAS (evilengine)
#endif
void xModelBucket_AddAlphaFade(xModelInstance* minst, F32 alphaFade, bool);
void xModelBucket_RenderOpaqueBegin();
void xModelBucket_RenderOpaque(S32 maxLayer);
void xModelBucket_RenderAlphaBegin();
void _xModelBucket_SkipAlphaLayer(S32 maxLayer); // UNUSED
#if DEBUG || RELEASE
void ValidateRenderStateExpectations(const xModelInstance* model, U32 pipeFlags);
void xModelBucket_InitBadSetModelsCheck();
void xModelBucket_DoGCAsserts();
#endif
void xModelBucket_RenderAlphaLayer(S32 maxLayer);
bool xModelBucket_RenderAny(S32 maxLayer);
void xModelBucket_RenderAlphaEnd();
void xModelBucket_Deinit();
void xModelBucket_PreAllocModelPipe(RpAtomic* m); // UNUSED

#endif
