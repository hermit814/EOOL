#include "xCommon.h"
#include "crash/zGoolEnv.h"

#include "crash/cGool.h"
#include "crash/cNS.h"
#include "crash/cPlatform.h"
#include "crash/zGoolEventBridge.h"
#include "crash/zGoolLog.h"
#include "crash/zGoolObject.h"
#include "xBound.h"
#include "xCollide.h"
#include "xEnt.h"
#include "xEnv.h"
#include "xMath.h"
#include "xMath3.h"
#include "zBase.h"
#include "zGlobals.h"
#include "zScene.h"

S32 gGoolSolidJSP = 1;
S32 gGoolSolidEntities = 1;
S32 gGoolSolidCharacters = 1;

#define SOLID_ENT_MAX 1024 // Ratatouille's levels have hundreds of simple objects
#define FLOOR_MIN_NY 0.5f  // steeper than 60 degrees isn't a floor
#define WALL_MAX_NY 0.7f   // contacts flatter than this are walls
#define PUSH_PASSES 2

struct zGoolSolidEnt
{
    xEnt* ent;
    xBox box; // world bounds, for culling
};

static zGoolSolidEnt sEnts[SOLID_ENT_MAX];
static S32 sEntCount;
static S32 sLoggedCount = -1;
static S32 sCharCount; // how many of sEnts are players and NPCs
static S32 sLoggedChars = -1;

static U32 sStep; // GOOL frames
static void CarryRiders();

// ----------------------------------------------------------------------------
// What's solid: platforms and simple objects with collision on
// ----------------------------------------------------------------------------

// Players and NPCs: solid by their bounds while they collide at all
static S32 IsCharacter(const xEnt* ent)
{
    return (ent->collType & (k_XENT_COLLTYPE_PC | k_XENT_COLLTYPE_NPC)) != 0;
}

static S32 IsSolidEntity(xEnt* ent)
{
    if (!ent || !(ent->baseFlags & k_XBASE_IS_ENTITY) || !xBaseIsEnabled(ent))
        return 0;
    if (ent->bound.type == k_XBOUNDTYPE_NONE || ent->bound.type == k_XBOUNDTYPE_CYLINDER)
        return 0;
    if (zGoolObject_IsFollower(ent))
        return 0; // moved by a GOOL object: it would block its own object
    if (IsCharacter(ent)) {
        if (!gGoolSolidCharacters || (ent->collType & k_XENT_COLLTYPE_INHIBIT))
            return 0;
        return (ent->flags & k_XENT_IS_VISIBLE) != 0; // hidden players and NPCs are out of play
    }
    if (ent->baseType != eBaseTypePlatform && ent->baseType != eBaseTypeStatic // simple objects are "static"
#if RAT
        && ent->baseType != eBaseTypeSpringboard // Ratatouille's springboards (zSpringboard): Crash bounces on them
#endif
    )
        return 0;
    // collision off (CollisionOff, inhibited simple objects): not checked by anyone
    if (ent->collType == k_XENT_COLLTYPE_NONE || (ent->collType & k_XENT_COLLTYPE_INHIBIT))
        return 0;
    if (!(ent->chkby & (k_XENT_COLLTYPE_PC | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_DYN)))
        return 0;
    return 1;
}

static void AddSolid(xEnt* ent)
{
    S32 i;

    S32 character;

    if (sEntCount >= SOLID_ENT_MAX || !IsSolidEntity(ent))
        return;
    character = IsCharacter(ent);
    if (!gGoolSolidEntities && !character)
        return;
    // players and NPCs come first and can be in more than one list (the NPC grid, the scene's NPCs, its entities);
    // anything else is listed once (and a second listing would only push the same way again)
    if (character) {
        for (i = 0; i < sEntCount; i++) {
            if (sEnts[i].ent == ent)
                return;
        }
    }
    if (character)
        sCharCount++;
    sEnts[sEntCount].ent = ent;
    xBoundGetBox(sEnts[sEntCount].box, ent->bound);
    sEntCount++;
}

