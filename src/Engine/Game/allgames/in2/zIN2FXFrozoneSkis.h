// ADDED (evilengine, --allgames): generated from Rise of the Underminer's in2/zFXFrozoneSkis.h, then adapted to build on
// Ratatouille's engine; changes are marked ADDED (evilengine. Part of the Rise of the Underminer player layer
// (namespace in2, see zIN2Player.h and docs/allgames.md).
#ifndef ZIN2_ZIN2FXFROZONESKIS_H
#define ZIN2_ZIN2FXFROZONESKIS_H

#if ALLGAMES_SUPPORT

#include "types.h"

struct xModelInstance;

namespace in2
{
class zFrozonePlayer;

class zFXFrozoneSkis
{
public:
    static void SetPowerupLevel(S32 level);
    static void Init(zFrozonePlayer* player);
    static void Reset();
    static void Begin();
    static void End(bool immediate);
    static void Update(F32 dt, zFrozonePlayer* player);
    static void Render();
    static void CollisionEmit(xModelInstance* model);
};

} // namespace in2

#endif

#endif
