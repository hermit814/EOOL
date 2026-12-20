#ifndef ZRETICLE_H
#define ZRETICLE_H

#include "xBase.h"
#include "xColor.h"
#include "xMath3.h"
#include "zIconAsset.h"
#include "zInteraction.h"

// zIcon::runFlags
#define k_ZICON_ON 0x1 // GUESSED NAME

struct zIcon : xBase
{
    zIconAsset* iconAsset;
    xMat4x3 mat;
    F32 currAlpha;
    U32 runFlags;
};

void zReticle_Init();
F32 zReticle_RotateSwirl(F32 angle, F32 dt);
void zReticle_Update(F32 dt);
void zReticle_GetSwirlColor(xColor* color);
void zReticle_GetLetterColor(xColor* color);
#if RAT || ROTU
void zReticle_RenderSwirl(xMat4x3* mat, F32 angle, xColor color1, xColor color2);
void zReticle_RenderLetter(xMat4x3* mat, xColor color);
#elif IN_JUL19
void zReticle_RenderSwirl(xMat4x3* mat, F32 angle, F32 alpha);
void zReticle_RenderLetter(xMat4x3* mat, F32 alpha);
#else
void zReticle_RenderSwirl(xMat4x3* mat, F32 angle, xColor color);
void zReticle_RenderLetter(xMat4x3* mat, xColor color);
#endif
void zReticle_Render();
#if IN_JUL19
void zReticle_NewActive(const xVec3* pos, F32 radius);
#else
void zReticle_NewActive(const xVec3* pos, F32 radius, xColor* color = NULL);
#endif
void zReticle_ActiveOff();
void zReticle_MoveActive(const xVec3* pos);
void zReticle_MoveActive(const xVec3* pos, F32 radius);
#if DEBUG || RELEASE
void zReticle_AddTweaks();
#endif
void zIcon_Init(xBase& data, xDynAsset& asset, size_t asset_size);
void zIcon_Init(zIcon* icon, zIconAsset* asset);
void zIcon_Reset();
void zIcon_Update(F32 dt);
F32 zIcon_GetNewAlpha(F32 currAlpha, F32 dt, const xVec3& pos, bool active, F32 radius);
void zIcon_EventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase*, U32);
void zIcon_Render();
void zIcon_Render(const xMat4x3& mat, F32 alpha, zInteractionType type);
void zIcon_Render(const xMat4x3& mat, F32 alpha);
void zIcon_Render(const xMat4x3& mat, xColor& color1, xColor& color2);

#endif