static void zGoolEnvStepBegin()
{
    zScene* sc = globals.sceneCur;
    S32 i;

    sEntCount = 0;
    sCharCount = 0;
    if ((gGoolSolidEntities || gGoolSolidCharacters) && sc) {
        // players and NPCs first, so a full list (a level with more solid simple objects than it holds) keeps them
        if (gGoolSolidCharacters) {
            static xEnt* gridNPCs[SOLID_ENT_MAX];
            S32 n = zGoolObject_GridNPCs(gridNPCs, SOLID_ENT_MAX); // Ratatouille's NPC entities are only here
            for (i = 0; i < n; i++)
                AddSolid(gridNPCs[i]);
            if (sc->npcs) { // NPCs the scene keeps apart
                for (i = 0; i < sc->numNpcs; i++)
                    AddSolid(sc->npcs[i]);
            }
            if (sc->actEnts) { // players
                for (i = 0; i < sc->numActEnts; i++) {
                    if (sc->actEnts[i] && IsCharacter(sc->actEnts[i]))
                        AddSolid(sc->actEnts[i]);
                }
            }
        }
        if (sc->actEnts) {
            for (i = 0; i < sc->numActEnts; i++)
                AddSolid(sc->actEnts[i]);
        }
    }
    sStep++;
    CarryRiders(); // before objects move this frame

    if (sEntCount != sLoggedCount || sCharCount != sLoggedChars) {
        zGoolLog("%d EvilEngine entities (platforms, simple objects, players, NPCs) are solid to GOOL objects, %d of them "
                 "players and NPCs%s", sEntCount, sCharCount, sEntCount >= SOLID_ENT_MAX ? " (the most kept)" : "");
        sLoggedCount = sEntCount;
        sLoggedChars = sCharCount;
    }
}

static xModelInstance* CollisionModel(xEnt* ent)
{
    if (IsCharacter(ent) || ent->collLev != k_XENT_COLLLEV_MODEL) // characters collide by bound
        return NULL;
    return ent->collModel ? ent->collModel : ent->model;
}

// ----------------------------------------------------------------------------
// Riders: GOOL objects standing on platforms, simple objects, players and NPCs move (and
// turn) with them. Floors are found while objects move, so a rider is one whose last move
// landed it on the entity; at the start of every GOOL frame it's moved by however far the
// entity moved (and turned) since the last one.
// ----------------------------------------------------------------------------

#define RIDER_MAX 32

S32 gGoolRideEntities = 1;

struct zGoolEnvRider
{
    gool_object* obj;
    xEnt* ent;
    U32 seen;    // sStep it last stood on ent
    S32 placed;  // last* are valid
    xVec3 lastPos;
    F32 lastYaw;
};

static zGoolEnvRider sRiders[RIDER_MAX];

static F32 EntityYaw(const xMat4x3* m)
{
    return xatan2(m->at.x, m->at.z); // the turn xMat3x3RotY makes
}

static void RiderStanding(gool_object* obj, xEnt* ent)
{
    zGoolEnvRider* free = NULL;
    S32 i;

    if (!gGoolRideEntities || obj == gGoolNoclipObj)
        return;
    for (i = 0; i < RIDER_MAX; i++) {
        zGoolEnvRider* r = &sRiders[i];
        if (r->obj == obj) {
            if (r->ent != ent) {
                r->ent = ent;
                r->placed = 0;
            }
            r->seen = sStep;
            return;
        }
        if (!r->obj && !free)
            free = r;
    }
    if (free) {
        free->obj = obj;
        free->ent = ent;
        free->seen = sStep;
        free->placed = 0;
    }
}

static S32 IsListed(const xEnt* ent)
{
    S32 i;
    for (i = 0; i < sEntCount; i++) {
        if (sEnts[i].ent == ent)
            return 1;
    }
    return 0;
}

