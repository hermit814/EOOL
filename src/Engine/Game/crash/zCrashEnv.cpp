#include "xCommon.h"
#include "crash/zCrashEnv.h"

#include "crash/cGfx.h"
#include "crash/cNS.h"
#include "crash/cPlatform.h"
#include "crash/cSolid.h"
#include "crash/zCrashAssets.h"
#include "crash/zGoolLog.h"
#include "crash/zGoolRender.h"
#include "xstransvc.h"
#include "zBase.h"
#include "zEvent.h"
#include "zJSPExtraData.h"
#include "xCam.h"
#include "zCam.h"
#include "zGlobals.h"
#include "crash/zGoolEventBridge.h"

#include <rwcore.h>

#define CRASH_ENV_MAX 32

static zCrashEnv* sEnvs[CRASH_ENV_MAX];
static S32 sEnvCount;

// The zones that are solid (every zone an enabled environment lists, unless an event made it
// not solid; loaded or not), as a set, so cSolid's check of a zone costs a hash lookup
#define SOLID_SET_SIZE 4096 // a power of two; holds up to 3/4 of it
static const cEntry* sSolidSet[SOLID_SET_SIZE];
static S32 sSolidCount;
static S32 sSolidFullWarned;

static U32 SolidHash(const cEntry* zone)
{
    return (((U32)zone >> 2) * 0x9E3779B1u) >> 20; // 12 bits
}

static void SolidAdd(const cEntry* zone)
{
    U32 h = SolidHash(zone);
    S32 i;

    for (i = 0; i < SOLID_SET_SIZE; i++) {
        const cEntry** slot = &sSolidSet[(h + i) & (SOLID_SET_SIZE - 1)];
        if (*slot == zone)
            return;
        if (!*slot) {
            if (sSolidCount >= SOLID_SET_SIZE * 3 / 4) {
                if (!sSolidFullWarned)
                    zGoolLog("over %d solid Crash zones; the rest aren't solid", sSolidCount);
                sSolidFullWarned = 1;
                return;
            }
            *slot = zone;
            sSolidCount++;
            return;
        }
    }
}

static void RebuildSolid()
{
    S32 e, z;

    cPlatformMemSet(sSolidSet, 0, sizeof(sSolidSet));
    sSolidCount = 0;
    for (e = 0; e < sEnvCount; e++) {
        zCrashEnv* env = sEnvs[e];
        if (!xBaseIsEnabled(env))
            continue;
        for (z = 0; z < env->zoneCount; z++) {
            const zCrashEnvZone* zone = &env->zones[z];
            if (zone->zdat && zone->solid)
                SolidAdd(zone->zdat);
        }
    }
}

// ----------------------------------------------------------------------------
// What's solid: the solid zones of enabled environments (cSolid's gSolidZoneFilter)
// ----------------------------------------------------------------------------

static S32 zCrashEnvZoneSolid(const cEntry* zone)
{
    U32 h = SolidHash(zone);
    S32 i;

    for (i = 0; i < SOLID_SET_SIZE; i++) {
        const cEntry* slot = sSolidSet[(h + i) & (SOLID_SET_SIZE - 1)];
        if (slot == zone)
            return 1;
        if (!slot)
            return 0;
    }
    return 0;
}

// ----------------------------------------------------------------------------
// zCrashEnv
// ----------------------------------------------------------------------------

// The asset ID of a loaded WGEO asset's data
static U32 WgeoAssetID(const cEntry* wgeo)
{
    S32 count = xSTAssetCountByType('WGEO'), i;

    for (i = 0; i < count; i++) {
        U32 size = 0;
        PKRAssetTOCInfo info;
        if (xSTFindAssetByType('WGEO', i, &size) == (void*)wgeo && xSTGetAssetInfoByType('WGEO', i, &info))
            return info.aid;
    }
    return 0;
}

// The worlds a zone's header lists, found by EID among the loaded WGEO assets
static void FindWorlds(zCrashEnvZone* z, U32 envID, S32 index)
{
    const cZoneHeader* header = (const cZoneHeader*)CRASH_ITEM(z->zdat, 0);
    S32 i, n = (S32)header->world_count;
    char name[16];

    z->worldCount = 0;
    if (n > CENV_ZONE_WORLDS)
        n = CENV_ZONE_WORLDS;
    for (i = 0; i < n; i++) {
        U32 ref = header->worlds[i].eid; // a copy: lookups leave the zone's own reference be
        cEntry* wgeo = NSLookup(&ref);
        if (CRASH_ISERRORCODE(wgeo) || wgeo->type != eCrashEntry_WGEO) {
            eid_t eid = CRASH_REF_IS_EID(header->worlds[i].eid) ? header->worlds[i].eid : 0;
            zGoolLog("Crash environment 0x%08X, zone %d (%s): its world %s isn't a loaded WGEO asset", envID, index,
                     xSTAssetNameOrID(z->zdatID), eid ? NSEIDToString(eid, name) : "?");
            continue;
        }
        z->worlds[z->worldCount] = wgeo;
        z->worldIDs[z->worldCount] = WgeoAssetID(wgeo);
        z->worldCount++;
    }
}

