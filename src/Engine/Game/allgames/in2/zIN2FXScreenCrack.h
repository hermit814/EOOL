// ADDED (evilengine, --allgames): generated from Rise of the Underminer's in2/zFXScreenCrack.h, then adapted to build on
// Ratatouille's engine; changes are marked ADDED (evilengine. Part of the Rise of the Underminer player layer
// (namespace in2, see zIN2Player.h and docs/allgames.md).
#ifndef ZIN2_ZIN2FXSCREENCRACK_H
#define ZIN2_ZIN2FXSCREENCRACK_H

#if ALLGAMES_SUPPORT

#include "types.h"

struct xVec2;

namespace in2
{
class zFXScreenCrackSegment;

class zFXScreenCrack
{
public:
    static void Init();
    bool Start(const xVec2& pos, const xVec2& dir, F32 life);
    void Grow();
    const xVec2& GetPosition();

private:
    zFXScreenCrackSegment* root;
};

} // namespace in2

#endif

#endif
