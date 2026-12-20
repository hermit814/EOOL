#include "crash/zGoolEventBridge.h"

#include "crash/cPlatform.h"
#include "xBase.h"
#include "xEvent.h"
#include "zEvent.h"

// ============================================================================
// Crash world scale: EDIT THIS to resize everything Crash in the scene.
//
// Multiplies the size of the level geometry, GOOL objects (models and sprites) and the
// collision of both (with EvilEngine entities and between GOOL objects and the level, which
// scale together), around the Crash level's origin (gGoolWorldOrigin). 1.0 is Crash's own
// size; 2.0 twice as big, 0.5 half. Speeds and distances inside GOOL scale with it, so
// objects behave the same, just bigger or smaller. It can also be changed at run time.
// ============================================================================
#define GOOL_WORLD_SCALE 2.0f

F32 gGoolWorldScale = GOOL_WORLD_SCALE;

F32 gGoolUnitsPerMeter = 204800.0f; // at scale 1.0: a 400 unit (0x19000) Crash box is half a meter
F32 gGoolWorldOrigin[3];

F32 zGoolUnitsPerMeterScaled()
{
    F32 scale = gGoolWorldScale > 0.0f ? gGoolWorldScale : 1.0f;
    return gGoolUnitsPerMeter / scale;
}

void zGoolUnitsToMeters(const S32* units, F32* meters)
{
    F32 scale = 1.0f / zGoolUnitsPerMeterScaled();
    meters[0] = units[0] * scale + gGoolWorldOrigin[0];
    meters[1] = units[1] * scale + gGoolWorldOrigin[1];
    meters[2] = units[2] * scale + gGoolWorldOrigin[2];
}

void zGoolMetersToUnits(const F32* meters, S32* units)
{
    F32 upm = zGoolUnitsPerMeterScaled();
    units[0] = (S32)((meters[0] - gGoolWorldOrigin[0]) * upm);
    units[1] = (S32)((meters[1] - gGoolWorldOrigin[1]) * upm);
    units[2] = (S32)((meters[2] - gGoolWorldOrigin[2]) * upm);
}

// ----------------------------------------------------------------------------
// Event pairs
// ----------------------------------------------------------------------------

// The default pairing. Where several GOOL events share a meaning in EvilEngine they all
// convert to it, and only the first is used the other way (dir says which way each pair
// works). Events that aren't listed pass through as GOOL_EVENT_FROM_EE.
static const zGoolEventPair sDefaultPairs[] = {
    // GOOL event                  EvilEngine event         direction               args, pad
    { GOOL_EVENT_HIT,              eEventHit,               GOOL_EVENT_DIR_BOTH,    1, 0 },
    { GOOL_EVENT_SPIN_HIT,         eEventHit,               GOOL_EVENT_DIR_TO_EE,   1, 0 },
    { GOOL_EVENT_JUMPED_ON,        eEventPress,             GOOL_EVENT_DIR_BOTH,    1, 0 },
    { GOOL_EVENT_STOMP,            eEventPress,             GOOL_EVENT_DIR_TO_EE,   1, 0 },
    { GOOL_EVENT_TRIGGERED,        eEventOn,                GOOL_EVENT_DIR_BOTH,    1, 0 },
    { GOOL_EVENT_FALL_KILL,        eEventFallToDeath,       GOOL_EVENT_DIR_BOTH,    1, 0 },
    { GOOL_EVENT_HIT_INVINCIBLE,   eEventHitFiltered,       GOOL_EVENT_DIR_BOTH,    1, 0 },
    { GOOL_EVENT_STATUS,           eEventEvaluate,          GOOL_EVENT_DIR_BOTH,    1, 0 },
    { GOOL_EVENT_COMBO,            eEventIncrement,         GOOL_EVENT_DIR_TO_EE,   1, 0 },
    { GOOL_EVENT_RESPAWN,          eEventSpawn,             GOOL_EVENT_DIR_BOTH,    0, 0 },
    { GOOL_EVENT_EAT,              eEventPickup,            GOOL_EVENT_DIR_BOTH,    1, 0 },
    { GOOL_EVENT_BOUNCE,           eEventBounce,            GOOL_EVENT_DIR_BOTH,    1, 0 },
    { GOOL_EVENT_WARP,             eEventTeleportPlayer,    GOOL_EVENT_DIR_BOTH,    1, 0 },
    { GOOL_EVENT_SQUASH,           eEventKilled,            GOOL_EVENT_DIR_TO_EE,   1, 0 },
    { GOOL_EVENT_SQUASH,           eEventKill,              GOOL_EVENT_DIR_TO_GOOL, 1, 0 },
    { GOOL_EVENT_TERMINATE,        eEventDestroy,           GOOL_EVENT_DIR_TO_EE,   0, 0 },
    { GOOL_EVENT_FLING,            eEventThrown,            GOOL_EVENT_DIR_BOTH,    1, 0 },
    { GOOL_EVENT_EXPLODE,          eEventExplode,           GOOL_EVENT_DIR_BOTH,    1, 0 },
    { GOOL_EVENT_PLAYER_DAMAGE,    eEventDamagePlayer,      GOOL_EVENT_DIR_BOTH,    1, 0 },
    { GOOL_EVENT_BURN,             eEventDamagePlayer,      GOOL_EVENT_DIR_TO_EE,   1, 0 },
    { GOOL_EVENT_DROWN,            eEventDamagePlayer,      GOOL_EVENT_DIR_TO_EE,   1, 0 },
    { GOOL_EVENT_SHOCK,            eEventDamagePlayer,      GOOL_EVENT_DIR_TO_EE,   1, 0 },
    { GOOL_EVENT_BOULDER_SQUASH,   eEventDamagePlayer,      GOOL_EVENT_DIR_TO_EE,   1, 0 },
    { GOOL_EVENT_LEVEL_END,        eEventSceneEnd,          GOOL_EVENT_DIR_TO_EE,   0, 0 },
};