void zCrashEnv_Init(void* ent, void* asset)
{
    ((zCrashEnv*)ent)->Init((zCrashEnvAsset*)asset);
}

void zCrashEnv::Init(zCrashEnvAsset* a)
{
    const U32* ids = (const U32*)(a + 1);
    S32 i, found = 0, worlds = 0;

    xBaseInit(this, a);
    baseType = eBaseTypeCrashEnvironment; // whatever the asset says
    asset = a;
    eventFunc = EventCB;
    zoneCount = (S32)a->zoneCount;
    if (zoneCount < 0 || zoneCount > 4096) {
        zGoolLog("Crash environment 0x%08X: zone count %d is wrong (byte-swapped asset?)", id, zoneCount);
        zoneCount = 0;
    }
    link = linkCount ? (xLinkAsset*)(ids + zoneCount) : NULL;
    zones = NULL;

    zCrashAssets_LoadLevel(); // the zones, their worlds and the worlds' texture pages, by EID
    if (zoneCount) {
        zones = (zCrashEnvZone*)cPlatformAlloc(zoneCount * sizeof(zCrashEnvZone), 4);
        if (!zones) {
            zGoolLog("Crash environment 0x%08X: out of memory for %d zones", id, zoneCount);
            zoneCount = 0;
        }
    }
    for (i = 0; i < zoneCount; i++) {
        zCrashEnvZone* z = &zones[i];
        cPlatformMemSet(z, 0, sizeof(*z));
        z->zdatID = ids[i];
        z->zdat = zCrashAssets_Entry(z->zdatID, eCrashEntry_ZDAT);
        if (!z->zdat) {
            zGoolLog("Crash environment 0x%08X, zone %d: 0x%08X (%s) isn't a loaded ZDAT asset", id, i, z->zdatID,
                     xSTAssetNameOrID(z->zdatID));
            continue;
        }
        if (z->zdat->item_count < 2)
            zGoolLog("Crash environment 0x%08X, zone %d (%s) has no octree; nothing in it is solid", id, i,
                     xSTAssetNameOrID(z->zdatID));
        FindWorlds(z, id, i);
        z->visibility = (a->flags & CENV_FLAG_START_HIDDEN) ? 0 : 1;
        z->solid = (a->flags & CENV_FLAG_START_NOT_SOLID) ? 0 : 1;
        found++;
        worlds += z->worldCount;
    }

    // the first zone (and its neighbors) is loaded to start with
    current = -1;
    for (i = 0; i < zoneCount && current < 0; i++) {
        if (zones[i].zdat)
            current = i;
    }

    if (sEnvCount < CRASH_ENV_MAX) {
        sEnvs[sEnvCount++] = this;
        gSolidZoneFilter = zCrashEnvZoneSolid; // from now on, only the zones environments load
    } else {
        zGoolLog("too many Crash environments (max %d)", CRASH_ENV_MAX);
    }
    Activate(current);
    RebuildSolid();

    // every world's mesh, made now: no zone makes the game wait for its worlds when it loads
    {
        S32 w, tris = 0;
        for (i = 0; i < zoneCount; i++) {
            for (w = 0; w < zones[i].worldCount; w++)
                tris += zGoolRender_PrepareWorld(zones[i].worlds[w]);
        }
        zGoolLog("Crash environment 0x%08X: %d of %d zones found, %d worlds (%d triangles made ready); starts in zone %d (%s)",
                 id, found, zoneCount, worlds, tris, current, current >= 0 ? xSTAssetNameOrID(zones[current].zdatID) : "none");
    }
}

// Loads zone current and its neighbors (the ones this environment lists), unloads the rest
void zCrashEnv::Activate(S32 cur)
{
    S32 i, n;

    current = cur;
    for (i = 0; i < zoneCount; i++)
        zones[i].active = 0;
    if (cur >= 0 && cur < zoneCount && zones[cur].zdat) {
        const cZoneHeader* header = (const cZoneHeader*)CRASH_ITEM(zones[cur].zdat, 0);
        zones[cur].active = 1;
        for (n = 0; n < (S32)header->neighbor_count && n < 8; n++) {
            U32 ref = header->neighbors[n];
            cEntry* neighbor = NSLookup(&ref);
            if (CRASH_ISERRORCODE(neighbor))
                continue;
            for (i = 0; i < zoneCount; i++) {
                if (zones[i].zdat == neighbor)
                    zones[i].active = 1;
            }
        }
    }
}