static void CarryRiders()
{
    F32 upm = zGoolUnitsPerMeterScaled();
    S32 i;

    for (i = 0; i < RIDER_MAX; i++) {
        zGoolEnvRider* r = &sRiders[i];
        xMat4x3* m;
        xVec3 pos, d;
        F32 yaw, dyaw;

        if (!r->obj)
            continue;
        if (!gGoolRideEntities || sStep - r->seen > 2 || r->obj->handle.type != GOOL_HANDLE_OBJECT
            || r->obj == gGoolNoclipObj || !IsListed(r->ent) || !r->ent->model || !r->ent->model->Mat) {
            r->obj = NULL; // stepped off, or either is gone
            continue;
        }
        m = (xMat4x3*)r->ent->model->Mat;
        pos = m->pos;
        yaw = EntityYaw(m);
        if (!r->placed) {
            r->lastPos = pos;
            r->lastYaw = yaw;
            r->placed = 1;
            continue;
        }
        d.x = pos.x - r->lastPos.x;
        d.y = pos.y - r->lastPos.y;
        d.z = pos.z - r->lastPos.z;
        dyaw = xClampAnglePI_PI(yaw - r->lastYaw);
        r->lastPos = pos;
        r->lastYaw = yaw;
        if (xabs(d.x) > 2.0f || xabs(d.y) > 2.0f || xabs(d.z) > 2.0f || xabs(dyaw) > 1.5f)
            continue; // a jump (teleport, respawn): don't fling the rider

        // turn: about the entity's center, and the object's own heading (c1 rot.x, 0x1000 a
        // turn, in the same sense)
        if (dyaw != 0.0f) {
            S32 tu[3];
            F32 om[3], ox, oz, c = icos(dyaw), sn = isin(dyaw);
            tu[0] = r->obj->trans.x;
            tu[1] = r->obj->trans.y;
            tu[2] = r->obj->trans.z;
            zGoolUnitsToMeters(tu, om);
            ox = om[0] - pos.x;
            oz = om[2] - pos.z;
            d.x += (c * ox + sn * oz) - ox;
            d.z += (-sn * ox + c * oz) - oz;
            r->obj->rot.x = (r->obj->rot.x + (S32)(dyaw * (4096.0f / (2.0f * 3.14159265f)))) & 0xFFF;
        }
        r->obj->trans.x += (S32)(d.x * upm);
        r->obj->trans.y += (S32)(d.y * upm);
        r->obj->trans.z += (S32)(d.z * upm);
    }
}

// ----------------------------------------------------------------------------
// Floors: a ray down
// ----------------------------------------------------------------------------

static S32 zGoolEnvFloorY(gool_object* obj, const cVec* at, S32 top, S32 bottom, S32* y)
{
    F32 upm = zGoolUnitsPerMeterScaled();
    S32 tu[3];
    F32 tm[3], len, best;
    xEnt* bestEnt = NULL;
    xRay3 ray;
    xEnv* env;
    S32 i;

    if (top <= bottom || !gCrashNS.inited)
        return 0;
    tu[0] = at->x;
    tu[1] = top;
    tu[2] = at->z;
    zGoolUnitsToMeters(tu, tm);
    len = (F32)(top - bottom) / upm;
    if (len > 9999.0f)
        len = 9999.0f;
    ray.origin.x = tm[0];
    ray.origin.y = tm[1];
    ray.origin.z = tm[2];
    ray.dir.x = 0.0f;
    ray.dir.y = -1.0f;
    ray.dir.z = 0.0f;
    ray.min_t = 0.0f;
    ray.max_t = len;
    ray.flags = XRAY3_USE_MAX;
    best = len + 1.0f;

    env = globals.sceneCur ? globals.sceneCur->env : NULL;
    if (gGoolSolidJSP && env && env->geom) {
        xCollis c;
        c.flags = k_HIT_CALC_ALL;
        if (xRayHitsEnv(&ray, env, &c) && c.dist >= 0.0f && c.dist < best && c.norm.y >= FLOOR_MIN_NY) {
            best = c.dist;
            bestEnt = NULL;
        }
    }
    for (i = 0; i < sEntCount; i++) {
        zGoolSolidEnt* se = &sEnts[i];
        xModelInstance* m;
        xCollis c;

        if (tm[0] < se->box.lower.x || tm[0] > se->box.upper.x || tm[2] < se->box.lower.z || tm[2] > se->box.upper.z)
            continue;
        if (se->box.upper.y < tm[1] - len || se->box.lower.y > tm[1])
            continue;
        c.flags = k_HIT_CALC_ALL;
        c.dist = HUGE;
        m = CollisionModel(se->ent);
        if (m) {
            if (!xRayHitsModel(&ray, m, &c) || c.norm.y < FLOOR_MIN_NY)
                continue;
        } else {
            c.flags = 0;
            xRayHitsBound(&ray, &se->ent->bound, &c);
            if (!(c.flags & k_HIT_IT))
                continue;
        }
        if (c.dist >= 0.0f && c.dist < best) {
            best = c.dist;
            bestEnt = se->ent;
        }
    }
    if (best > len)
        return 0;
    *y = top - (S32)(best * upm);
    // standing on an entity (a near look down from a move, not the long one for falls)
    if (bestEnt && obj && (top - bottom) < (S32)(1.5f * upm))
        RiderStanding(obj, bestEnt);
    return 1;
}