#define DEFAULT_PAIR_COUNT ((S32)(sizeof(sDefaultPairs) / sizeof(sDefaultPairs[0])))

static zGoolEventPair sPairs[GOOL_EVENT_MAX_PAIRS];
static S32 sPairCount = -1; // -1: not set up yet
static zGoolEventObserver sObserver;

static void zGoolEventEnsurePairs()
{
    if (sPairCount < 0)
        zGoolEventResetPairs();
}

void zGoolEventResetPairs()
{
    S32 i;
    for (i = 0; i < DEFAULT_PAIR_COUNT && i < GOOL_EVENT_MAX_PAIRS; i++)
        sPairs[i] = sDefaultPairs[i];
    sPairCount = i;
}

S32 zGoolEventPairCount()
{
    zGoolEventEnsurePairs();
    return sPairCount;
}

const zGoolEventPair* zGoolEventPairAt(S32 i)
{
    zGoolEventEnsurePairs();
    return i >= 0 && i < sPairCount ? &sPairs[i] : NULL;
}

S32 zGoolEventRegister(U32 goolEvent, U32 eeEvent, U32 dir, U32 argc)
{
    S32 i;

    zGoolEventEnsurePairs();
    if (eeEvent == eEventUnknown || eeEvent >= eEventCount || !(dir & GOOL_EVENT_DIR_BOTH))
        return 0;
    if (argc > GOOL_EVENT_MAX_ARGS)
        argc = GOOL_EVENT_MAX_ARGS;

    // drop the directions this pair takes over from existing pairs
    for (i = 0; i < sPairCount; i++) {
        zGoolEventPair* p = &sPairs[i];
        if ((dir & GOOL_EVENT_DIR_TO_EE) && p->goolEvent == goolEvent)
            p->dir &= ~GOOL_EVENT_DIR_TO_EE;
        if ((dir & GOOL_EVENT_DIR_TO_GOOL) && p->eeEvent == eeEvent)
            p->dir &= ~GOOL_EVENT_DIR_TO_GOOL;
    }
    // reuse an emptied slot, or append
    for (i = 0; i < sPairCount; i++) {
        if (!sPairs[i].dir)
            break;
    }
    if (i == sPairCount) {
        if (sPairCount >= GOOL_EVENT_MAX_PAIRS)
            return 0;
        sPairCount++;
    }
    sPairs[i].goolEvent = goolEvent;
    sPairs[i].eeEvent = eeEvent;
    sPairs[i].dir = (U8)dir;
    sPairs[i].argc = (U8)argc;
    sPairs[i].pad = 0;
    return 1;
}

