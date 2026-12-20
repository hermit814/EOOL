#ifndef ZNPCCOMBAT_H
#define ZNPCCOMBAT_H

#include "xEnt.h"

#if RAT || ROTU
struct xHierarchyBoundInitData;
class zCombatAttack;

struct zNPCCombatInitData
{
    xHierarchyBoundInitData* hierarchy;
    F32 masterRadius;
    // GUESSED NAMES
    zCombatAttack* stateTable;
    U16 stateTableSize;
};
#endif

void zNPCCombatInit();
void zNPCCombatReset();
#if RAT || ROTU
void zNPCCombatSetCombat(xEnt* ent, U32, const char* root, zNPCCombatInitData* init, U32,
                         U16 hitPoints, F32 scale);
#else
void zNPCCombatSetCombat(xEnt* ent, U32 id, const char* root, U32 atkTblID, U32,
                         U16 hitPoints, F32 scale);
#endif

#endif