// Follows a position from zone to zone: the current zone, then its neighbors, then (for a
// jump) every zone it lists
void zCrashEnv::Track(const cVec* at)
{
    S32 i, n;

    if (current >= 0 && zones[current].zdat && cSolidPointInZone(zones[current].zdat, at))
        return;
    if (current >= 0 && zones[current].zdat) {
        const cZoneHeader* header = (const cZoneHeader*)CRASH_ITEM(zones[current].zdat, 0);
        for (n = 0; n < (S32)header->neighbor_count && n < 8; n++) {
            U32 ref = header->neighbors[n];
            cEntry* neighbor = NSLookup(&ref);
            if (CRASH_ISERRORCODE(neighbor) || !cSolidPointInZone(neighbor, at))
                continue;
            for (i = 0; i < zoneCount; i++) {
                if (zones[i].zdat == neighbor) {
                    Activate(i);
                    return;
                }
            }
        }
    }
    for (i = 0; i < zoneCount; i++) {
        if (i != current && zones[i].zdat && cSolidPointInZone(zones[i].zdat, at)) {
            Activate(i);
            return;
        }
    }
    // between zones (or outside them all): the zones stay as they are
}

// JSP Extra Data ties groups to a zone's visibility by its ZDAT asset, or a WGEO asset it lists
static void ShowGroups(const zCrashEnvZone* z, S32 show)
{
    S32 i;

    if (z->zdatID)
        zJSPExtraData::ShowAssociatedGroup(z->zdatID, show);
    for (i = 0; i < z->worldCount; i++) {
        if (z->worldIDs[i])
            zJSPExtraData::ShowAssociatedGroup(z->worldIDs[i], show);
    }
}

static void SetVisibility(zCrashEnvZone* z, S32 v)
{
    if ((z->visibility > 0) != (v > 0)) // as iEnv does for JSPs
        ShowGroups(z, v > 0);
    z->visibility = v;
}

// Visibility and solidity as the asset starts them
void zCrashEnv::ResetState(S32 visibility, S32 solidity)
{
    S32 i;

    for (i = 0; i < zoneCount; i++) {
        zCrashEnvZone* z = &zones[i];
        if (!z->zdat)
            continue;
        if (visibility)
            SetVisibility(z, (asset->flags & CENV_FLAG_START_HIDDEN) ? 0 : 1);
        if (solidity)
            z->solid = (asset->flags & CENV_FLAG_START_NOT_SOLID) ? 0 : 1;
    }
    RebuildSolid();
}

// Whether the widget (a ZDAT asset, or a WGEO asset) picks this zone
static S32 Picks(const zCrashEnvZone* z, const void* widget, U32 widgetID)
{
    S32 i;

    if (!z->zdat)
        return 0;
    if ((widget && widget == (const void*)z->zdat) || (widgetID && widgetID == z->zdatID))
        return 1;
    for (i = 0; i < z->worldCount; i++) {
        if ((widget && widget == (const void*)z->worlds[i]) || (widgetID && widgetID == z->worldIDs[i]))
            return 1;
    }
    return 0;
}

S32 zCrashEnv::Apply(U32 event, const void* widget, U32 widgetID, S32 anyZone)
{
    S32 i, done = 0;

    switch (event) {
    case eEventOn:
    case eEventOff:
    case eEventVisible:
    case eEventInvisible:
    case eEventJSPVisibilityIncrement:
    case eEventJSPVisibilityDecrement:
    case eEventCollisionOn:
    case eEventCollisionOff:
    case eEventCollision_Visible_On:
    case eEventCollision_Visible_Off:
    case eEventCollisionReset:
        break;
    default:
        return 0;
    }

    for (i = 0; i < zoneCount; i++) {
        zCrashEnvZone* z = &zones[i];
        if (!z->zdat || (!anyZone && !Picks(z, widget, widgetID)))
            continue;
        done = 1;
        switch (event) {
        case eEventOn:
        case eEventVisible:
            SetVisibility(z, 1);
            break;
        case eEventOff:
        case eEventInvisible:
            SetVisibility(z, 0);
            break;
        case eEventJSPVisibilityIncrement:
            SetVisibility(z, z->visibility + 1);
            break;
        case eEventJSPVisibilityDecrement:
            SetVisibility(z, z->visibility - 1);
            break;
        case eEventCollisionOn:
            z->solid = 1;
            break;
        case eEventCollisionOff:
            z->solid = 0;
            break;
        case eEventCollision_Visible_On:
            z->solid = 1;
            SetVisibility(z, 1);
            break;
        case eEventCollision_Visible_Off:
            z->solid = 0;
            SetVisibility(z, 0);
            break;
        case eEventCollisionReset:
            z->solid = (asset->flags & CENV_FLAG_START_NOT_SOLID) ? 0 : 1;
            break;
        }
    }
    if (done)
        RebuildSolid();
    return done;
}