U32 zGoolEventToEE(U32 goolEvent)
{
    S32 i;

    if (GOOL_EVENT_IS_EE(goolEvent)) {
        U32 ee = GOOL_EVENT_TO_EE(goolEvent);
        return ee < eEventCount ? ee : (U32)eEventUnknown;
    }
    zGoolEventEnsurePairs();
    for (i = 0; i < sPairCount; i++) {
        if ((sPairs[i].dir & GOOL_EVENT_DIR_TO_EE) && sPairs[i].goolEvent == goolEvent)
            return sPairs[i].eeEvent;
    }
    return eEventUnknown;
}

U32 zGoolEventFromEE(U32 eeEvent, S32* argc)
{
    S32 i;

    if (argc)
        *argc = GOOL_EVENT_MAX_ARGS;
    if (eeEvent == eEventUnknown || eeEvent >= eEventCount)
        return GOOL_EVENT_NONE;
    zGoolEventEnsurePairs();
    for (i = 0; i < sPairCount; i++) {
        if ((sPairs[i].dir & GOOL_EVENT_DIR_TO_GOOL) && sPairs[i].eeEvent == eeEvent) {
            if (argc)
                *argc = sPairs[i].argc;
            return sPairs[i].goolEvent;
        }
    }
    return GOOL_EVENT_FROM_EE(eeEvent);
}

S32 zGoolParamsToArgs(const F32* params, S32 argc, U32* argv)
{
    S32 i;

    if (argc > GOOL_EVENT_MAX_ARGS)
        argc = GOOL_EVENT_MAX_ARGS;
    for (i = 0; i < argc; i++) {
        F32 v = params ? params[i] * 256.0f : 0.0f;
        argv[i] = (U32)(S32)(v < 0.0f ? v - 0.5f : v + 0.5f);
    }
    return argc;
}

void zGoolArgsToParams(S32 argc, const U32* argv, F32* params)
{
    S32 i;

    for (i = 0; i < GOOL_EVENT_MAX_ARGS; i++)
        params[i] = i < argc && argv ? (F32)(S32)argv[i] * (1.0f / 256.0f) : 0.0f;
}

void zGoolEventBridgeSetObserver(zGoolEventObserver observer)
{
    sObserver = observer;
}

// ----------------------------------------------------------------------------
// Proxies and foreign objects
// ----------------------------------------------------------------------------

#define GOOL_PROXY_MAX 64

static zGoolProxyLink sProxies[GOOL_PROXY_MAX];
static S32 sProxyCount;

struct zGoolForeign
{
    xBase* base;
    gool_object* obj;
};

static zGoolForeign sForeign[GOOL_FOREIGN_MAX];
static gool_object* sForeignObjects;
static S32 sForeignCount;

// Supplied by zGoolObject: the position of an entity in meters
S32 (*gGoolBaseGetPosition)(xBase* base, F32* pos);

zGoolProxyLink* zGoolEventBridgeFind(gool_object* obj)
{
    S32 i;

    if (!obj)
        return NULL;
    for (i = 0; i < sProxyCount; i++) {
        if (sProxies[i].obj == obj)
            return &sProxies[i];
    }
    return NULL;
}

zGoolProxyLink* zGoolEventBridgeFindProxy(xBase* proxy)
{
    S32 i;

    if (!proxy)
        return NULL;
    for (i = 0; i < sProxyCount; i++) {
        if (sProxies[i].proxy == proxy)
            return &sProxies[i];
    }
    return NULL;
}

zGoolProxyLink* zGoolEventBridgeBind(gool_object* obj, xBase* proxy, U32 flags)
{
    zGoolProxyLink* link = zGoolEventBridgeFindProxy(proxy);

    if (!link) {
        if (sProxyCount >= GOOL_PROXY_MAX)
            return NULL;
        link = &sProxies[sProxyCount++];
    }
    link->proxy = proxy;
    link->obj = obj;
    link->flags = flags;
    link->emitting = 0;
    return link;
}

