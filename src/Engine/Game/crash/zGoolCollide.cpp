#include "xCommon.h"
#include "crash/zGoolCollide.h"

#include "crash/cNS.h"
#include "crash/cPlatform.h"
#include "crash/cGool.h"
#include "crash/cSolid.h"
#include "crash/zGoolEventBridge.h"
#include "xMath.h"

S32 gGoolCollideEnabled = 1;
S32 gGoolEntityCollideObjects = 1;
const void* gGoolCollideEntity;
S32 (*gGoolCollideIgnore)(const void* entity, gool_object* obj);
void (*gGoolCollideStanding)(const void* entity, gool_object* obj);

static gool_object* sNodeObj; // the GOOL object whose bound is being reported (NULL: scenery)
static const F32* sNodeMotion; // how far that object moved since the last frame (GOOL units)

// Every collidable GOOL object's bound as it's drawn this frame (smoothed), with how far it moved
// since the last one. Made once a frame after GOOL steps (zGoolCollide_UpdateBounds), for every
// object wherever it is: c1's own list (gGoolObjectBounds) is a GOOL frame behind and, once Crash
// exists, leaves out objects out of his range.
#define GOOL_ENTITY_BOUND_MAX (GOOL_OBJECT_COUNT * 2)

struct zGoolEntityBound
{
    cBound bound;
    gool_object* obj;
    F32 motion[3];
};

static zGoolEntityBound sBounds[2][GOOL_ENTITY_BOUND_MAX];
static S32 sBoundCount[2];
static S32 sBoundCur;     // which of the two lists is this frame's
static S32 sBoundsReady;  // the lists have been made since the scene started

S32 gGoolPlayerSpinAttack = 1;

// Whether entities collide with obj (see gGoolEntityCollideObjects)
static S32 zGoolObjectIsSolidToEntities(gool_object* obj)
{
    if (!obj || obj->handle.type != GOOL_HANDLE_OBJECT || obj == gGoolNoclipObj)
        return 0; // EvilEngine's own stand-ins (foreign), dead objects, no-clip
    if (gGoolEntityCollideObjects >= 2)
        return 1;
    if (obj == gGoolCrash)
        return 1;
    if (obj->status_b & (GOOL_FLAG_SOLID_TOP | GOOL_FLAG_SOLID_SIDES | GOOL_FLAG_SOLID_BOTTOM))
        return 1;
    {
        gool_header* h = GoolObjectHeader(obj); // enemies (c1 categories 0x300 and 0x400)
        return h && (h->category == 0x300 || h->category == 0x400);
    }
}

static S32 zGoolBuildBound(gool_object* obj, S32)
{
    zGoolEntityBound* list = sBounds[sBoundCur];
    const zGoolEntityBound* prev = sBounds[sBoundCur ^ 1];
    zGoolEntityBound* b;
    S32 i;

    if (obj->handle.type != GOOL_HANDLE_OBJECT || !(obj->status_b & GOOL_FLAG_COLLIDABLE))
        return 0;
    if (sBoundCount[sBoundCur] >= GOOL_ENTITY_BOUND_MAX)
        return 0;
    b = &list[sBoundCount[sBoundCur]++];
    b->obj = obj;
    GoolObjectWorldBound(obj, &b->bound);
    b->motion[0] = b->motion[1] = b->motion[2] = 0.0f;
    for (i = 0; i < sBoundCount[sBoundCur ^ 1]; i++) {
        if (prev[i].obj == obj) {
            b->motion[0] = (F32)(b->bound.p1.x - prev[i].bound.p1.x);
            b->motion[1] = (F32)(b->bound.p1.y - prev[i].bound.p1.y);
            b->motion[2] = (F32)(b->bound.p1.z - prev[i].bound.p1.z);
            { // a jump of more than 2 m is a teleport (a respawn), not a move into anyone
                F32 far = 2.0f * zGoolUnitsPerMeterScaled();
                if (b->motion[0] * b->motion[0] + b->motion[1] * b->motion[1] + b->motion[2] * b->motion[2] > far * far)
                    b->motion[0] = b->motion[1] = b->motion[2] = 0.0f;
            }
            break;
        }
    }
    return 0;
}

