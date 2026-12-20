// 32-bit freestanding tests for the Crash/GOOL module: layout, math, NS loading (both byte
// orders, LZ pages), GOOL VM, zone spawning, the GOOL <-> EvilEngine event bridge, graphics
// decoding (worlds, models, textures) and level collision (zone octrees).
#include "crash/cGfx.h"
#include "crash/cGool.h"
#include "crash/cSolid.h"
#include "crash/cMath.h"
#include "crash/cNS.h"
#include "crash/cPlatform.h"
#include "crash/zGoolCollide.h"
#include "crash/zGoolEventBridge.h"
#include "xEvent.h"
#include "zEvent.h"

#include LEVEL_HEADER

extern "C" void* memcpy(void*, const void*, unsigned int);
extern "C" void* memset(void*, int, unsigned int);

extern "C" void sys_exit(int);
void rt_puts(const char*);
void rt_hex(U32);
void rt_dec(S32);

static int gFails, gChecks;
#define CHECK(c) do { gChecks++; if (!(c)) { gFails++; rt_puts("FAIL line "); rt_dec(__LINE__); rt_puts(": " #c "\n"); } } while (0)
#define CHECK_EQ(a, b) do { gChecks++; U32 _a = (U32)(a), _b = (U32)(b); if (_a != _b) { gFails++; rt_puts("FAIL line "); rt_dec(__LINE__); rt_puts(": " #a " == " #b " got "); rt_hex(_a); rt_puts(" want "); rt_hex(_b); rt_puts("\n"); } } while (0)

#define OFF(m) ((U32)((U8*)&((gool_object*)0)->m - (U8*)0))
#define REGIDX(m) ((OFF(m) - OFF(self)) / 4)

// ---------------------------------------------------------------- EvilEngine mocks
// Same dispatch as xEvent.cpp's zEntEvent: enable/disable, eventFunc, then the links
static xBase* gBases[16];
static S32 gBaseCount;
static xBase* FindBase(U32 id) { for (S32 i = 0; i < gBaseCount; i++) if (gBases[i]->id == id) return gBases[i]; return NULL; }

void zEntEvent(xBase* from, U32 fromEvent, xBase* to, U32 toEvent, const F32* toParam, xBase* w, U32 wid, ForceEvent force)
{
    if (!to) return;
    if (toEvent == eEventDisable) xBaseDisable(to);
    else if (toEvent == eEventEnable) xBaseEnable(to);
    if (to->eventFunc && (xBaseIsEnabled(to) || force == FE_YES))
        to->eventFunc(from, to, toEvent, toParam, w, wid);
    if (xBaseIsEnabled(to)) {
        for (S32 i = 0; i < to->linkCount; i++) {
            const xLinkAsset* l = &to->link[i];
            if (l->srcEvent != toEvent) continue;
            xBase* dst = FindBase(l->dstAssetID);
            if (dst) zEntEvent(to, toEvent, dst, l->dstEvent, l->param, NULL, 0, FE_NO);
        }
    }
}

struct Recorder : xBase
{
    U32 events[32];
    F32 params[32][4];
    xBase* froms[32];
    S32 count;
};

static void RecorderCB(xBase* from, xBase* to, U32 toEvent, const F32* p, xBase*, U32)
{
    Recorder* r = (Recorder*)to;
    if (r->count < 32) {
        r->events[r->count] = toEvent;
        r->froms[r->count] = from;
        for (S32 i = 0; i < 4; i++) r->params[r->count][i] = p ? p[i] : 0.0f;
        r->count++;
    }
}

static S32 RecorderHas(Recorder* r, U32 e) { for (S32 i = 0; i < r->count; i++) if (r->events[i] == e) return i; return -1; }

// A proxy like zGoolObject: forwards EvilEngine events to its GOOL object
struct Proxy : xBase
{
    zGoolProxyLink* bridge;
    U32 seen[32];
    S32 seenCount;
};

static void ProxyCB(xBase* from, xBase* to, U32 toEvent, const F32* p, xBase*, U32)
{
    Proxy* px = (Proxy*)to;
    if (px->seenCount < 32) px->seen[px->seenCount++] = toEvent;
    if (!px->bridge || px->bridge->emitting) return;
    px->bridge->emitting = 1;
    zGoolEventBridgeSendToGool(from, px->bridge->obj, toEvent, p);
    px->bridge->emitting = 0;
}

static void InitBase(xBase* b, U32 id, xBaseEventCallback cb)
{
    b->id = id; b->baseType = 0; b->linkCount = 0; b->baseFlags = k_XBASE_IS_ENABLED; b->link = NULL; b->eventFunc = cb;
    gBases[gBaseCount++] = b;
}

// ---------------------------------------------------------------- tests
static void TestLayout()
{
    CHECK_EQ(OFF(self), 0x60);          // process starts after handle, bound, entries, state, colors
    CHECK_EQ(REGIDX(trans), 8);
    CHECK_EQ(REGIDX(rot), 11);
    CHECK_EQ(REGIDX(velocity), 17);
    CHECK_EQ(REGIDX(misc_b), 20);
    CHECK_EQ(REGIDX(ang_velocity_x), 20);
    CHECK_EQ(REGIDX(target_rot), 21);
    CHECK_EQ(REGIDX(mode_flags_a), 23);
    CHECK_EQ(REGIDX(status_a), 26);
    CHECK_EQ(REGIDX(sp), 31);
    CHECK_EQ(REGIDX(pc), 32);
    CHECK_EQ(REGIDX(misc_flag), 37);
    CHECK_EQ(REGIDX(anim_seq), 42);
    CHECK_EQ(REGIDX(event), 55);
    CHECK_EQ(OFF(_150), 0x150);         // c1 names this field after its offset
    CHECK_EQ(REGIDX(node), 62);
    CHECK_EQ(REGIDX(memory), 63);
    CHECK_EQ((sizeof(gool_object) - OFF(self)) / 4, GOOL_PROCESS_WORDS);
    CHECK_EQ(sizeof(gool_colors), 48);
    CHECK_EQ(sizeof(gool_state), 16);
    CHECK_EQ(sizeof(cNSPte), 8);
    CHECK_EQ(sizeof(cNSD), 0x520);
    CHECK_EQ((U32)((U8*)&((cZoneHeader*)0)->sky_color - (U8*)0), 195 * 4);
    CHECK_EQ((U32)((U8*)&((cZoneEntity*)0)->path_points - (U8*)0), 20);
    CHECK_EQ((U32)((U8*)&((gool_globals*)0)->game_state - (U8*)0), 17 * 4);
}

static void TestMath()
{
    CHECK_EQ(cMathSin(0), 0);
    CHECK_EQ(cMathSin(0x400), 0x1000);
    CHECK_EQ((S16)cMathSin(0xC00), -0x1000);
    CHECK_EQ(cMathCos(0), 0x1000);
    CHECK_EQ(cMathAtan2(1, 0), 0x400);
    CHECK_EQ(cMathAtan2(0, 1), 0);
    CHECK_EQ(cMathAtan2(5, 5), 0x200);   // c1 read past its table here
    CHECK_EQ(cMathSqrt(0x10000), 0x100);
    CHECK(cMathSqrt(10000) >= 99 && cMathSqrt(10000) <= 100); // c1's table sqrt is approximate
    cVec a = { 0, 0, 0 }, b = { 300 << 8, 0, 400 << 8 };
    CHECK(CRASH_ABS((S32)cMathEucDist(&a, &b) - (500 << 8)) <= 0x100);
    CHECK_EQ(GoolAngDiff(0xF00, 0x100), 0x200);
    CHECK_EQ(GoolSeek(0, 10, 3), 3);
    cMathSrandA(12345);
    U32 r1 = cMathRandA(100);
    cMathSrandA(12345);
    CHECK_EQ(cMathRandA(100), r1);
    CHECK(r1 < 100);
    char buf[16];
    CHECK_EQ(NSStringToEID("TestC"), T_GOOL_EID);
    const char* s = NSEIDToString(T_GOOL_EID, buf);
    CHECK(s[0] == 'T' && s[1] == 'e' && s[4] == 'C' && s[5] == 0);
    CHECK_EQ(NSEIDType(T_GOOL_EID), eCrashEntry_GOOL);
    CHECK_EQ(NSEIDType(T_ZONE_EID), eCrashEntry_ZDAT);
}