void zCrashEnv::EventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase* toParamWidget, U32 toParamWidgetID)
{
    zCrashEnv* self = (zCrashEnv*)to;
    S32 picked;

    switch (toEvent) {
    case eEventReset:
    case eEventSceneBegin:
        self->ResetState(1, 1);
        return;
    }
    // a widget that's one of its ZDAT assets, or a WGEO asset one lists, picks those zones;
    // anything else, all of them
    picked = (toParamWidget || toParamWidgetID) && self->Apply(toEvent, toParamWidget, toParamWidgetID, 0);
    if (!picked)
        self->Apply(toEvent, NULL, 0, 1);
}

// ----------------------------------------------------------------------------
// The scene
// ----------------------------------------------------------------------------

S32 zCrashEnv_Count()
{
    return sEnvCount;
}

// Where the players are: their midpoint (what the camera keeps in view), else the camera
static S32 PlayersAt(cVec* at)
{
    const xVec3* mid = &globals.cameraPlayersMidpoint;
    RwCamera* cam;
    RwMatrix* m;

    if (mid->x != 0.0f || mid->y != 0.0f || mid->z != 0.0f) {
        zGoolMetersToUnits(&mid->x, &at->x);
        return 1;
    }
    cam = globals.screen ? globals.screen->icam : NULL;
    if (!cam || !RwCameraGetFrame(cam))
        return 0;
    m = RwFrameGetLTM(RwCameraGetFrame(cam));
    if (!m)
        return 0;
    zGoolMetersToUnits(&m->pos.x, &at->x);
    return 1;
}

void zCrashEnv_Update()
{
    S32 e, enabled = 0;
    cVec at;
    static S32 sWasEnabled[CRASH_ENV_MAX];

    if (!sEnvCount || !PlayersAt(&at))
        return;
    for (e = 0; e < sEnvCount; e++) {
        S32 now = xBaseIsEnabled(sEnvs[e]) ? 1 : 0;
        sEnvs[e]->Track(&at);
        if (now != sWasEnabled[e])
            enabled = 1;
        sWasEnabled[e] = now;
    }
    if (enabled) // Enable/Disable changed what's solid
        RebuildSolid();
}

void zCrashEnv_EmitWorlds(U32 animCounter, zCrashEnvTriFunc func, void* context)
{
    S32 e, z, w;

    for (e = 0; e < sEnvCount; e++) {
        zCrashEnv* env = sEnvs[e];
        if (!xBaseIsEnabled(env))
            continue;
        for (z = 0; z < env->zoneCount; z++) {
            const zCrashEnvZone* zone = &env->zones[z];
            if (!zone->zdat || !zone->active || zone->visibility <= 0)
                continue;
            for (w = 0; w < zone->worldCount; w++)
                cGfxEmitWorld(zone->worlds[w], animCounter, func, context);
        }
    }
}

void zCrashEnv_ForEachWorld(zCrashEnvWorldFunc func, void* context)
{
    S32 e, z, w;

    for (e = 0; e < sEnvCount; e++) {
        zCrashEnv* env = sEnvs[e];
        if (!xBaseIsEnabled(env))
            continue;
        for (z = 0; z < env->zoneCount; z++) {
            const zCrashEnvZone* zone = &env->zones[z];
            if (!zone->zdat || !zone->active || zone->visibility <= 0)
                continue;
            for (w = 0; w < zone->worldCount; w++)
                func(zone->worlds[w], context);
        }
    }
}

S32 zCrashEnv_EnvEvent(U32 event, const void* widget, U32 widgetID)
{
    S32 e, done = 0;

    if (!widget && !widgetID)
        return 0;
    for (e = 0; e < sEnvCount; e++) {
        if (sEnvs[e]->Apply(event, widget, widgetID, 0))
            done = 1;
    }
    return done;
}

void zCrashEnv_SceneExit()
{
    S32 i;

    for (i = 0; i < CRASH_ENV_MAX; i++)
        sEnvs[i] = NULL;
    sEnvCount = 0;
    cPlatformMemSet(sSolidSet, 0, sizeof(sSolidSet));
    sSolidCount = 0;
    sSolidFullWarned = 0;
    if (gSolidZoneFilter == zCrashEnvZoneSolid)
        gSolidZoneFilter = NULL;
}