void zGoolCollide_UpdateBounds()
{
    S32 i;

    sBoundCur ^= 1;
    sBoundCount[sBoundCur] = 0;
    for (i = 0; i < GOOL_HANDLE_COUNT; i++)
        GoolObjectHandleTraverseTreePreorder((gool_object*)&gGoolHandles[i], zGoolBuildBound, 0);
    sBoundsReady = 1;
}

void zGoolCollide_Reset()
{
    sBoundCount[0] = sBoundCount[1] = 0;
    sBoundsReady = 0;
}

// The solid cells of Crash scenery that intersect box, then the GOOL objects whose bounds
// do (as drawn this frame), all as solid boxes to func
static void zGoolForEachSolid(const cBound* box, cSolidNodeFunc func, void* context)
{
    S32 i;

    sNodeObj = NULL;
    sNodeMotion = NULL;
    cSolidForEachNode(box, func, context);
    if (!gGoolEntityCollideObjects)
        return;
    if (sBoundsReady) {
        const zGoolEntityBound* list = sBounds[sBoundCur];
        for (i = 0; i < sBoundCount[sBoundCur]; i++) {
            const zGoolEntityBound* b = &list[i];
            if (!zGoolObjectIsSolidToEntities(b->obj))
                continue;
            if (b->bound.p2.x <= box->p1.x || b->bound.p1.x >= box->p2.x || b->bound.p2.y <= box->p1.y
                || b->bound.p1.y >= box->p2.y || b->bound.p2.z <= box->p1.z || b->bound.p1.z >= box->p2.z)
                continue;
            if (gGoolCollideEntity && gGoolCollideIgnore && gGoolCollideIgnore(gGoolCollideEntity, b->obj))
                continue; // the entity follows this object
            sNodeObj = b->obj;
            sNodeMotion = b->motion;
            if (func(&b->bound, 1, context)) { // 1: a solid scenery cell
                sNodeObj = NULL;
                sNodeMotion = NULL;
                return;
            }
        }
        sNodeObj = NULL;
        sNodeMotion = NULL;
        return;
    }
    for (i = 0; i < gGoolObjectBoundCount && i < GOOL_BOUND_COUNT; i++) {
        gool_bound* b = &gGoolObjectBounds[i];
        if (!zGoolObjectIsSolidToEntities(b->obj))
            continue;
        if (b->bound.p2.x <= box->p1.x || b->bound.p1.x >= box->p2.x || b->bound.p2.y <= box->p1.y
            || b->bound.p1.y >= box->p2.y || b->bound.p2.z <= box->p1.z || b->bound.p1.z >= box->p2.z)
            continue;
        if (gGoolCollideEntity && gGoolCollideIgnore && gGoolCollideIgnore(gGoolCollideEntity, b->obj))
            continue; // the entity follows this object
        sNodeObj = b->obj;
        if (func(&b->bound, 1, context)) { // 1: a solid scenery cell
            sNodeObj = NULL;
            return;
        }
    }
    sNodeObj = NULL;
}

#define FLOOR_NY 0.72f // contact normals steeper than this are floors (and ceilings)

struct zGoolContact
{
    S32 valid;
    F32 n[3];  // surface normal, out of the cell (toward the sphere)
    F32 pen;   // penetration along n (GOOL units)
};

struct zGoolSphereQuery
{
    F32 c[3]; // center, GOOL units
    F32 r;
    zGoolContact floor;
    zGoolContact ceil;
    F32 push[4]; // +x, -x, +z, -z (GOOL units)
    // fast falls
    S32 sweep;
    F32 sweepTop;    // feet path: from sweepTop down to the feet
    F32 bestTop;     // highest cell top found on that path
    F32 standTol;    // how near its top a sphere's bottom stands on a GOOL object
};