// The second pass loads the level as EvilEngine loads Crash assets: every entry and texture
// page copied out of the NSF into its own buffer, as a HIP holds them, readied one by one
// (cNSResolveEntryData) and made a level with cNSInitFromEntries.
static S32 gFromAssets;
static void* gAssets[64];
static S32 gAssetCount;

static U32 RawLE32(const U8* p) { U32 v; memcpy(&v, p, 4); return cLE32(v); }
static U16 RawLE16(const U8* p) { U16 v; memcpy(&v, p, 2); return cLE16(v); }

static void* CopyAsset(const U8* src, U32 size)
{
    U8* p = (U8*)cPlatformAlloc(size, 16);
    memcpy(p, src, size);
    return p;
}

// Copies the entries out of the loaded level's pages, still in file order (no page has been
// used yet), and readies them
static void SplitIntoAssets()
{
    S32 i;
    U32 sizes[64];
    gAssetCount = 0;
    for (i = 0; i < gCrashNS.page_count; i++) {
        const U8* pg = (const U8*)gCrashNS.pages[i];
        CHECK_EQ(gCrashNS.page_state[i], 0);
        if (RawLE16(pg + 2) == 1) {
            sizes[gAssetCount] = CRASH_PAGE_SIZE;
            gAssets[gAssetCount++] = CopyAsset(pg, CRASH_PAGE_SIZE);
            continue;
        }
        U32 count = RawLE32(pg + 8);
        for (U32 e = 0; e < count && gAssetCount < 64; e++) {
            U32 off = RawLE32(pg + 16 + e * 4), end = RawLE32(pg + 16 + (e + 1) * 4);
            sizes[gAssetCount] = end - off;
            gAssets[gAssetCount++] = CopyAsset(pg + off, end - off);
        }
    }
    for (i = 0; i < gAssetCount; i++) {
        S32 type = cNSResolveEntryData(gAssets[i], sizes[i]);
        CHECK(!CRASH_ISERRORCODE(type));
        CHECK_EQ(cNSResolveEntryData(gAssets[i], sizes[i]), type); // once only
    }
    // what isn't an entry, or claims items past its end, is refused
    U8 junk[64];
    memset(junk, 0x55, sizeof(junk));
    CHECK(CRASH_ISERRORCODE(cNSResolveEntryData(junk, sizeof(junk))));
    CHECK(CRASH_ISERRORCODE(cNSResolvedType(junk, NULL)));
}

static S32 LoadLevel()
{
    S32 res = cNSInitFromMemory(kNSD, sizeof(kNSD), kNSF, sizeof(kNSF));
    if (!gFromAssets || CRASH_ISERRORCODE(res))
        return res;
    SplitIntoAssets();
    CHECK(gAssetCount >= 5);
    return cNSInitFromEntries(gAssets, gAssetCount);
}

static void TestLoad()
{
    S32 res = LoadLevel();
    CHECK_EQ(res, CRASH_SUCCESS);
    CHECK_EQ(gCrashNS.page_count, gFromAssets ? 0 : 3);
    CHECK_EQ(gCrashNS.lid, gFromAssets ? 0 : T_LID);
    CHECK_EQ(gCrashNS.from_assets, gFromAssets);
    CHECK_EQ(gCrashNS.ldat->exec_map[T_EXEC_IDX], T_GOOL_EID);
    CHECK_EQ(GoolExecIndex(T_GOOL_EID), T_EXEC_IDX);
    CHECK_EQ(NSCountEntries(eCrashEntry_GOOL), 1);

    cEntry* gool = NSLookupEID(T_GOOL_EID);
    CHECK(!CRASH_ISERRORCODE(gool));
    CHECK_EQ(gool->type, eCrashEntry_GOOL);
    CHECK_EQ(gool->item_count, 6);
    gool_header* h = (gool_header*)CRASH_ITEM(gool, 0);
    CHECK_EQ(h->category, 0x300);
    CHECK_EQ(h->init_sp, 127);
    gool_state* st = (gool_state*)CRASH_ITEM(gool, 4);
    CHECK_EQ(st[1].pc_trans, 0x3FFF);
    CHECK_EQ(((U16*)CRASH_ITEM(gool, 3))[3], 1);
    CHECK_EQ(((U32*)CRASH_ITEM(gool, 2))[2], 0x1400);
    gool_anim* an = (gool_anim*)CRASH_ITEM(gool, 5);
    CHECK_EQ(an->type, 2);
    CHECK_EQ(an->eid, CRASH_EID_NONE);

    cEntry* zone = NSLookupEID(T_ZONE_EID); // in the compressed page
    CHECK(!CRASH_ISERRORCODE(zone));
    CHECK_EQ(zone->type, eCrashEntry_ZDAT);
    cZoneHeader* zh = (cZoneHeader*)CRASH_ITEM(zone, 0);
    CHECK_EQ(zh->paths_idx, 2);
    CHECK_EQ(zh->entity_count, 1);
    CHECK_EQ(zh->flags, 4);
    CHECK_EQ(zh->far_color.b, 9);
    CHECK_EQ(zh->object_colors.light_mat[0], 0x100);
    CHECK_EQ(zh->player_colors.intensity.b, 0x217);
    cZoneRect* rect = (cZoneRect*)CRASH_ITEM(zone, 1);
    CHECK_EQ(rect->y, T_RECT_Y);
    cZoneEntity* ent = (cZoneEntity*)CRASH_ITEM(zone, 2);
    CHECK_EQ(ent->parent_zone, zone);
    CHECK_EQ(ent->group, 3);
    CHECK_EQ(ent->id, T_ENTITY_ID);
    CHECK_EQ(ent->type, T_EXEC_IDX);
    CHECK_EQ(ent->path_points[0].z, T_PT_Z);

    // references are rewritten in place, as on the PS1; but not those in assets, which
    // outlive the level's table
    U32 ref = T_ZONE_EID;
    CHECK(NSLookup(&ref) == zone);
    CHECK_EQ(CRASH_REF_IS_EID(ref), gFromAssets);
    CHECK(NSLookup(&ref) == zone);
    if (gFromAssets) {
        eid_t e = 0;
        CHECK_EQ(cNSResolvedType(zone, &e), eCrashEntry_ZDAT);
        CHECK_EQ(e, T_ZONE_EID);
        CHECK_EQ(NSCountEntries(eCrashEntry_ZDAT), 1);
    }
    U32 bad = NSStringToEID("NopeC");
    CHECK(CRASH_ISERRORCODE(NSLookup(&bad)));
}

static U32 sObserved[64];
static S32 sObservedCount;
static void Observer(S32 toEE, U32 g, U32 e, xBase*, gool_object*)
{
    if (sObservedCount < 64) sObserved[sObservedCount++] = (toEE << 31) | (e << 16) | (g >> 8);
}

static Recorder gCounter, gSender, gTarget;
static U32 sQueryBuf[(sizeof(cZoneQuery) + 3) / 4];
static Proxy gProxyA;
static xLinkAsset gProxyLinks[2];