void zGoolEventBridgeUnbind(gool_object* obj)
{
    S32 i;

    for (i = 0; i < sProxyCount; i++) {
        if (sProxies[i].obj == obj) {
            sProxies[i].obj = NULL;
            sProxies[i].emitting = 0;
        }
    }
}

xBase* zGoolEventBridgeProxyOf(gool_object* obj)
{
    zGoolProxyLink* link;
    S32 depth;

    if (!obj)
        return NULL;
    link = zGoolEventBridgeFind(obj);
    if (link)
        return link->proxy;
    // inherited: the nearest creator or parent whose proxy allows it
    for (depth = 0; depth < 8 && obj; depth++) {
        gool_object* up = obj->creator ? obj->creator : obj->parent;
        if (!up || up->handle.type != GOOL_HANDLE_OBJECT)
            break;
        link = zGoolEventBridgeFind(up);
        if (link)
            return (link->flags & GOOL_PROXY_INHERIT) ? link->proxy : NULL;
        obj = up;
    }
    return NULL;
}

static void zGoolForeignUpdate(zGoolForeign* f)
{
    F32 pos[3];

    if (gGoolBaseGetPosition && gGoolBaseGetPosition(f->base, pos)) {
        zGoolMetersToUnits(pos, &f->obj->trans.x);
    }
}

gool_object* zGoolForeignFor(xBase* base)
{
    zGoolProxyLink* link;
    zGoolForeign* f;
    S32 i;

    if (!base)
        return NULL;
    link = zGoolEventBridgeFindProxy(base);
    if (link)
        return link->obj; // a proxy is represented by its own GOOL object
    for (i = 0; i < sForeignCount; i++) {
        if (sForeign[i].base == base)
            return sForeign[i].obj;
    }
    if (!sForeignObjects) {
        sForeignObjects = (gool_object*)cPlatformAlloc(sizeof(gool_object) * GOOL_FOREIGN_MAX, 8);
        if (!sForeignObjects)
            return NULL;
    }
    if (sForeignCount >= GOOL_FOREIGN_MAX)
        return NULL;

    f = &sForeign[sForeignCount];
    f->base = base;
    f->obj = &sForeignObjects[sForeignCount];
    sForeignCount++;

    cPlatformMemSet(f->obj, 0, sizeof(gool_object));
    f->obj->handle.type = GOOL_HANDLE_FOREIGN;
    f->obj->self = f->obj;
    f->obj->scale.x = 0x1000;
    f->obj->scale.y = 0x1000;
    f->obj->scale.z = 0x1000;
    f->obj->bound.p1.x = f->obj->bound.p1.y = f->obj->bound.p1.z = -0x6400;
    f->obj->bound.p2.x = f->obj->bound.p2.y = f->obj->bound.p2.z = 0x6400;
    f->obj->pid_flags = base->id; // lets GOOL code tell stand-ins apart
    f->obj->sp = GOOL_REGS(f->obj) + 127;
    f->obj->fp = f->obj->sp;
    zGoolForeignUpdate(f);
    return f->obj;
}

xBase* zGoolForeignBase(gool_object* obj)
{
    S32 i;

    if (!obj || !GOOL_ISFOREIGN(obj))
        return NULL;
    for (i = 0; i < sForeignCount; i++) {
        if (sForeign[i].obj == obj)
            return sForeign[i].base;
    }
    return NULL;
}

void zGoolForeignSync()
{
    S32 i;
    for (i = 0; i < sForeignCount; i++)
        zGoolForeignUpdate(&sForeign[i]);
}

// The xBase that an event from obj comes from
static xBase* zGoolEventSenderBase(gool_object* obj)
{
    if (!obj)
        return NULL;
    if (GOOL_ISFOREIGN(obj))
        return zGoolForeignBase(obj);
    return zGoolEventBridgeProxyOf(obj);
}

// ----------------------------------------------------------------------------
// Delivery
// ----------------------------------------------------------------------------

