#include "xCommon.h"
#include "crash/zGoolCollide.h"

#include "xCollideSweptSphere.h"

// The player's swept-sphere collision against Crash scenery (zGoolCollide does the work).
// Kept apart from zGoolCollide.cpp so that file stays free of the model/JSP headers that
// xCollideSweptSphere.h pulls in.

S32 zGoolSweptSphereToScenery(xSweptSphere* sws)
{
    F32 dist;
    xVec3 contact;

    if (!sws || sws->curdist <= 0.0f)
        return 0;
    if (!zGoolSweepSphere(&sws->start, &sws->dir, sws->radius, sws->curdist, &dist, &contact))
        return 0;
    if (dist >= sws->curdist)
        return 0;

    // like xSweptSphereToSphere: the distance travelled and the touched point; the normal
    // comes from them in xSweptSphereGetResults
    sws->curdist = dist;
    sws->worldContact = contact;
    sws->oid = ZGOOL_COLLIDE_OID + 6;
    sws->optr = NULL;
    sws->mptr = NULL;
    sws->jsp = NULL;
    sws->bspTriangle = NULL;
    sws->type = exCOLLIDESPHEREHITTYPE_INTERIOR;
    {
        xVec3 pos, n;
        pos.x = sws->start.x + sws->dir.x * dist;
        pos.y = sws->start.y + sws->dir.y * dist;
        pos.z = sws->start.z + sws->dir.z * dist;
        n.x = pos.x - contact.x;
        n.y = pos.y - contact.y;
        n.z = pos.z - contact.z;
        F32 len = xsqrt(n.x * n.x + n.y * n.y + n.z * n.z);
        if (len > 0.0f) {
            n.x /= len;
            n.y /= len;
            n.z /= len;
        } else {
            n.x = -sws->dir.x;
            n.y = -sws->dir.y;
            n.z = -sws->dir.z;
        }
        sws->tri_plane.norm = n;
        sws->tri_plane.d = n.x * contact.x + n.y * contact.y + n.z * contact.z;
    }
    return 1;
}