static void TestVMAndBridge()
{
    cGoolHostSetDefaults(&gGoolHost);
    zGoolEventBridgeReset();
    zGoolEventBridgeInit();
    zGoolEventBridgeSetObserver(Observer);
    GoolInitGlobals();
    CHECK_EQ(GoolInitAllocTable(), CRASH_SUCCESS);
    GoolInitLid();
    CHECK_EQ(gGoolGlobals.cur_lid_ro, gFromAssets ? 0 : T_LID << 8); // an asset level has no level ID
    gBaseCount = 0; // the second pass starts over
    memset(&gCounter, 0, sizeof(gCounter));
    memset(&gSender, 0, sizeof(gSender));
    memset(&gTarget, 0, sizeof(gTarget));
    memset(&gProxyA, 0, sizeof(gProxyA));
    gGoolCurZone = NSLookupEID(T_ZONE_EID);

    // -- create two objects the way zGoolObject does
    gool_object* a = GoolObjectCreate(&gGoolHandles[GOOL_LIST_SPAWNED], T_EXEC_IDX, 0, 0, NULL, 1);
    gool_object* b = GoolObjectCreate(&gGoolHandles[GOOL_LIST_SPAWNED], T_EXEC_IDX, 0, 0, NULL, 1);
    CHECK(!CRASH_ISERRORCODE(a) && !CRASH_ISERRORCODE(b));
    CHECK_EQ(a->handle.type, GOOL_HANDLE_OBJECT);
    CHECK_EQ(a->state, 0);
    CHECK(a->self == a);
    CHECK(a->sp == GOOL_REGS(a) + 127 + 4); // frame (3) + wait tag
    CHECK_EQ(a->colors.light_mat[0], 0x100); // zone object colors
    CHECK(GoolObjectCreate(&gGoolHandles[3], 63, 0, 0, NULL, 1) == (gool_object*)CRASH_ERROR); // empty exec slot

    // -- frames run until the animation wait
    for (S32 i = 0; i < 3; i++) GoolFrame(1);
    CHECK(a->anim_seq != NULL);
    CHECK_EQ(a->anim_seq->type, 2);
    CHECK_EQ(a->state, 0);

    // -- EvilEngine side
    gBaseCount = 0;
    InitBase(&gCounter, 0xC0C0, RecorderCB);
    InitBase(&gSender, 0x5E5E, RecorderCB);
    InitBase(&gTarget, 0x7A7A, RecorderCB);
    InitBase(&gProxyA, 0xAAAA, ProxyCB);
    gProxyLinks[0].srcEvent = eEventHit; gProxyLinks[0].dstEvent = eEventIncrement; gProxyLinks[0].dstAssetID = 0xC0C0;
    gProxyLinks[1].srcEvent = eEventDestroy; gProxyLinks[1].dstEvent = eEventDecrement; gProxyLinks[1].dstAssetID = 0xC0C0;
    gProxyA.linkCount = 2;
    gProxyA.link = gProxyLinks;
    gProxyA.seenCount = 0;
    gProxyA.bridge = zGoolEventBridgeBind(a, &gProxyA, 0);
    CHECK(gProxyA.bridge != NULL);
    CHECK(zGoolEventBridgeProxyOf(a) == &gProxyA);
    CHECK(zGoolEventBridgeProxyOf(b) == NULL);

    // -- conversion tables
    S32 argc;
    CHECK_EQ(zGoolEventToEE(GOOL_EVENT_HIT), eEventHit);
    CHECK_EQ(zGoolEventToEE(GOOL_EVENT_SPIN_HIT), eEventHit);
    CHECK_EQ(zGoolEventFromEE(eEventHit, &argc), GOOL_EVENT_HIT);
    CHECK_EQ(argc, 1);
    CHECK_EQ(zGoolEventFromEE(eEventKill, &argc), GOOL_EVENT_SQUASH);
    CHECK_EQ(zGoolEventToEE(GOOL_EVENT_SQUASH), eEventKilled);
    CHECK_EQ(zGoolEventFromEE(eEventToggle, &argc), GOOL_EVENT_FROM_EE(eEventToggle));
    CHECK_EQ(argc, 4);
    CHECK_EQ(zGoolEventToEE(GOOL_EVENT_FROM_EE(eEventToggle)), eEventToggle);
    CHECK_EQ(zGoolEventToEE(0x2700), eEventUnknown); // no pair, not passthrough
    CHECK_EQ(zGoolEventFromEE(eEventUnknown, &argc), GOOL_EVENT_NONE);
    U32 args[4];
    F32 pin[4] = { 1.5f, -2.0f, 0.0f, 100.25f };
    CHECK_EQ(zGoolParamsToArgs(pin, 4, args), 4);
    CHECK_EQ(args[0], 0x180);
    CHECK_EQ(args[1], (U32)-0x200);
    CHECK_EQ(args[3], 100 * 256 + 64);
    F32 pout[4];
    zGoolArgsToParams(2, args, pout);
    CHECK(pout[0] == 1.5f && pout[1] == -2.0f && pout[2] == 0.0f && pout[3] == 0.0f);

    // runtime pairs override the defaults
    CHECK(zGoolEventRegister(0x2700, eEventSpawned, GOOL_EVENT_DIR_BOTH, 2));
    CHECK_EQ(zGoolEventToEE(0x2700), eEventSpawned);
    CHECK_EQ(zGoolEventFromEE(eEventSpawned, &argc), 0x2700);
    CHECK(zGoolEventRegister(GOOL_EVENT_HIT, eEventPlayerHit, GOOL_EVENT_DIR_TO_EE, 1));
    CHECK_EQ(zGoolEventToEE(GOOL_EVENT_HIT), eEventPlayerHit);
    CHECK_EQ(zGoolEventFromEE(eEventHit, &argc), GOOL_EVENT_HIT); // other direction kept
    zGoolEventResetPairs();
    CHECK_EQ(zGoolEventToEE(GOOL_EVENT_HIT), eEventHit);

    // -- EvilEngine -> GOOL, passthrough: the event service routine handles it
    a->memory[0] = 0;
    zEntEvent(&gSender, 0, &gProxyA, eEventToggle, pin);
    CHECK_EQ(a->memory[0], 0x100);
    CHECK_EQ(a->state, 0);
    CHECK_EQ(gCounter.count, 0); // came from EvilEngine: links didn't fire twice

    // -- EvilEngine -> GOOL, paired: Hit changes state through the event map; the GOOL
    //    object answers its sender (a foreign stand-in) with EAT -> Pickup
    gSender.count = 0;
    zEntEvent(&gSender, 0, &gProxyA, eEventHit, pin);
    CHECK_EQ(a->state, 1);
    CHECK(GOOL_ISFOREIGN(a->interrupter));
    CHECK(zGoolForeignBase(a->interrupter) == &gSender);
    CHECK_EQ(a->event, GOOL_EVENT_HIT);
    CHECK_EQ(gCounter.count, 1); // the proxy's own link "Hit -> Increment counter" (EvilEngine fired it)
    CHECK_EQ(gCounter.events[0], eEventIncrement);
    for (S32 i = 0; i < 2; i++) GoolFrame(1);
    CHECK_EQ(a->memory[1], 0x100); // hit code ran once
    S32 idx = RecorderHas(&gSender, eEventPickup);
    CHECK(idx >= 0);
    if (idx >= 0) {
        CHECK(gSender.params[idx][0] == 2.0f); // GOOL argument 0x200
        CHECK(gSender.froms[idx] == &gProxyA); // sent "from" the proxy
    }

    // -- GOOL -> GOOL with a proxied recipient fires the proxy's links
    gCounter.count = 0;
    gProxyA.seenCount = 0;
    U32 arg = 0;
    GoolSendEvent(b, a, GOOL_EVENT_HIT, 1, &arg);
    CHECK_EQ(gCounter.count, 1);
    CHECK_EQ(gCounter.events[0], eEventIncrement);
    CHECK_EQ(gProxyA.seenCount, 1);         // the proxy saw the converted Hit...
    CHECK_EQ(gProxyA.seen[0], eEventHit);
    CHECK(a->interrupter == b);             // ...but didn't send it back to GOOL a second time
    CHECK_EQ(a->state, 1);

    // -- GOOL -> EvilEngine through a foreign object (e.g. the creator link)
    gool_object* f = zGoolForeignFor(&gTarget);
    CHECK(f && GOOL_ISFOREIGN(f));
    CHECK(zGoolForeignFor(&gTarget) == f);
    CHECK(zGoolForeignFor(&gProxyA) == a);  // a proxy stands for its own object
    a->creator = f;
    U32 fargs[1] = { 0x300 };
    a->misc_flag = 0;
    GoolSendEvent(a, f, GOOL_EVENT_EXPLODE, 1, fargs);
    idx = RecorderHas(&gTarget, eEventExplode);
    CHECK(idx >= 0);
    if (idx >= 0) CHECK(gTarget.params[idx][0] == 3.0f);
    CHECK_EQ(a->misc_flag, 1);               // GOOL sees the event as accepted
    GoolSendEvent(a, f, GOOL_EVENT_FROM_EE(eEventToggle), 0, NULL);
    CHECK(RecorderHas(&gTarget, eEventToggle) >= 0);
    gTarget.count = 0;
    GoolSendEvent(a, f, 0x2700, 0, NULL);    // unpaired GOOL event: dropped
    CHECK_EQ(gTarget.count, 0);

    // -- termination: TERMINATE converts to Destroy on the proxy, then the link is cleared
    gCounter.count = 0;
    GoolObjectTerminate(a, 0);
    CHECK_EQ(a->handle.type, GOOL_HANDLE_FREE);
    CHECK(RecorderHas(&gCounter, eEventDecrement) >= 0);
    CHECK(zGoolEventBridgeFindProxy(&gProxyA)->obj == NULL);
    zEntEvent(&gSender, 0, &gProxyA, eEventHit, pin); // dead object: nothing happens

    // -- observer saw both directions
    S32 sawTo = 0, sawFrom = 0;
    for (S32 i = 0; i < sObservedCount; i++) { if (sObserved[i] >> 31) sawTo = 1; else sawFrom = 1; }
    CHECK(sawTo && sawFrom);

    // -- zone spawning
    GoolSpawnZoneObjects(gGoolCurZone);
    gool_object* z = GoolFindObjectBySpawnId(T_ENTITY_ID << 8);
    CHECK(z != NULL);
    if (z) {
        CHECK_EQ(z->trans.x, ((T_PT_X << 2) + T_RECT_X) << 8);
        CHECK_EQ(z->trans.y, ((T_PT_Y << 2) + T_RECT_Y) << 8);
        CHECK_EQ(z->trans.z, ((T_PT_Z << 2) + T_RECT_Z) << 8);
        CHECK(z->parent == (gool_object*)&gGoolHandles[GOOL_LIST_ENEMIES]); // category 0x300
        CHECK(gGoolSpawns[T_ENTITY_ID] & 1);
        GoolSpawnZoneObjects(gGoolCurZone); // already spawned: no duplicate
        S32 n = 0;
        for (gool_object* c = gGoolHandles[GOOL_LIST_ENEMIES].children; c; c = c->sibling) n++;
        CHECK_EQ(n, 1);
        GoolObjectKill(z, 0);
        CHECK(!(gGoolSpawns[T_ENTITY_ID] & 1));
    }

    // -- the pool runs out cleanly
    S32 made = 0;
    for (S32 i = 0; i < GOOL_OBJECT_COUNT + 4; i++) {
        gool_object* o = GoolObjectCreate(&gGoolHandles[GOOL_LIST_PAUSE], T_EXEC_IDX, 0, 0, NULL, 0);
        if (!CRASH_ISERRORCODE(o)) made++;
    }
    CHECK_EQ(made, GOOL_OBJECT_COUNT - 1); // b is still alive
    for (S32 i = 0; i < 2; i++) GoolFrame(1);
}


