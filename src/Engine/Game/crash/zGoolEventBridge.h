#ifndef ZGOOLEVENTBRIDGE_H
#define ZGOOLEVENTBRIDGE_H

// Automatic conversion between GOOL events and EvilEngine events.
//
// GOOL -> EvilEngine
//   When a GOOL object that has an EvilEngine proxy (zGoolObject) receives an event, the
//   event is converted and delivered to the proxy as if it had been sent there, so the
//   proxy's links fire. Example: a link "Hit -> Increment counter" on the proxy fires
//   whenever GOOL code hits the object.
//   When GOOL code sends an event to a foreign object (a stand-in for an xBase, e.g. the
//   proxy's creator link or the EvilEngine object that last sent it an event), the event
//   is converted and sent to that xBase with zEntEvent.
//
// EvilEngine -> GOOL
//   When an EvilEngine event reaches a proxy, it is converted and sent to the GOOL object
//   with GoolSendEvent. The sender is the GOOL object of the sending proxy, or a foreign
//   object for any other xBase, so GOOL code can reply through its interrupter link.
//
// Conversion
//   1. A table pairs GOOL events with EvilEngine events (zGoolEventBridge.cpp lists the
//      defaults; zGoolEventRegister adds or overrides pairs at runtime).
//   2. Anything without a pair passes through losslessly: an EvilEngine event e becomes
//      the GOOL event GOOL_EVENT_FROM_EE(e) and back. A GOOL executable's event map has
//      no state for these, so only its event service routine sees them, where new GOOL
//      code can test for them. Unpaired GOOL events have no EvilEngine counterpart and
//      are dropped on the way out (zGoolEventToEE returns eEventUnknown).
//   3. Arguments: the four float parameters of an EvilEngine event become GOOL arguments
//      in 24.8 fixed point (x 256), and GOOL arguments become parameters (/ 256). Each
//      pair says how many arguments the GOOL side expects.

#include "crash/cGool.h"

struct xBase;

#define GOOL_EVENT_EE_FLAG 0x80000000
#define GOOL_EVENT_FROM_EE(e) (GOOL_EVENT_EE_FLAG | ((U32)(e) << 8))
#define GOOL_EVENT_IS_EE(g) (((U32)(g)) & GOOL_EVENT_EE_FLAG)
#define GOOL_EVENT_TO_EE(g) ((((U32)(g)) & ~GOOL_EVENT_EE_FLAG) >> 8)

// zGoolEventPair::dir
#define GOOL_EVENT_DIR_TO_EE   1
#define GOOL_EVENT_DIR_TO_GOOL 2
#define GOOL_EVENT_DIR_BOTH    3

#define GOOL_EVENT_MAX_ARGS 4
#define GOOL_EVENT_MAX_PAIRS 64

struct zGoolEventPair
{
    U32 goolEvent;
    U32 eeEvent; // en_xEventTags
    U8 dir;
    U8 argc;     // arguments the GOOL side takes (EvilEngine -> GOOL)
    U16 pad;
};

// Conversion. Return eEventUnknown (0) / GOOL_EVENT_NONE when there is nothing to send.
U32 zGoolEventToEE(U32 goolEvent);
U32 zGoolEventFromEE(U32 eeEvent, S32* argc);

// Add (or replace) a pair. Later registrations take precedence over the defaults.
S32 zGoolEventRegister(U32 goolEvent, U32 eeEvent, U32 dir, U32 argc);
void zGoolEventResetPairs();
S32 zGoolEventPairCount();
const zGoolEventPair* zGoolEventPairAt(S32 i);

// Arguments
S32 zGoolParamsToArgs(const F32* params, S32 argc, U32* argv);
void zGoolArgsToParams(S32 argc, const U32* argv, F32* params);

// Positions: GOOL 24.8 zone units to meters and back. The Crash level's origin sits at
// gGoolWorldOrigin (meters) in the EvilEngine scene; axes are the same (Y up).
// gGoolWorldScale (set with GOOL_WORLD_SCALE at the top of zGoolEventBridge.cpp) resizes
// all of it: everything converts with zGoolUnitsPerMeterScaled(), never gGoolUnitsPerMeter.
extern F32 gGoolWorldScale;
extern F32 gGoolUnitsPerMeter;
extern F32 gGoolWorldOrigin[3];
F32 zGoolUnitsPerMeterScaled(); // gGoolUnitsPerMeter / gGoolWorldScale
void zGoolUnitsToMeters(const S32* units, F32* meters); // 3 components each
void zGoolMetersToUnits(const F32* meters, S32* units);

// Foreign objects: gool_objects that stand in for EvilEngine bases
#define GOOL_FOREIGN_MAX 32
gool_object* zGoolForeignFor(xBase* base); // a proxy's own GOOL object for zGoolObjects
xBase* zGoolForeignBase(gool_object* obj);
void zGoolForeignSync();                   // copy entity positions into their stand-ins

// Proxies
struct zGoolProxyLink
{
    xBase* proxy;
    gool_object* obj;
    U32 flags;     // GOOL_PROXY_*
    S32 emitting;  // nonzero while an event is crossing between the proxy and its GOOL object
};

#define GOOL_PROXY_ONLY_ACCEPTED 0x1 // only events the GOOL object acted on fire links
#define GOOL_PROXY_INHERIT       0x2 // children/created objects without a proxy use this one

void zGoolEventBridgeInit();  // installs the hooks into gGoolHost
void zGoolEventBridgeReset(); // forget proxies and foreign objects (scene exit)
zGoolProxyLink* zGoolEventBridgeBind(gool_object* obj, xBase* proxy, U32 flags);
void zGoolEventBridgeUnbind(gool_object* obj);
zGoolProxyLink* zGoolEventBridgeFind(gool_object* obj);
zGoolProxyLink* zGoolEventBridgeFindProxy(xBase* proxy);
// The proxy that speaks for obj: its own, or with GOOL_PROXY_INHERIT, its creator's or
// parent's
xBase* zGoolEventBridgeProxyOf(gool_object* obj);

// EvilEngine -> GOOL: convert and send. Returns nonzero if anything was sent.
S32 zGoolEventBridgeSendToGool(xBase* from, gool_object* to, U32 eeEvent, const F32* params);
// GOOL -> EvilEngine: convert and send to an xBase. Returns nonzero if anything was sent.
S32 zGoolEventBridgeSendToEE(gool_object* from, xBase* to, U32 goolEvent, S32 argc, const U32* argv);

// Optional observer, called for every converted event in either direction
typedef void (*zGoolEventObserver)(S32 toEE, U32 goolEvent, U32 eeEvent, xBase* base, gool_object* obj);
void zGoolEventBridgeSetObserver(zGoolEventObserver observer);

#endif
