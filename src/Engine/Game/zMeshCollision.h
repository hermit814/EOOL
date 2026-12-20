#ifndef ZMESHCOLLISION_H
#define ZMESHCOLLISION_H

#include "xMath2.h"

struct xEntCollis;
class zMeshCircle;
class zMeshPosition;
#if RT_FIRST_PLAYABLE
class zMeshSweptCircle;
#elif RAT && !ALLGAMES_SUPPORT
class zSweptCircle;
#else
class zSweptCircle
{
public:
    xVec2 start;
    F32 radius;
    F32 dist;
    xVec2 dir;
    xVec2 end;
    xVec2 left;
    F32 curDist;
    bool hitSomething;
    U32 hitEdge;
    zMeshCircle* hitCircle;
    xVec2 contactPoint;
    xVec2 finalPosition;
    xVec2 hitNormal;

    void Prepare(const xVec2& start, F32 radius, const xVec2& dir, F32 dist);
    void Prepare(const xVec3& start, F32 radius, const xVec3& dir, F32 dist);
    void GetResults();
};
#endif

#if RT_FIRST_PLAYABLE
bool zMeshCollisionSweptCircleToMesh(zMeshSweptCircle& sweptCircle, zMeshPosition& meshPosition);
bool zMeshCollisionSweptCircleToCircles(zMeshSweptCircle& sweptCircle, zMeshCircle* nearbyCircles);
#else
bool zMeshCollisionSweptCircleToMesh(zSweptCircle& sweptCircle, zMeshPosition& meshPosition);
bool zMeshCollisionSweptCircleToCircles(zSweptCircle& sweptCircle, zMeshCircle* nearbyCircles);
#endif
bool zMeshCollisionSweptCircleEnemies(zMeshPosition& meshPosition, F32 radius, const xVec2& desiredDpos, zMeshCircle* nearbyCircles);
bool zMeshCollisionDepenetrateEnemies(zMeshPosition& meshPosition, F32 radius, zMeshCircle* nearbyCircles, U32 filterBaseType);
void zMeshCollisionFindEdgePenetrations(const zMeshPosition& meshPosition, F32 radius, xEntCollis* collis);

#endif