// ---------------------------------------------------------------- graphics
struct TriLog
{
    cGfxTri tris[8];
    S32 count;
};

static void LogTri(const cGfxTri* t, void* ctx)
{
    TriLog* l = (TriLog*)ctx;
    if (l->count < 8) l->tris[l->count] = *t;
    l->count++;
}

static S32 gTexSeen;
static const U8* gTexPage;
static U32 gTexCol, gTexRgn;
static void SeeTex(const U8* page, U32 colinfo, U32 rgninfo, void*)
{
    gTexSeen++;
    gTexPage = page;
    gTexCol = colinfo;
    gTexRgn = rgninfo;
}

static S32 Near(F32 a, F32 b) { F32 d = a - b; return d < 0.01f && d > -0.01f; }

static void FreePauseList()
{
    while (gGoolHandles[GOOL_LIST_PAUSE].children)
        GoolObjectKill(gGoolHandles[GOOL_LIST_PAUSE].children, 0);
}

static void TestGfx()
{
    cEntry* zone = NSLookupEID(T_ZONE_EID);
    TriLog log;

    FreePauseList(); // the pool test filled it

    // -- world: positions are trans + vertex * 8, colors per vertex, texinfo per polygon
    log.count = 0;
    CHECK_EQ(cGfxEmitZone(zone, 0, LogTri, &log), 2);
    CHECK_EQ(log.count, 2);
    { // a world's polygons are its static ones (cached as a mesh) and its animated ones
        cZoneHeader* zh = (cZoneHeader*)CRASH_ITEM(zone, 0);
        U32 ref = zh->worlds[0].eid;
        cEntry* w = NSLookup(&ref);
        TriLog l2;
        CHECK(!CRASH_ISERRORCODE(w));
        l2.count = 0;
        S32 st = cGfxEmitWorldPolys(w, 0, CGFX_POLYS_STATIC, LogTri, &l2);
        S32 an = cGfxEmitWorldPolys(w, 0, CGFX_POLYS_ANIMATED, LogTri, &l2);
        CHECK_EQ(st + an, 2);
        CHECK_EQ(cGfxWorldIsBackdrop(w), 0);
        // textures made ahead: the one textured polygon's, as drawn
        gTexSeen = 0;
        CHECK_EQ(cGfxForEachTexture(w, SeeTex, NULL), 1);
        CHECK_EQ(gTexSeen, 1);
        CHECK(gTexPage == (const U8*)NSLookupEID(T_TPAG_EID));
        CHECK_EQ(gTexCol, T_TEX_COL);
        CHECK_EQ(gTexRgn, T_TEX_RGN);
        CHECK_EQ(cGfxForEachTexture(zone, SeeTex, NULL), 0); // not a world or a model
    }
    const cGfxTri* t = &log.tris[0];
    CHECK(Near(t->v[0].x, 100) && Near(t->v[0].y, 200) && Near(t->v[0].z, 300));
    CHECK(Near(t->v[1].x, 100 + 80) && Near(t->v[1].y, 200));
    CHECK(Near(t->v[2].y, 200 - 40) && Near(t->v[2].z, 300 + 300 * 8));
    CHECK_EQ(t->v[1].r, 4); CHECK_EQ(t->v[2].b, 9);
    CHECK(t->page != NULL);
    CHECK_EQ(t->colinfo, T_TEX_COL);
    CHECK_EQ(t->rgninfo, T_TEX_RGN);
    CHECK_EQ(t->blend, CRASH_BLEND_OPAQUE);
    CHECK(Near(t->v[0].u, 0.5f / 8) && Near(t->v[0].v, 0.5f / 8)); // uv_map[6]: (0,0) (7,0) (0,7)
    CHECK(Near(t->v[1].u, 7.5f / 8) && Near(t->v[2].v, 7.5f / 8));
    const cGfxTri* t2 = &log.tris[1];
    CHECK(t2->page == NULL);
    CHECK_EQ(t2->colinfo, T_FLAT_COL);
    CHECK(Near(t2->v[1].z, 300 + 1000 * 8));   // z uses all 13 bits
    CHECK(Near(t2->v[1].y, 200 + 40));
    CHECK(t->page == (const U8*)NSLookupEID(T_TPAG_EID));

    // -- texture region decode: 8x8 4-bit texels through CLUT (16, 2)
    cGfxRegion rg;
    cGfxRegionGet(T_TEX_RGN, &rg);
    CHECK_EQ(rg.x, 8); CHECK_EQ(rg.y, 12); CHECK_EQ(rg.w, 8); CHECK_EQ(rg.h, 8);
    U8 px[8 * 8 * 4];
    cGfxRegionDecode(t->page, T_TEX_COL, T_TEX_RGN, px, 8 * 4);
    CHECK_EQ(px[3], 0);                                            // (0,0): index 0, transparent black
    CHECK_EQ(px[4 + 0], 255); CHECK_EQ(px[4 + 3], 255);            // (1,0): index 1, red
    CHECK_EQ(px[8 + 1], 255); CHECK_EQ(px[8 + 3], 255);            // (2,0): index 2, green, STP (opaque mode)
    CHECK_EQ(px[12 + 2], 255);                                     // (3,0): index 3, blue
    CHECK_EQ(px[(1 * 8 + 1) * 4 + 1], 255);                        // (1,1): index 2
    cGfxRegionDecode(t->page, T_TEX_COL & ~0x60000000u, T_TEX_RGN, px, 8 * 4); // semi_trans 0
    CHECK_EQ(px[8 + 3], 0x7F);                                     // STP texel: half transparent

    // -- model: frame offsets, header scale, flat color
    static U8 animBuf[8];
    gool_anim* anim = (gool_anim*)animBuf;
    anim->type = GOOL_ANIM_TYPE_VTX;
    anim->length = 1;
    anim->eid = T_SVTX_EID;
    gool_object* o = GoolObjectCreate(&gGoolHandles[GOOL_LIST_PAUSE], T_EXEC_IDX, 0, 0, NULL, 0);
    CHECK(!CRASH_ISERRORCODE(o));
    if (CRASH_ISERRORCODE(o)) return;
    o->anim_seq = anim;
    o->anim_frame = 0;
    o->status_b &= ~(GOOL_FLAG_INVISIBLE | GOOL_FLAG_2D);
    o->trans.x = 1000 << 8; o->trans.y = 0; o->trans.z = 0;
    o->rot.x = o->rot.y = o->rot.z = 0;
    o->scale.x = o->scale.y = o->scale.z = 0x1000;
    F32 right[3] = { 1, 0, 0 }, up[3] = { 0, 1, 0 };
    log.count = 0;
    CHECK_EQ(cGfxEmitObject(o, right, up, LogTri, &log), 1);
    t = &log.tris[0];
    CHECK(Near(t->v[0].x, 1000 + 2 * 4) && Near(t->v[0].y, -8 * 4) && Near(t->v[0].z, 0));
    CHECK(Near(t->v[1].x, 1000 + 12 * 4));
    CHECK(Near(t->v[2].y, 12 * 4) && Near(t->v[2].z, 5 * 4 * 2)); // z scale 2.0
    CHECK_EQ(t->v[0].r, 10); CHECK_EQ(t->v[2].b, 30);
    CHECK(t->page == NULL);
    // rotated half a turn about Y: x and z flip around the object
    o->rot.x = 0x800;
    log.count = 0;
    cGfxEmitObject(o, right, up, LogTri, &log);
    CHECK(Near(log.tris[0].v[1].x, 1000 - 12 * 4));
    o->status_b |= GOOL_FLAG_INVISIBLE;
    CHECK_EQ(cGfxEmitObject(o, right, up, LogTri, &log), 0);
    GoolObjectKill(o, 0);
}