S32 zGoolEventBridgeSendToGool(xBase* from, gool_object* to, U32 eeEvent, const F32* params)
{
    U32 argv[GOOL_EVENT_MAX_ARGS];
    gool_object* sender;
    U32 goolEvent;
    S32 argc;

    if (!GoolObjectIsAlive(to))
        return 0;
    goolEvent = zGoolEventFromEE(eeEvent, &argc);
    if (goolEvent == GOOL_EVENT_NONE)
        return 0;
    argc = zGoolParamsToArgs(params, argc, argv);
    sender = from ? zGoolForeignFor(from) : NULL;
    if (sender == to)
        sender = NULL;
    if (sObserver)
        sObserver(0, goolEvent, eeEvent, from, to);
    GoolSendEvent(sender, to, goolEvent, argc, argv);
    return 1;
}

S32 zGoolEventBridgeSendToEE(gool_object* from, xBase* to, U32 goolEvent, S32 argc, const U32* argv)
{
    F32 params[GOOL_EVENT_MAX_ARGS];
    U32 eeEvent;

    if (!to)
        return 0;
    eeEvent = zGoolEventToEE(goolEvent);
    if (eeEvent == eEventUnknown)
        return 0;
    zGoolArgsToParams(argc, argv, params);
    if (sObserver)
        sObserver(1, goolEvent, eeEvent, to, from);
    zEntEvent(zGoolEventSenderBase(from), 0, to, eeEvent, params);
    return 1;
}

// gGoolHost.eventFilter: events for foreign objects go to their xBase
static S32 zGoolBridgeEventFilter(gool_object* sender, gool_object* recipient, U32 event, S32 argc, U32* argv)
{
    xBase* base;

    if (!GOOL_ISFOREIGN(recipient))
        return 0;
    base = zGoolForeignBase(recipient);
    if (base) {
        zGoolEventBridgeSendToEE(sender, base, event, argc, argv);
        if (sender)
            sender->misc_flag = 1;
    }
    return 1;
}

// gGoolHost.eventDelivered: a proxied object received an event, fire the proxy's links
static void zGoolBridgeEventDelivered(gool_object* sender, gool_object* recipient, U32 event, S32 argc, U32* argv, S32 accepted)
{
    F32 params[GOOL_EVENT_MAX_ARGS];
    zGoolProxyLink* link = zGoolEventBridgeFind(recipient);
    U32 eeEvent;

    if (!link || !link->proxy || link->emitting)
        return; // not proxied, or the event came from the proxy (its links fired already)
    if ((link->flags & GOOL_PROXY_ONLY_ACCEPTED) && !accepted)
        return;
    eeEvent = zGoolEventToEE(event);
    if (eeEvent == eEventUnknown)
        return;
    zGoolArgsToParams(argc, argv, params);
    if (sObserver)
        sObserver(1, event, eeEvent, link->proxy, recipient);
    link->emitting = 1;
    zEntEvent(zGoolEventSenderBase(sender), 0, link->proxy, eeEvent, params);
    link = zGoolEventBridgeFindProxy(link->proxy); // the table may not have moved, but be safe
    if (link)
        link->emitting = 0;
}

static void (*sPrevObjectKilled)(gool_object* obj);

static void zGoolBridgeObjectKilled(gool_object* obj)
{
    zGoolProxyLink* link = zGoolEventBridgeFind(obj);
    S32 i;

    // unhook stand-ins that pointed at the dead object
    for (i = 0; i < sForeignCount; i++) {
        if (sForeign[i].obj->interrupter == obj)
            sForeign[i].obj->interrupter = NULL;
    }
    if (link)
        link->obj = NULL;
    if (sPrevObjectKilled)
        sPrevObjectKilled(obj);
}

void zGoolEventBridgeInit()
{
    zGoolEventEnsurePairs();
    gGoolHost.eventFilter = zGoolBridgeEventFilter;
    gGoolHost.eventDelivered = zGoolBridgeEventDelivered;
    if (gGoolHost.objectKilled != zGoolBridgeObjectKilled) {
        sPrevObjectKilled = gGoolHost.objectKilled;
        gGoolHost.objectKilled = zGoolBridgeObjectKilled;
    }
}

void zGoolEventBridgeReset()
{
    cPlatformMemSet(sProxies, 0, sizeof(sProxies));
    cPlatformMemSet(sForeign, 0, sizeof(sForeign));
    sProxyCount = 0;
    sForeignCount = 0;
    sForeignObjects = NULL; // scene memory, released with the scene
}