// ----------------------------------------------------------------------------
// Walls and ceilings: a sphere around the body, pushed out
// ----------------------------------------------------------------------------

struct zGoolPush
{
    F32 dx, dz;   // sideways push (meters)
    F32 down;     // push down from a ceiling (meters)
};

// One contact: the sphere's center is dist from the surface, toward hdng (unit, from the
// center to the surface)
static void AddContact(zGoolPush* p, F32 r, F32 dist, const xVec3* hdng)
{
    F32 pen = r - dist, h;

    if (pen <= 0.0f)
        return;
    if (hdng->y > WALL_MAX_NY) { // above: a ceiling
        if (pen > p->down)
            p->down = pen;
        return;
    }
    if (hdng->y < -WALL_MAX_NY)
        return; // below: a floor (zGoolEnvFloorY's)
    h = xsqrt(hdng->x * hdng->x + hdng->z * hdng->z);
    if (h < 0.001f)
        return;
    // away from the surface, keeping the largest push each way
    {
        F32 px = -hdng->x / h * pen, pz = -hdng->z / h * pen;
        if (xabs(px) > xabs(p->dx))
            p->dx = px;
        if (xabs(pz) > xabs(p->dz))
            p->dz = pz;
    }
}

// Pushes against an entity's bounding box (entities that collide by bound)
static void BoxContact(zGoolPush* p, const xSphere* s, const xBox* b)
{
    F32 cx, cy, cz, dx, dy, dz, d2, d;
    xVec3 hdng;

    cx = s->center.x < b->lower.x ? b->lower.x : (s->center.x > b->upper.x ? b->upper.x : s->center.x);
    cy = s->center.y < b->lower.y ? b->lower.y : (s->center.y > b->upper.y ? b->upper.y : s->center.y);
    cz = s->center.z < b->lower.z ? b->lower.z : (s->center.z > b->upper.z ? b->upper.z : s->center.z);
    dx = cx - s->center.x;
    dy = cy - s->center.y;
    dz = cz - s->center.z;
    d2 = dx * dx + dy * dy + dz * dz;
    if (d2 >= s->r * s->r)
        return;
    if (d2 > 1e-8f) {
        d = xsqrt(d2);
        hdng.x = dx / d;
        hdng.y = dy / d;
        hdng.z = dz / d;
        AddContact(p, s->r, d, &hdng);
    } else { // center inside: out through the nearest side
        F32 ex[4] = { s->center.x - b->lower.x, b->upper.x - s->center.x, s->center.z - b->lower.z, b->upper.z - s->center.z };
        S32 k, best = 0;
        for (k = 1; k < 4; k++) {
            if (ex[k] < ex[best])
                best = k;
        }
        hdng.x = best == 0 ? -1.0f : (best == 1 ? 1.0f : 0.0f);
        hdng.y = 0.0f;
        hdng.z = best == 2 ? -1.0f : (best == 3 ? 1.0f : 0.0f);
        AddContact(p, s->r, -ex[best], &hdng);
    }
}