// ---------------------------------------------------------------- collision
static S32 CountNode(const cBound*, U32 node, void* ctx)
{
    S32* c = (S32*)ctx;
    c[0]++;
    if (CRASH_NODE_TYPE(node) == CRASH_NODE_TYPE_WALL) c[1]++;
    return 0;
}

static void TestSolid()
{
    cEntry* zone = NSLookupEID(T_ZONE_EID);
    cSolidLevelInit();
    gGoolCurZone = zone;

    // -- zones
    cVec in = { (T_RECT_X + 10) << 8, (T_RECT_Y + 10) << 8, (T_RECT_Z + 10) << 8 };
    cVec out = { (T_RECT_X - 10) << 8, (T_RECT_Y + 10) << 8, (T_RECT_Z + 10) << 8 };
    CHECK(cSolidZoneFind(&in) == zone);
    CHECK(cSolidZoneFind(&out) == NULL);
    CHECK(cSolidZoneFindNeighbor(zone, &in) == zone);

    // -- box queries: the whole zone has 4 solid scenery cells and 1 wall
    cBound all = { { T_RECT_X << 8, T_RECT_Y << 8, T_RECT_Z << 8 },
                   { (T_RECT_X + 1000) << 8, (T_RECT_Y + 1000) << 8, (T_RECT_Z + 1000) << 8 } };
    S32 c[2] = { 0, 0 };
    CHECK_EQ(cSolidForEachNode(&all, CountNode, c), 5);
    CHECK_EQ(c[0], 5); CHECK_EQ(c[1], 1);
    // a box in the -x, -z upper quarter touches nothing solid; one straddling the floor touches one cell
    cBound air = { { (T_RECT_X + 10) << 8, (T_RECT_Y + 600) << 8, (T_RECT_Z + 10) << 8 },
                   { (T_RECT_X + 100) << 8, (T_RECT_Y + 700) << 8, (T_RECT_Z + 100) << 8 } };
    c[0] = c[1] = 0;
    CHECK_EQ(cSolidForEachNode(&air, CountNode, c), 0);
    cBound onFloor = air;
    onFloor.p1.y = (T_RECT_Y + 490) << 8;
    c[0] = c[1] = 0;
    CHECK_EQ(cSolidForEachNode(&onFloor, CountNode, c), 1);

    // -- octree query in c1's result format
    cZoneQuery* q = (cZoneQuery*)&sQueryBuf;
    S32 n = cSolidQueryOctrees(&in, q);
    CHECK(n >= 3);                                  // header + leaves
    CHECK_EQ(q->results[0].value, 0);               // zone header
    CHECK_EQ(((U16*)q->results)[1], 1000);

    // -- a GOOL object falls onto the floor (the top of the lower half: y = rect y + 500)
    GoolInitGlobals();
    gool_object* o = GoolObjectCreate(&gGoolHandles[GOOL_LIST_PAUSE], T_EXEC_IDX, 0, 0, NULL, 0);
    CHECK(!CRASH_ISERRORCODE(o));
    if (CRASH_ISERRORCODE(o)) return;
    o->zone = zone;
    o->trans.x = (T_RECT_X + 250) << 8;
    o->trans.y = (T_RECT_Y + 520) << 8;
    o->trans.z = (T_RECT_Z + 250) << 8;
    o->velocity.x = o->velocity.z = 0;
    o->velocity.y = -0x10000;
    o->bound.p1.x = o->bound.p1.z = -(50 << 8); o->bound.p2.x = o->bound.p2.z = 50 << 8;
    o->bound.p1.y = 0; o->bound.p2.y = 200 << 8;
    o->status_a = 0;
    gGoolObjectBoundCount = 0;
    cSolidReset();
    cVec v = { 0, -(40 << 8), 0 };
    cSolidMoveStopAtSolid(o, &v);
    CHECK_EQ(o->trans.y, ((T_RECT_Y + 500) << 8) + 1);  // c1 stands objects one unit above the floor
    CHECK(o->status_a & 1);                              // on the ground
    CHECK_EQ(o->velocity.y, 0);
    CHECK_EQ(o->trans.x, (T_RECT_X + 250) << 8);
    // walking into the wall cell (+x, upper, -z) stops before it
    cVec w = { 0x400 << 8, 0, 0 };
    S32 before = o->trans.x;
    for (S32 i = 0; i < 4; i++) {
        cVec step = w;
        cSolidMoveStopAtSolid(o, &step);
    }
    CHECK(o->trans.x > before);
    CHECK(o->trans.x < (T_RECT_X + 500) << 8);          // the wall starts at rect x + 500
    GoolObjectKill(o, 0);

    // -- an EvilEngine sphere against the scenery: the floor top is (rect y + 500) units
    F32 upm = gGoolUnitsPerMeter / 256.0f; // units per meter
    xSphere s;
    xCollis colls[6];
    s.center.x = (T_RECT_X + 250) / upm;
    s.center.z = (T_RECT_Z + 250) / upm;
    s.r = 0.25f;
    s.center.y = (T_RECT_Y + 500) / upm + 0.2f; // 5 cm into the floor
    U8 nc = zGoolCollideSphere(&s, NULL, colls, 6);
    CHECK_EQ(nc, 1);
    CHECK(colls[0].flags & k_HIT_IT);
    CHECK(Near(colls[0].norm.y, 1.0f) && Near(colls[0].hdng.y, -1.0f));
    CHECK(Near(colls[0].depen.y, 0.05f));
    CHECK(Near(colls[0].dist, 0.2f));
    CHECK(colls[0].optr == NULL);
    s.center.y += 1.0f; // in the air
    CHECK_EQ(zGoolCollideSphere(&s, NULL, colls, 6), 0);
    // falling fast through the floor in one frame: caught on the way
    s.center.y = (T_RECT_Y + 500) / upm - 0.1f;
    xVec3 motion = { 0.0f, -1.0f, 0.0f };
    nc = zGoolCollideSphere(&s, &motion, colls, 6);
    CHECK(nc >= 1);
    CHECK(nc >= 1 && Near(colls[0].depen.y, 0.35f)); // back up to stand on the top
    // against the wall cell's -x face (wall from rect x + 500, above the floor)
    s.center.x = (T_RECT_X + 500) / upm - 0.2f;
    s.center.y = (T_RECT_Y + 700) / upm;
    s.center.z = (T_RECT_Z + 250) / upm;
    nc = zGoolCollideSphere(&s, NULL, colls, 6);
    CHECK_EQ(nc, 1);
    CHECK(Near(colls[0].norm.x, -1.0f) && Near(colls[0].depen.x, -0.05f));
    CHECK_EQ(colls[0].oid, ZGOOL_COLLIDE_OID + 3);

    // -- swept spheres (the player): moving toward the wall stops a radius short of it
    xVec3 st = { (T_RECT_X + 250) / upm, (T_RECT_Y + 700) / upm, (T_RECT_Z + 250) / upm };
    xVec3 dx = { 1.0f, 0.0f, 0.0f };
    F32 hd = 0.0f;
    xVec3 ct;
    F32 toWall = (T_RECT_X + 500) / upm - st.x; // 250 units = 0.3125 m
    CHECK(zGoolSweepSphere(&st, &dx, 0.1f, 1.0f, &hd, &ct));
    CHECK(Near(hd, toWall - 0.1f + 0.002f)); // touching is 2 mm deep
    CHECK(Near(ct.x, (T_RECT_X + 500) / upm));
    CHECK(!zGoolSweepSphere(&st, &dx, 0.1f, toWall - 0.1f, &hd, &ct)); // touching the wall isn't a hit
    CHECK(!zGoolSweepSphere(&st, &dx, 0.1f, toWall - 0.15f, &hd, &ct)); // stops short of it
    xVec3 back = { -1.0f, 0.0f, 0.0f };
    CHECK(!zGoolSweepSphere(&st, &back, 0.1f, 0.2f, &hd, &ct));        // open air that way
    // falling onto the floor
    xVec3 down = { 0.0f, -1.0f, 0.0f };
    CHECK(zGoolSweepSphere(&st, &down, 0.1f, 2.0f, &hd, &ct));
    CHECK(Near(hd, 200 / upm - 0.1f + 0.002f));
    CHECK(Near(ct.y, (T_RECT_Y + 500) / upm));
    // resting on the floor: sliding along it is free, pushing into it isn't
    xVec3 rest = { st.x - 0.1f, (T_RECT_Y + 500) / upm + 0.1f, st.z };
    xVec3 dz = { 0.0f, 0.0f, 1.0f };
    CHECK(!zGoolSweepSphere(&rest, &dz, 0.1f, 0.2f, &hd, &ct));
    CHECK(!zGoolSweepSphere(&rest, &back, 0.1f, 0.1f, &hd, &ct));
    CHECK(zGoolSweepSphere(&rest, &down, 0.1f, 0.1f, &hd, &ct) && hd == 0.0f);
    // across the seam between two floor cells (z = rect z + 500) without catching on it
    xVec3 seam = { (T_RECT_X + 250) / upm, (T_RECT_Y + 500) / upm + 0.1f, (T_RECT_Z + 480) / upm };
    CHECK(!zGoolSweepSphere(&seam, &dz, 0.1f, 0.1f, &hd, &ct));
    seam.y -= 0.001f; // settled a millimeter into the floor
    CHECK(!zGoolSweepSphere(&seam, &dz, 0.1f, 0.1f, &hd, &ct));

    // -- world scale: twice as big, the same floor contact is twice as deep in meters
    {
        S32 u[3] = { 204800, 0, -409600 };
        F32 m[3];
        gGoolWorldScale = 2.0f;
        zGoolUnitsToMeters(u, m);
        CHECK(Near(m[0], 2.0f) && Near(m[2], -4.0f));
        S32 back[3];
        zGoolMetersToUnits(m, back);
        CHECK(back[0] > 204790 && back[0] < 204810);
        F32 upm2 = upm / 2.0f;
        xSphere s2;
        s2.center.x = (T_RECT_X + 250) / upm2;
        s2.center.z = (T_RECT_Z + 250) / upm2;
        s2.center.y = (T_RECT_Y + 500) / upm2 + 0.4f;
        s2.r = 0.5f;
        nc = zGoolCollideSphere(&s2, NULL, colls, 6);
        CHECK_EQ(nc, 1);
        CHECK(nc == 1 && Near(colls[0].depen.y, 0.1f));
        xVec3 st2 = { (T_RECT_X + 250) / upm2, (T_RECT_Y + 700) / upm2, (T_RECT_Z + 250) / upm2 };
        CHECK(zGoolSweepSphere(&st2, &dx, 0.2f, 2.0f, &hd, &ct));
        CHECK(Near(hd, 2.0f * toWall - 0.2f + 0.002f));
        gGoolWorldScale = 1.0f;
    }

    gGoolCollideEnabled = 0;
    CHECK_EQ(zGoolCollideSphere(&s, NULL, colls, 6), 0);
    CHECK(!zGoolSweepSphere(&st, &dx, 0.1f, 1.0f, &hd, &ct));
    gGoolCollideEnabled = 1;
    cSolidLevelKill();
}

