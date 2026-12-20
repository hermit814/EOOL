// ADDED (evilengine, --allgames): generated from Rise of the Underminer's in2/zFXFrozoneDodge.h, then adapted to build on
// Ratatouille's engine; changes are marked ADDED (evilengine. Part of the Rise of the Underminer player layer
// (namespace in2, see zIN2Player.h and docs/allgames.md).
#ifndef ZIN2_ZIN2FXFROZONEDODGE_H
#define ZIN2_ZIN2FXFROZONEDODGE_H

#if ALLGAMES_SUPPORT

#include "xDecal.h"
#include "xMath.h"

struct xEntFrame;

namespace in2
{
class zFrozonePlayerDodge;

class zFXFrozoneDodge
{
public:
    void Setup();
    void Begin();
    void End();
    void Update(F32 dt, xEntFrame* frame, zFrozonePlayerDodge* dodge);

private:
    bool firstUpdate;
    bool finished;
    bool blastPending;
    xResponseCurve decalResponseCurve;
    xDecal::emit_context decalContext;
    F32 decalTimer;
    U32 decalCount;
};

class zFXIceSpray
{
public:
    static void Init();
    static void Emit(const xVec3& pos, const xVec3& dir, F32 dt, F32 rate);
};

} // namespace in2

#endif

#endif