static void Contacts(zGoolPush* p, const xSphere* s)
{
    xCollis colls[3];
    xEnv* env = globals.sceneCur ? globals.sceneCur->env : NULL;
    S32 n, k, i;

    if (gGoolSolidJSP && env && env->geom) {
        for (k = 0; k < 3; k++)
            colls[k].flags = k_HIT_CALC_ALL;
        n = xSphereHitsEnv3(s, env, colls, 3, M_PI_4);
        for (k = 0; k < n; k++) {
            if (colls[k].flags & k_HIT_IT)
                AddContact(p, s->r, colls[k].dist, &colls[k].hdng);
        }
    }
    for (i = 0; i < sEntCount; i++) {
        zGoolSolidEnt* se = &sEnts[i];
        xModelInstance* m;

        if (s->center.x + s->r < se->box.lower.x || s->center.x - s->r > se->box.upper.x
            || s->center.y + s->r < se->box.lower.y || s->center.y - s->r > se->box.upper.y
            || s->center.z + s->r < se->box.lower.z || s->center.z - s->r > se->box.upper.z)
            continue;
        m = CollisionModel(se->ent);
        if (m) {
            for (k = 0; k < 3; k++)
                colls[k].flags = k_HIT_CALC_ALL;
            n = xSphereHitsModel3(s, m, colls, 3, M_PI_4);
            for (k = 0; k < n; k++) {
                if (colls[k].flags & k_HIT_IT)
                    AddContact(p, s->r, colls[k].dist, &colls[k].hdng);
            }
        } else {
            BoxContact(p, s, &se->box);
        }
    }
}

static void zGoolEnvPushOut(gool_object* obj, cVec* trans, cVec* velocity)
{
    F32 upm = zGoolUnitsPerMeterScaled(), r, h, lift;
    F32 m[3];
    S32 pass;

    if (!gCrashNS.inited || (!gGoolSolidJSP && !sEntCount))
        return;
    // the body: as wide as the object's bound, clear of the floor by the step height
    r = (F32)(obj->bound.p2.x - obj->bound.p1.x) * 0.5f / upm;
    h = (F32)(obj->bound.p2.y - obj->bound.p1.y) / upm;
    if (r < 0.05f)
        r = 0.05f;
    if (r > 2.0f)
        r = 2.0f;
    lift = 62500.0f / upm + r; // c1's step-up height (sLandOffset) over the feet
    if (h * 0.5f > lift)
        lift = h * 0.5f;

    for (pass = 0; pass < PUSH_PASSES; pass++) {
        zGoolPush p;
        xSphere s;

        zGoolUnitsToMeters(&trans->x, m);
        s.center.x = m[0];
        s.center.y = m[1] + lift;
        s.center.z = m[2];
        s.r = r;
        p.dx = p.dz = p.down = 0.0f;
        Contacts(&p, &s);
        if (p.dx == 0.0f && p.dz == 0.0f && p.down == 0.0f)
            break;
        trans->x += (S32)(p.dx * upm);
        trans->z += (S32)(p.dz * upm);
        if (p.down > 0.0f) {
            trans->y -= (S32)(p.down * upm);
            if (velocity && velocity->y > 0)
                velocity->y = 0;
            obj->status_a |= 0x80; // hit the ceiling (as cSolid sets it)
        }
    }
}

xEnt* zGoolEnv_FloorEntity(gool_object* obj)
{
    S32 i;

    if (!obj)
        return NULL;
    for (i = 0; i < RIDER_MAX; i++) {
        if (sRiders[i].obj == obj)
            return sStep - sRiders[i].seen <= 1 ? sRiders[i].ent : NULL;
    }
    return NULL;
}

void zGoolEnv_Install()
{
    gGoolHost.stepBegin = zGoolEnvStepBegin;
    gGoolHost.solidFloorY = zGoolEnvFloorY;
    gGoolHost.solidPushOut = zGoolEnvPushOut;
    sEntCount = 0;
    sLoggedCount = -1;
    sLoggedChars = -1;
    cPlatformMemSet(sRiders, 0, sizeof(sRiders));
}