// Crash entities' objects in a scene with no Crash zones: they meet only the host's solid
// geometry, and in one with zones, zones don't own them
#define HOST_FLOOR_Y (300 << 8)
static S32 HostFloor(gool_object*, const cVec* at, S32 top, S32 bottom, S32* y)
{
    if (HOST_FLOOR_Y > top || HOST_FLOOR_Y < bottom)
        return 0;
    *y = HOST_FLOOR_Y;
    return 1;
}
static gool_object* sKept;

static S32 RefuseZone(const cEntry*) { return 0; }
static void NoPush(gool_object*, cVec*, cVec*) {}
// A zone the host made for one object (as a Crash entity's own zone is laid out)
struct HostZone
{
    cEntry entry;
    U8* more[2];
    cZoneHeader header;
    cZoneRect rect;
};
static void MakeHostZone(HostZone* z, U32 flags)
{
    memset(z, 0, sizeof(*z));
    z->entry.magic = CRASH_MAGIC_HOST_ZONE;
    z->entry.eid = CRASH_EID_NONE;
    z->entry.type = eCrashEntry_ZDAT;
    z->entry.item_count = 2;
    z->entry.items[0] = (U8*)&z->header;
    z->more[0] = (U8*)&z->rect;
    z->more[1] = (U8*)(&z->rect + 1);
    z->header.paths_idx = 2;
    z->header.flags = flags;
    z->rect.x = -1000; z->rect.y = 300; z->rect.z = -1000;
    z->rect.w = 2000; z->rect.h = 1000; z->rect.d = 2000;
}
static void HostPathBase(const cZoneEntity*, cVec* origin, S32* scale)
{
    origin->x = 1000; origin->y = 2000; origin->z = 3000;
    *scale = 2;
}
static const cEntry* sOnlyZone;
static S32 OnlyZone(const cEntry* z) { return z == sOnlyZone; }
static S32 KeepIt(gool_object* obj) { return obj == sKept; }