static inline F32 fclamp(F32 v, F32 lo, F32 hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

// Whether the GOOL object being reported (sNodeObj, moving by sNodeMotion) ran into the sphere
// from behind it this frame: the sphere is in its path (within its height and its width across the
// way it moves) and was ahead of its leading face before it moved. Then the sphere goes out ahead
// of that face (n, pen), however far the object has got past its center.
static S32 zGoolPushedAhead(const zGoolSphereQuery* q, const F32* lo, const F32* hi, F32* n, F32* pen)
{
    F32 ax, az, mv, before;
    S32 axis, across;

    if (!sNodeObj || !sNodeMotion || (sNodeMotion[0] * sNodeMotion[0] + sNodeMotion[2] * sNodeMotion[2]) <= 1.0f)
        return 0;
    if (q->c[1] <= lo[1] || q->c[1] >= hi[1])
        return 0; // over or under it: floors and ceilings as usual
    ax = sNodeMotion[0] < 0.0f ? -sNodeMotion[0] : sNodeMotion[0];
    az = sNodeMotion[2] < 0.0f ? -sNodeMotion[2] : sNodeMotion[2];
    axis = ax >= az ? 0 : 2;
    across = axis == 0 ? 2 : 0;
    if (q->c[across] < lo[across] || q->c[across] > hi[across])
        return 0; // beside its path: it only brushes the sphere
    mv = sNodeMotion[axis];
    if (mv > 0.0f) {
        before = hi[axis] - mv; // the leading face before the move
        if (q->c[axis] < before - q->r)
            return 0; // was already inside or behind it
        *pen = hi[axis] - q->c[axis] + q->r;
    } else {
        before = lo[axis] - mv;
        if (q->c[axis] > before + q->r)
            return 0;
        *pen = q->c[axis] - lo[axis] + q->r;
    }
    if (*pen <= 0.0f)
        return 0; // ahead of it already
    n[0] = n[1] = n[2] = 0.0f;
    n[axis] = mv > 0.0f ? 1.0f : -1.0f;
    return 1;
}

static S32 zGoolSphereNode(const cBound* nb, U32, void* context)
{
    zGoolSphereQuery* q = (zGoolSphereQuery*)context;
    F32 lo[3], hi[3], d[3], n[3], dist2, dist, pen;
    S32 i;

    lo[0] = (F32)nb->p1.x; lo[1] = (F32)nb->p1.y; lo[2] = (F32)nb->p1.z;
    hi[0] = (F32)nb->p2.x; hi[1] = (F32)nb->p2.y; hi[2] = (F32)nb->p2.z;

    if (q->sweep && hi[1] <= q->sweepTop && hi[1] > q->c[1] - q->r
        && q->c[0] >= lo[0] && q->c[0] <= hi[0] && q->c[2] >= lo[2] && q->c[2] <= hi[2]) {
        if (hi[1] > q->bestTop)
            q->bestTop = hi[1];
    }

    // standing on a GOOL object: over its top, the bottom of the sphere near the top
    if (sNodeObj && gGoolCollideEntity && gGoolCollideStanding && q->c[1] > hi[1]
        && q->c[0] >= lo[0] - 0.5f * q->r && q->c[0] <= hi[0] + 0.5f * q->r
        && q->c[2] >= lo[2] - 0.5f * q->r && q->c[2] <= hi[2] + 0.5f * q->r
        && q->c[1] - q->r <= hi[1] + q->standTol && q->c[1] - q->r >= hi[1] - q->standTol - q->r)
        gGoolCollideStanding(gGoolCollideEntity, sNodeObj);

    dist2 = 0.0f;
    for (i = 0; i < 3; i++) {
        F32 cl = fclamp(q->c[i], lo[i], hi[i]);
        d[i] = q->c[i] - cl;
        dist2 += d[i] * d[i];
    }
    if (dist2 >= q->r * q->r)
        return 0;

    if (zGoolPushedAhead(q, lo, hi, n, &pen)) {
        // a GOOL object moving sideways into the sphere pushes it ahead of its leading face (the
        // nearest face could be the far one once it has moved past the center)
    } else if (dist2 > 1.0f) { // center outside the cell
        dist = xsqrt(dist2);
        for (i = 0; i < 3; i++)
            n[i] = d[i] / dist;
        pen = q->r - dist;
    } else { // center inside: leave through the nearest face
        F32 best = 1e30f;
        S32 axis = 1, sign = 1;
        for (i = 0; i < 3; i++) {
            F32 up = hi[i] - q->c[i], down = q->c[i] - lo[i];
            if (up < best) { best = up; axis = i; sign = 1; }
            if (down < best) { best = down; axis = i; sign = -1; }
        }
        n[0] = n[1] = n[2] = 0.0f;
        n[axis] = (F32)sign;
        pen = q->r + best;
    }

    if (n[1] > FLOOR_NY) {
        if (!q->floor.valid || pen * n[1] > q->floor.pen * q->floor.n[1]) {
            q->floor.valid = 1;
            q->floor.n[0] = n[0]; q->floor.n[1] = n[1]; q->floor.n[2] = n[2];
            q->floor.pen = pen;
        }
    } else if (n[1] < -FLOOR_NY) {
        if (!q->ceil.valid || pen * -n[1] > q->ceil.pen * -q->ceil.n[1]) {
            q->ceil.valid = 1;
            q->ceil.n[0] = n[0]; q->ceil.n[1] = n[1]; q->ceil.n[2] = n[2];
            q->ceil.pen = pen;
        }
    } else {
        F32 px = n[0] * pen, pz = n[2] * pen;
        if (px > q->push[0]) q->push[0] = px;
        if (-px > q->push[1]) q->push[1] = -px;
        if (pz > q->push[2]) q->push[2] = pz;
        if (-pz > q->push[3]) q->push[3] = -pz;
    }
    return 0;
}

// An environment collision: surface normal n, penetration pen (meters), sphere radius r
static void zGoolWriteColl(xCollis* coll, const F32* n, F32 pen, F32 r, U32 kind)
{
    F32 dist = r - pen;

    if (dist < 0.0f)
        dist = 0.0f;
    coll->flags = k_HIT_CALC_ALL | k_HIT_IT;
    coll->oid = ZGOOL_COLLIDE_OID + kind;
    coll->optr = NULL;
    coll->mptr = NULL;
    coll->dist = dist;
    coll->test_dist = dist;
    coll->norm.x = n[0];
    coll->norm.y = n[1];
    coll->norm.z = n[2];
    coll->hdng.x = -n[0]; // toward the surface
    coll->hdng.y = -n[1];
    coll->hdng.z = -n[2];
    coll->tohit.x = -n[0] * dist;
    coll->tohit.y = -n[1] * dist;
    coll->tohit.z = -n[2] * dist;
    coll->depen.x = n[0] * pen;
    coll->depen.y = n[1] * pen;
    coll->depen.z = n[2] * pen;
    coll->tri.index = 0;
    coll->tri.r = 0.0f;
    coll->tri.d = 0.0f;
}

U8 zGoolCollideSphere(const xSphere* sphere, const xVec3* motion, xCollis* coll, U8 max)
{
    zGoolSphereQuery q;
    cBound box;
    S32 c[3];
    F32 m2u, u2m, r;
    U8 count = 0;
    S32 i;

    if (!gGoolCollideEnabled || !gCrashNS.inited || !sphere || !coll || !max)
        return 0;

    m2u = zGoolUnitsPerMeterScaled();
    u2m = 1.0f / m2u;
    r = sphere->r;
    if (r <= 0.0f)
        return 0;
    if (r > 4.0f)
        r = 4.0f;
    zGoolMetersToUnits(&sphere->center.x, c);

    cPlatformMemSet(&q, 0, sizeof(q));
    q.c[0] = (F32)c[0];
    q.c[1] = (F32)c[1];
    q.c[2] = (F32)c[2];
    q.r = r * m2u;
    q.bestTop = -1e30f;
    q.standTol = 0.1f * m2u; // 10 cm

    box.p1.x = c[0] - (S32)q.r;
    box.p1.y = c[1] - (S32)q.r - (gGoolCollideEntity ? (S32)q.standTol : 0);
    box.p1.z = c[2] - (S32)q.r;
    box.p2.x = c[0] + (S32)q.r + 1;
    box.p2.y = c[1] + (S32)q.r + 1;
    box.p2.z = c[2] + (S32)q.r + 1;

    // falling more than half the radius this frame: also look for floors passed through
    if (motion && motion->y < -0.5f * r) {
        F32 fall = -motion->y * m2u;
        if (fall > 8.0f * m2u)
            fall = 8.0f * m2u;
        q.sweep = 1;
        q.sweepTop = q.c[1] - q.r + fall;
        box.p2.y = CRASH_MAX(box.p2.y, (S32)q.sweepTop + 1);
    }

    zGoolForEachSolid(&box, zGoolSphereNode, &q);

    if (q.sweep && q.bestTop > q.c[1] - q.r && !q.floor.valid) {
        q.floor.valid = 1;
        q.floor.n[0] = 0.0f;
        q.floor.n[1] = 1.0f;
        q.floor.n[2] = 0.0f;
        q.floor.pen = q.bestTop - (q.c[1] - q.r);
    }

    if (q.floor.valid && count < max)
        zGoolWriteColl(&coll[count++], q.floor.n, q.floor.pen * u2m, r, 0);
    if (q.ceil.valid && count < max)
        zGoolWriteColl(&coll[count++], q.ceil.n, q.ceil.pen * u2m, r, 1);
    for (i = 0; i < 4 && count < max; i++) {
        static const F32 dirs[4][3] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
        if (q.push[i] > 0.0f)
            zGoolWriteColl(&coll[count++], dirs[i], q.push[i] * u2m, r, 2 + i);
    }
    return count;
}

// ----------------------------------------------------------------------------
// Swept spheres
// ----------------------------------------------------------------------------

struct zGoolSweepQuery
{
    F32 start[3]; // GOOL units
    F32 dir[3];
    F32 r;
    F32 skin;     // contact tolerance: a sphere resting on a cell counts as touching it
    F32 best;     // nearest hit so far (GOOL units along dir)
    F32 contact[3];
    S32 hit;
    gool_object* hitObj; // the GOOL object hit (NULL: scenery)
};

// Distance from p to the box, and the closest point on it
static F32 zGoolBoxDist(const F32* lo, const F32* hi, const F32* p, F32* q)
{
    F32 d2 = 0.0f;
    S32 i;

    for (i = 0; i < 3; i++) {
        F32 c = fclamp(p[i], lo[i], hi[i]);
        q[i] = c;
        d2 += (p[i] - c) * (p[i] - c);
    }
    return d2 > 0.0f ? xsqrt(d2) : 0.0f;
}

static F32 zGoolSweepDistAt(const zGoolSweepQuery* q, const F32* lo, const F32* hi, F32 t, F32* closest)
{
    F32 p[3];
    p[0] = q->start[0] + q->dir[0] * t;
    p[1] = q->start[1] + q->dir[1] * t;
    p[2] = q->start[2] + q->dir[2] * t;
    return zGoolBoxDist(lo, hi, p, closest);
}

static S32 zGoolSweepNode(const cBound* nb, U32, void* context)
{
    zGoolSweepQuery* q = (zGoolSweepQuery*)context;
    F32 lo[3], hi[3], c[3], d0, t0, t1, a, b, reach;
    S32 i, it;

    lo[0] = (F32)nb->p1.x; lo[1] = (F32)nb->p1.y; lo[2] = (F32)nb->p1.z;
    hi[0] = (F32)nb->p2.x; hi[1] = (F32)nb->p2.y; hi[2] = (F32)nb->p2.z;

    d0 = zGoolBoxDist(lo, hi, q->start, c);
    if (d0 < q->r + q->skin) { // already touching: blocks only motion toward the cell
        F32 to[3], len, along;
        if (d0 <= 0.0f)
            return 0; // inside: depenetration's job
        len = 0.0f;
        for (i = 0; i < 3; i++) {
            to[i] = c[i] - q->start[i];
            len += to[i] * to[i];
        }
        len = xsqrt(len);
        along = (to[0] * q->dir[0] + to[1] * q->dir[1] + to[2] * q->dir[2]) / len;
        if (along > 0.2f && q->best > 0.0f) {
            q->best = 0.0f;
            q->contact[0] = c[0]; q->contact[1] = c[1]; q->contact[2] = c[2];
            q->hit = 1;
            q->hitObj = sNodeObj;
        }
        return 0;
    }

    // the ray against the box grown by r bounds the first contact from below
    t0 = 0.0f;
    t1 = q->best;
    for (i = 0; i < 3; i++) {
        F32 l = lo[i] - q->r, h = hi[i] + q->r;
        if (q->dir[i] > -1e-6f && q->dir[i] < 1e-6f) {
            if (q->start[i] < l || q->start[i] > h)
                return 0;
        } else {
            F32 inv = 1.0f / q->dir[i];
            F32 ta = (l - q->start[i]) * inv, tb = (h - q->start[i]) * inv;
            if (ta > tb) { F32 tmp = ta; ta = tb; tb = tmp; }
            if (ta > t0) t0 = ta;
            if (tb < t1) t1 = tb;
            if (t0 > t1)
                return 0;
        }
    }

    // distance to the box is convex along the ray: find its minimum on [t0, t1]...
    a = t0;
    b = t1;
    for (it = 0; it < 24; it++) {
        F32 m1 = a + (b - a) * (1.0f / 3.0f), m2 = b - (b - a) * (1.0f / 3.0f);
        if (zGoolSweepDistAt(q, lo, hi, m1, c) < zGoolSweepDistAt(q, lo, hi, m2, c))
            b = m2;
        else
            a = m1;
    }
    t1 = 0.5f * (a + b);
    // contact means coming closer than r - skin: grazing a cell, like the seam between
    // two floor cells a sphere slides over, doesn't stop it
    reach = q->r - q->skin;
    if (zGoolSweepDistAt(q, lo, hi, t1, c) > reach)
        return 0; // passes by (a corner or edge of the grown box)
    // ...then where it first comes within r
    a = t0;
    b = t1;
    if (zGoolSweepDistAt(q, lo, hi, a, c) <= reach) {
        b = a;
    } else {
        for (it = 0; it < 24; it++) {
            F32 m = 0.5f * (a + b);
            if (zGoolSweepDistAt(q, lo, hi, m, c) > reach)
                a = m;
            else
                b = m;
        }
    }
    if (b >= q->best)
        return 0;
    zGoolSweepDistAt(q, lo, hi, b, c);
    q->best = b;
    q->contact[0] = c[0]; q->contact[1] = c[1]; q->contact[2] = c[2];
    q->hit = 1;
    q->hitObj = sNodeObj;
    return 0;
}

S32 zGoolSweepSphere(const xVec3* start, const xVec3* dir, F32 radius, F32 maxDist, F32* hitDist, xVec3* contact)
{
    zGoolSweepQuery q;
    cBound box;
    S32 s[3];
    F32 m2u, ext;
    S32 i;

    if (!gGoolCollideEnabled || !gCrashNS.inited || radius <= 0.0f || maxDist <= 0.0f)
        return 0;
    m2u = zGoolUnitsPerMeterScaled();
    if (maxDist > 16.0f)
        maxDist = 16.0f;
    zGoolMetersToUnits(&start->x, s);
    q.start[0] = (F32)s[0];
    q.start[1] = (F32)s[1];
    q.start[2] = (F32)s[2];
    q.dir[0] = dir->x;
    q.dir[1] = dir->y;
    q.dir[2] = dir->z;
    q.r = radius * m2u;
    q.skin = 0.002f * m2u; // 2 mm
    q.best = maxDist * m2u;
    q.hit = 0;

    ext = q.r + 1.0f;
    for (i = 0; i < 3; i++) {
        F32 e = q.start[i] + q.dir[i] * q.best;
        F32 lo = (q.start[i] < e ? q.start[i] : e) - ext;
        F32 hi = (q.start[i] > e ? q.start[i] : e) + ext;
        (&box.p1.x)[i] = (S32)lo;
        (&box.p2.x)[i] = (S32)hi + 1;
    }
    q.hitObj = NULL;
    zGoolForEachSolid(&box, zGoolSweepNode, &q);
    if (!q.hit)
        return 0;
    // landing on (or resting on) a GOOL object's top: the entity stands on it
    if (q.hitObj && gGoolCollideEntity && gGoolCollideStanding && q.dir[1] < -0.7f
        && q.contact[1] <= q.start[1] - 0.5f * q.r)
        gGoolCollideStanding(gGoolCollideEntity, q.hitObj);
    *hitDist = q.best / m2u;
    {
        S32 cu[3];
        cu[0] = (S32)q.contact[0];
        cu[1] = (S32)q.contact[1];
        cu[2] = (S32)q.contact[2];
        zGoolUnitsToMeters(cu, &contact->x);
    }
    return 1;
}

// ----------------------------------------------------------------------------
// EvilEngine players' attacks against GOOL objects: as Crash's spin
// ----------------------------------------------------------------------------

// Who has been hit by which attack, so one swing hits each object once
#define GOOL_ATTACK_HIT_MAX 64

struct zGoolAttackHit
{
    const void* combat;
    const void* attack;
    gool_object* obj;
    F32 timer; // the attack's timer when it hit; a smaller one is a new swing
};

static zGoolAttackHit sAttackHits[GOOL_ATTACK_HIT_MAX];
static S32 sAttackHitNext;

static F32 zGoolPointBoxDist2(const F32* p, const cBound* b)
{
    F32 lo[3], hi[3], d2 = 0.0f;
    S32 i;

    lo[0] = (F32)b->p1.x; lo[1] = (F32)b->p1.y; lo[2] = (F32)b->p1.z;
    hi[0] = (F32)b->p2.x; hi[1] = (F32)b->p2.y; hi[2] = (F32)b->p2.z;
    for (i = 0; i < 3; i++) {
        F32 d = p[i] < lo[i] ? lo[i] - p[i] : (p[i] > hi[i] ? p[i] - hi[i] : 0.0f);
        d2 += d * d;
    }
    return d2;
}

void zGoolAttackSweep(xBase* attacker, const void* combat, const void* attack, F32 attackTimer, const xVec3* from,
                      const xVec3* to, F32 radius)
{
    S32 a[3], b[3], i, k, steps;
    F32 r, seg[3], len2;
    const zGoolEntityBound* list;

    if (!gGoolPlayerSpinAttack || !gCrashNS.inited || !sBoundsReady || !attacker || radius <= 0.0f)
        return;

    zGoolMetersToUnits(&from->x, a);
    zGoolMetersToUnits(&to->x, b);
    r = radius * zGoolUnitsPerMeterScaled();
    for (k = 0; k < 3; k++)
        seg[k] = (F32)(b[k] - a[k]);
    len2 = seg[0] * seg[0] + seg[1] * seg[1] + seg[2] * seg[2];
    steps = 1;
    if (len2 > 0.25f * r * r) { // points along the swing no further apart than half the radius
        steps = (S32)(xsqrt(len2) / (0.5f * r)) + 1;
        if (steps > 16)
            steps = 16;
    }

    list = sBounds[sBoundCur];
    for (i = 0; i < sBoundCount[sBoundCur]; i++) {
        gool_object* obj = list[i].obj;
        S32 hit = 0, j, s;

        if (obj->handle.type != GOOL_HANDLE_OBJECT || obj == gGoolNoclipObj || (obj->status_a & GOOL_FLAG_DYING))
            continue;
        if (obj == gGoolCrash)
            continue; // EvilEngine's attacks reach Crash through his stand-in, as damage (zGoolObject_HurtCrash)
        if (gGoolCollideIgnore && gGoolCollideIgnore(attacker, obj))
            continue; // the attacker follows this object
        for (s = 0; s <= steps && !hit; s++) {
            F32 t = (F32)s / (F32)steps, p[3];
            for (k = 0; k < 3; k++)
                p[k] = (F32)a[k] + seg[k] * t;
            hit = zGoolPointBoxDist2(p, &list[i].bound) <= r * r;
        }
        if (!hit)
            continue;

        // once a swing
        for (j = 0; j < GOOL_ATTACK_HIT_MAX; j++) {
            zGoolAttackHit* h = &sAttackHits[j];
            if (h->obj == obj && h->combat == combat && h->attack == attack && attackTimer >= h->timer)
                break;
        }
        if (j < GOOL_ATTACK_HIT_MAX)
            continue;
        for (j = 0; j < GOOL_ATTACK_HIT_MAX; j++) { // a new swing of the same attack replaces the old record
            zGoolAttackHit* h = &sAttackHits[j];
            if (h->obj == obj && h->combat == combat)
                break;
        }
        if (j == GOOL_ATTACK_HIT_MAX) {
            j = sAttackHitNext;
            sAttackHitNext = (sAttackHitNext + 1) % GOOL_ATTACK_HIT_MAX;
        }
        sAttackHits[j].combat = combat;
        sAttackHits[j].attack = attack;
        sAttackHits[j].obj = obj;
        sAttackHits[j].timer = attackTimer;

        // what Crash's spin sends what it touches, from the attacker's stand-in, so GOOL code that
        // looks at the sender (to fling away from it) finds the attacker where it is
        {
            gool_object* sender = zGoolForeignFor(attacker);
            U32 arg = 0;
            zGoolForeignSync();
            GoolSendEvent(sender, obj, GOOL_EVENT_SPIN_HIT, 1, &arg);
        }
    }
}

gool_object* zGoolEnemyTouching(const F32* center, F32 radius)
{
    S32 c[3], i;
    F32 p[3], r;
    const zGoolEntityBound* list;

    if (!gCrashNS.inited || !sBoundsReady || radius <= 0.0f)
        return NULL;
    zGoolMetersToUnits(center, c);
    p[0] = (F32)c[0];
    p[1] = (F32)c[1];
    p[2] = (F32)c[2];
    r = radius * zGoolUnitsPerMeterScaled();
    list = sBounds[sBoundCur];
    for (i = 0; i < sBoundCount[sBoundCur]; i++) {
        gool_object* obj = list[i].obj;
        gool_header* header;
        if (obj == gGoolCrash || obj->handle.type != GOOL_HANDLE_OBJECT || (obj->status_a & GOOL_FLAG_DYING))
            continue;
        header = GoolObjectHeader(obj);
        if (!header || header->category != 0x300)
            continue;
        if (zGoolPointBoxDist2(p, &list[i].bound) <= r * r)
            return obj;
    }
    return NULL;
}

void zGoolAttackReset()
{
    S32 j;
    for (j = 0; j < GOOL_ATTACK_HIT_MAX; j++)
        sAttackHits[j].obj = NULL;
    sAttackHitNext = 0;
}