static void TestZoneless()
{
    // the level without its zone
    void* noZone[64];
    S32 n = 0, i;
    for (i = 0; i < gAssetCount; i++) {
        if (cNSResolvedType(gAssets[i], NULL) != eCrashEntry_ZDAT)
            noZone[n++] = gAssets[i];
    }
    CHECK_EQ(n, gAssetCount - 1);
    CHECK_EQ(cNSInitFromEntries(noZone, n), CRASH_SUCCESS);
    CHECK_EQ(NSCountEntries(eCrashEntry_ZDAT), 0);
    CHECK_EQ(GoolExecIndex(T_GOOL_EID), T_EXEC_IDX);
    cSolidLevelInit();
    gGoolCurZone = NULL;
    GoolInitGlobals();
    gool_object* o = GoolObjectCreate(&gGoolHandles[GOOL_LIST_PAUSE], T_EXEC_IDX, 0, 0, NULL, 0);
    CHECK(!CRASH_ISERRORCODE(o));
    if (CRASH_ISERRORCODE(o)) return;
    o->zone = NULL;
    o->bound.p1.x = o->bound.p1.z = -(50 << 8); o->bound.p2.x = o->bound.p2.z = 50 << 8;
    o->bound.p1.y = 0; o->bound.p2.y = 200 << 8;
    gGoolObjectBoundCount = 0;
    cSolidReset();

    // nothing solid: it moves freely
    o->trans.x = 0; o->trans.y = 320 << 8; o->trans.z = 0;
    o->velocity.y = -0x10000;
    cVec v = { 0, -(40 << 8), 0 };
    cSolidMoveStopAtSolid(o, &v);
    CHECK_EQ(o->trans.y, 280 << 8);

    // the host's floor: it lands on it, out of every zone
    gGoolHost.solidFloorY = HostFloor;
    o->trans.y = 320 << 8;
    o->velocity.y = -0x10000;
    o->status_a = 0;
    cVec v2 = { 0, -(40 << 8), 0 };
    cSolidMoveStopAtSolid(o, &v2);
    CHECK_EQ(o->trans.y, HOST_FLOOR_Y + 1);
    CHECK(o->status_a & 1);
    CHECK_EQ(o->velocity.y, 0);
    CHECK(o->zone == NULL);
    // and walks on it
    cVec w = { 30 << 8, 0, 0 };
    cSolidMoveStopAtSolid(o, &w);
    CHECK_EQ(o->trans.x, 30 << 8);
    gGoolHost.solidFloorY = NULL;

    // its own zone (a Crash entity's zone data): the box's bottom catches it...
    static HostZone hz;
    MakeHostZone(&hz, 0);
    gGoolHost.solidPushOut = NoPush; // something solid of the host's: not a free move
    o->zone = &hz.entry;
    o->trans.x = 0; o->trans.y = 320 << 8; o->trans.z = 0;
    o->velocity.y = -0x10000;
    o->status_a = 0;
    cVec v3 = { 0, -(40 << 8), 0 };
    cSolidMoveStopAtSolid(o, &v3);
    CHECK_EQ(o->trans.y, 300 << 8);
    CHECK_EQ(o->velocity.y, 0);
    CHECK(o->zone == &hz.entry);
    // ...or, with its bottom not solid (0x2), lets it fall
    MakeHostZone(&hz, 0x2);
    o->trans.y = 320 << 8;
    o->velocity.y = -0x10000;
    cVec v4 = { 0, -(40 << 8), 0 };
    cSolidMoveStopAtSolid(o, &v4);
    CHECK_EQ(o->trans.y, 280 << 8);
    gGoolHost.solidPushOut = NULL;
    GoolObjectKill(o, 0);

    // with the zone back: an object the host keeps outlives its zone's end, others don't
    CHECK_EQ(cNSInitFromEntries(gAssets, gAssetCount), CRASH_SUCCESS);
    cEntry* zone = NSLookupEID(T_ZONE_EID);
    cSolidLevelInit();
    gGoolCurZone = zone;
    GoolInitGlobals();
    gool_object* kept = GoolObjectCreate(&gGoolHandles[GOOL_LIST_PAUSE], T_EXEC_IDX, 0, 0, NULL, 0);
    gool_object* other = GoolObjectCreate(&gGoolHandles[GOOL_LIST_PAUSE], T_EXEC_IDX, 0, 0, NULL, 0);
    CHECK(!CRASH_ISERRORCODE(kept) && !CRASH_ISERRORCODE(other));
    if (CRASH_ISERRORCODE(kept) || CRASH_ISERRORCODE(other)) return;
    kept->zone = zone;
    other->zone = zone;
    sKept = kept;
    gGoolHost.zoneKeep = KeepIt;
    GoolZoneObjectsTerminate(zone);
    CHECK_EQ(kept->handle.type, GOOL_HANDLE_OBJECT);
    CHECK(other->handle.type != GOOL_HANDLE_OBJECT);
    gGoolHost.zoneKeep = NULL;
    GoolZoneObjectsTerminate(zone);
    CHECK(kept->handle.type != GOOL_HANDLE_OBJECT);

    // Crash environments decide which zones are solid: entities find no nodes in a refused
    // zone, and GOOL objects' octree queries skip it; the zone is still a zone
    cBound all;
    all.p1.x = all.p1.y = all.p1.z = -0x7FFFFFF;
    all.p2.x = all.p2.y = all.p2.z = 0x7FFFFFF;
    S32 nodes[2] = { 0, 0 }, refused[2] = { 0, 0 }, only[2] = { 0, 0 };
    cSolidForEachNode(&all, CountNode, nodes);
    CHECK(nodes[0] > 0);
    gSolidZoneFilter = RefuseZone;
    cSolidForEachNode(&all, CountNode, refused);
    CHECK_EQ(refused[0], 0);
    cVec inside = { (T_RECT_X + 250) << 8, (T_RECT_Y + 250) << 8, (T_RECT_Z + 250) << 8 };
    CHECK(cSolidZoneFind(&inside) == zone);
    U32 qbuf[(sizeof(cZoneQuery) + 3) / 4];
    CHECK_EQ(cSolidQueryOctrees(&inside, (cZoneQuery*)qbuf), 0);
    sOnlyZone = zone;
    gSolidZoneFilter = OnlyZone;
    cSolidForEachNode(&all, CountNode, only);
    CHECK_EQ(only[0], nodes[0]);
    CHECK(cSolidQueryOctrees(&inside, (cZoneQuery*)qbuf) > 0);
    gSolidZoneFilter = NULL;

    // an object with its own zone keeps it inside the level's zones
    {
        static HostZone hz2;
        MakeHostZone(&hz2, 0);
        GoolInitGlobals();
        gool_object* zo = GoolObjectCreate(&gGoolHandles[GOOL_LIST_PAUSE], T_EXEC_IDX, 0, 0, NULL, 0);
        CHECK(!CRASH_ISERRORCODE(zo));
        if (!CRASH_ISERRORCODE(zo)) {
            gGoolCurZone = zone;
            zo->zone = &hz2.entry;
            zo->trans = inside;
            zo->velocity.x = zo->velocity.y = zo->velocity.z = 0;
            zo->bound.p1.x = zo->bound.p1.z = -(50 << 8); zo->bound.p2.x = zo->bound.p2.z = 50 << 8;
            zo->bound.p1.y = 0; zo->bound.p2.y = 200 << 8;
            cVec step = { 10 << 8, 0, 0 };
            cSolidMoveStopAtSolid(zo, &step);
            CHECK(zo->zone == &hz2.entry);
            GoolObjectKill(zo, 0);
        }
    }

    // an entity with no parent zone (a Crash entity's): its path is around the host's origin
    {
        U32 buf[(sizeof(cZoneEntity) + 3 * sizeof(cZoneEntityPathPoint) + 3) / 4];
        memset(buf, 0, sizeof(buf));
        cZoneEntity* en = (cZoneEntity*)buf;
        en->path_length = 3;
        en->path_points[0].x = 0;  en->path_points[0].y = 0;  en->path_points[0].z = 0;
        en->path_points[1].x = 10; en->path_points[1].y = 0;  en->path_points[1].z = 0;
        en->path_points[2].x = 10; en->path_points[2].y = 0;  en->path_points[2].z = 20;
        GoolInitGlobals();
        gool_object* po = GoolObjectCreate(&gGoolHandles[GOOL_LIST_PAUSE], T_EXEC_IDX, 0, 0, NULL, 0);
        CHECK(!CRASH_ISERRORCODE(po));
        if (!CRASH_ISERRORCODE(po)) {
            po->entity = en;
            po->path_length = 3 << 8;
            po->status_b &= ~GOOL_FLAG_ORIENT_ON_PATH;
            gGoolHost.entityPathBase = HostPathBase;
            cVec at;
            GoolObjectOrientOnPath(po, 0, &at);
            CHECK_EQ(at.x, 1000 << 8);
            CHECK_EQ(at.y, 2000 << 8);
            CHECK_EQ(at.z, 3000 << 8);
            GoolObjectOrientOnPath(po, 0x180, &at); // half way from point 1 to point 2
            CHECK_EQ(at.x, (1000 + (10 << 2)) << 8);
            CHECK_EQ(at.z, (3000 + (10 << 2)) << 8);
            gGoolHost.entityPathBase = NULL;
            GoolObjectKill(po, 0);
        }
    }
    cSolidLevelKill();
    gGoolCurZone = NULL;
}

// EvilEngine entities against GOOL objects as drawn this frame (zGoolCollide_UpdateBounds): a
// moving object pushes a sphere in its path ahead of it, and players' attacks hit as Crash's spin
static void TestEntitiesAgainstObjects()
{
    CHECK_EQ(cNSInitFromEntries(gAssets, gAssetCount), CRASH_SUCCESS);
    cSolidLevelInit();
    gGoolCurZone = NULL;
    GoolInitGlobals();
    CHECK_EQ(GoolInitAllocTable(), CRASH_SUCCESS);
    cGoolHostSetDefaults(&gGoolHost);
    zGoolEventBridgeReset();
    zGoolEventBridgeInit();
    gBaseCount = 0;
    gool_object* o = GoolObjectCreate(&gGoolHandles[GOOL_LIST_PAUSE], T_EXEC_IDX, 0, 0, NULL, 0);
    CHECK(!CRASH_ISERRORCODE(o));
    if (CRASH_ISERRORCODE(o)) return;
    o->zone = NULL;
    o->anim_seq = NULL; // a plain box: bound + position
    o->status_a &= ~(GOOL_FLAG_LBOUND_INVALID | GOOL_FLAG_DYING);
    o->status_b |= GOOL_FLAG_COLLIDABLE | GOOL_FLAG_SOLID_SIDES;
    o->bound.p1.x = o->bound.p1.z = -(100 << 8); o->bound.p2.x = o->bound.p2.z = 100 << 8; // +-0.125 m
    o->bound.p1.y = 0; o->bound.p2.y = 200 << 8;                                           // 0.25 m tall
    o->trans.x = o->trans.y = o->trans.z = 0;
    gGoolObjectBoundCount = 0; // c1's own list is empty: only the per-frame one can find it
    zGoolCollide_Reset();
    zGoolCollide_UpdateBounds();

    xCollis colls[6];
    xSphere s;
    s.r = 0.1f;
    s.center.x = 0.175f; s.center.y = 0.125f; s.center.z = 0.0f;
    U8 nc = zGoolCollideSphere(&s, NULL, colls, 6); // 5 cm into its +x side
    CHECK_EQ(nc, 1);
    CHECK(nc == 1 && Near(colls[0].depen.x, 0.05f));

    // it moves 0.2 m toward +x in one frame, past the sphere's center: the sphere goes out ahead of
    // it, not back through it (the nearest face is now the back one)
    o->trans.x = 0.2f * zGoolUnitsPerMeterScaled();
    zGoolCollide_UpdateBounds();
    nc = zGoolCollideSphere(&s, NULL, colls, 6);
    CHECK_EQ(nc, 1);
    CHECK(nc == 1 && Near(colls[0].depen.x, 0.25f) && colls[0].depen.z == 0.0f);
    // beside its path it only brushes the sphere
    xSphere side = s;
    side.center.x = 0.2f; side.center.z = 0.2f;
    nc = zGoolCollideSphere(&side, NULL, colls, 6);
    CHECK_EQ(nc, 1);
    CHECK(nc == 1 && Near(colls[0].depen.z, 0.025f) && Near(colls[0].depen.x, 0.0f));
    // standing still again: as any box
    zGoolCollide_UpdateBounds();
    nc = zGoolCollideSphere(&s, NULL, colls, 6);
    CHECK(nc == 1 && Near(colls[0].depen.x, -0.2f)); // center inside, nearest face the back one

    // -- a player's attack: SPIN_HIT once a swing, which the object's proxy sees as Hit
    static Proxy px;
    static Recorder att;
    memset(&px, 0, sizeof(px));
    memset(&att, 0, sizeof(att));
    InitBase(&px, 0xB0B0, ProxyCB);
    InitBase(&att, 0xA77A, RecorderCB);
    px.bridge = zGoolEventBridgeBind(o, &px, 0);
    zGoolAttackReset();
    static int combat, attack, other;
    xVec3 a = { 0.6f, 0.125f, 0.0f }, b = { 0.4f, 0.125f, 0.0f }, far1 = { 2.0f, 0.125f, 0.0f }, far2 = { 2.2f, 0.125f, 0.0f };
    zGoolAttackSweep(&att, &combat, &attack, 0.1f, &far1, &far2, 0.1f); // misses
    CHECK_EQ(px.seenCount, 0);
    zGoolAttackSweep(&att, &combat, &attack, 0.2f, &a, &b, 0.1f);       // reaches the +x face (0.325 m)
    CHECK_EQ(px.seenCount, 1);
    CHECK(px.seenCount == 1 && px.seen[0] == eEventHit);
    CHECK(GOOL_ISFOREIGN(o->interrupter) && zGoolForeignBase(o->interrupter) == &att); // from the attacker
    zGoolAttackSweep(&att, &combat, &attack, 0.3f, &a, &b, 0.1f);       // the same swing: once
    CHECK_EQ(px.seenCount, 1);
    zGoolAttackSweep(&att, &combat, &other, 0.05f, &a, &b, 0.1f);       // another attack hits again
    CHECK_EQ(px.seenCount, 2);
    zGoolAttackSweep(&att, &combat, &other, 0.01f, &a, &b, 0.1f);       // and a new swing of it
    CHECK_EQ(px.seenCount, 3);
    gGoolPlayerSpinAttack = 0;
    zGoolAttackSweep(&att, &combat, &attack, 0.0f, &a, &b, 0.1f);
    CHECK_EQ(px.seenCount, 3);
    gGoolPlayerSpinAttack = 1;

    zGoolEventBridgeUnbind(o);
    GoolObjectTerminate(o, 0);
    zGoolCollide_Reset();
    zGoolAttackReset();
    cSolidLevelKill();
}

extern "C" void _start()
{
    rt_puts(LEVEL_NAME "\n");
    // Crash geometry and collision ship at twice the size (GOOL_WORLD_SCALE); the tests' meter
    // figures are worked out at 1.0, and the scale itself is tested in TestSolid
    CHECK(gGoolWorldScale == 2.0f);
    F32 shipped = gGoolWorldScale;
    gGoolWorldScale = 1.0f;
    TestLayout();
    TestMath();
    TestLoad();
    TestVMAndBridge();
    TestGfx();
    TestSolid();
    rt_puts("again, from assets\n");
    gFromAssets = 1;
    TestLoad();
    TestVMAndBridge();
    TestGfx();
    TestSolid();
    TestZoneless();
    TestEntitiesAgainstObjects();
    gGoolWorldScale = shipped;
    rt_puts("checks: "); rt_dec(gChecks); rt_puts(", failures: "); rt_dec(gFails); rt_puts("\n");
    sys_exit(gFails ? 1 : 0);
}
