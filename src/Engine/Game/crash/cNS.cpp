#include "crash/cNS.h"

#include "crash/cPlatform.h"

// Ported from c1 ns.c (NSEIDToString, NSStringToEID, NSEIDType, NSPageDecompress,
// NSPageTranslateOffsets, NSPageUpdateEntries, NSProbe, NSLookup, NSOpen, NSClose) and
// c1 level.c (ZdatOnLoad, MdatOnLoad). Paging, texture VRAM and audio SPU management
// are replaced by keeping every entry resident: in EvilEngine each entry is a HIP/HOP asset
// (cNSInitFromEntries); cNSInitFromMemory still reads whole NSD/NSF images (the tests).

cNSState gCrashNS;

static const char sAlphaMap[64] = {
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9',
    'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j',
    'k', 'l', 'm', 'n', 'o', 'p', 'q', 'r', 's', 't',
    'u', 'v', 'w', 'x', 'y', 'z', 'A', 'B', 'C', 'D',
    'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N',
    'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X',
    'Y', 'Z', '_', '!'
};

// ----------------------------------------------------------------------------
// Names
// ----------------------------------------------------------------------------

static char* cNSAppendHex(char* out, U32 value, S32 minDigits)
{
    char tmp[9];
    S32 n = 0;

    do {
        U32 d = value & 0xF;
        tmp[n++] = (char)(d < 10 ? '0' + d : 'A' + d - 10);
        value >>= 4;
    } while (value && n < 8);

    while (n < minDigits && n < 8)
        tmp[n++] = '0';
    while (n)
        *out++ = tmp[--n];
    return out;
}

const char* NSEIDToString(eid_t eid, char* buf)
{
    S32 i;

    if (eid & 1) {
        buf[5] = '\0';
        eid >>= 1;
        for (i = 4; i >= 0; i--) {
            buf[i] = sAlphaMap[eid & 0x3F];
            eid >>= 6;
        }
    } else {
        char* p = buf;
        *p++ = '[';
        p = cNSAppendHex(p, eid, 1);
        *p++ = ']';
        *p = '\0';
    }
    return buf;
}

eid_t NSStringToEID(const char* str)
{
    eid_t eid = 0;
    S32 i, c;

    for (c = 0; c < 5; c++) {
        eid <<= 6;
        for (i = 0; i < 64; i++) {
            if (sAlphaMap[i] == str[c])
                break;
        }
        if (i == 64)
            continue;
        eid |= i;
    }
    return (eid << 1) | 1;
}

S32 NSEIDType(eid_t eid)
{
    char buf[16];

    switch (NSEIDToString(eid, buf)[4]) {
    case 'V': return eCrashEntry_SVTX;
    case 'G': return eCrashEntry_TGEO;
    case 'W': return eCrashEntry_WGEO;
    case 'S': return eCrashEntry_SLST;
    case 'T': return eCrashEntry_TPAG;
    case 'L': return eCrashEntry_LDAT;
    case 'Z': return eCrashEntry_ZDAT;
    case 'C': return eCrashEntry_GOOL;
    case 'A': return eCrashEntry_ADIO;
    case 'M': return eCrashEntry_MIDI;
    case 'N': return eCrashEntry_INST;
    case 'D': return eCrashEntry_IMAG;
    case 'I': return eCrashEntry_LINK;
    case 'P': return eCrashEntry_MDAT;
    case 'U': return eCrashEntry_IPAL;
    case 'B': return eCrashEntry_PBAK;
    case 'X': return eCrashEntry_CVTX;
    default: return eCrashEntry_None;
    }
}

// ----------------------------------------------------------------------------
// Byte order. Everything in an NSD/NSF is little-endian. These run once per page, before
// the page's offsets become pointers.
// ----------------------------------------------------------------------------

// Read a file-order (little-endian) value. Done as a host load plus cLE32/cLE16 rather than
// byte by byte, which is the same on the GameCube and lets a little-endian test build that
// forces CRASH_HOST_BIG_ENDIAN check the swapping with byte-swapped test data.
static U32 cNSReadLE32(const U8* p)
{
    U32 v;
    cPlatformMemCopy(&v, p, 4);
    return cLE32(v);
}

static U16 cNSReadLE16(const U8* p)
{
    U16 v;
    cPlatformMemCopy(&v, p, 2);
    return cLE16(v);
}

#if CRASH_HOST_BIG_ENDIAN
static void cNSSwap32Run(void* data, U32 count)
{
    U32* p = (U32*)data;
    for (U32 i = 0; i < count; i++)
        p[i] = cSwap32(p[i]);
}

static void cNSSwap16Run(void* data, U32 count)
{
    U16* p = (U16*)data;
    for (U32 i = 0; i < count; i++)
        p[i] = cSwap16(p[i]);
}
#else
static void cNSSwap32Run(void*, U32) {}
static void cNSSwap16Run(void*, U32) {}
#endif

// Item i of an entry whose offsets are still relative (file order already swapped)
#define RAW_ITEM(en, i) ((U8*)(en) + (en)->item_offsets[(i)])
#define RAW_ITEM_SIZE(en, i) ((en)->item_offsets[(i) + 1] - (en)->item_offsets[(i)])

static void cNSSwapGoolAnims(U8* data, U32 size)
{
    // gool_anim records follow each other. Each starts with u8 type, u8, u8 length, u8.
    U8* p = data;
    U8* end = data + size;

    while (p + 4 <= end) {
        U32 type = p[0];
        U32 length = p[2];
        U32 recSize;

        switch (type) {
        case 1: // vertex animation: eid
            recSize = 8;
            if (p + recSize > end) return;
            cNSSwap32Run(p + 4, 1);
            break;
        case 2: // sprite: tpage, length texinfo2 (2 words each)
            recSize = 8 + length * 8;
            if (p + recSize > end) return;
            cNSSwap32Run(p + 4, 1 + length * 2);
            break;
        case 3: // font: tpage, 63 glyphs (texinfo2, u16 w, u16 h), backdrop frag
            recSize = 8 + 63 * 12 + 16;
            if (p + recSize > end) return;
            cNSSwap32Run(p + 4, 1);
            for (U32 g = 0; g < 63; g++) {
                U8* glyph = p + 8 + g * 12;
                cNSSwap32Run(glyph, 2);
                cNSSwap16Run(glyph + 8, 2);
            }
            cNSSwap32Run(p + 8 + 63 * 12, 2);
            cNSSwap16Run(p + 8 + 63 * 12 + 8, 4);
            break;
        case 4: { // text: u32, glyphs_offset, then length strings
            U8* s = p + 12;
            if (s > end) return;
            cNSSwap32Run(p + 4, 2);
            for (U32 i = 0; i < length && s < end; i++) {
                while (s < end && *s) s++;
                s++;
            }
            recSize = (U32)(s - p);
            recSize = (recSize + 3) & ~3;
            break;
        }
        case 5: { // fragments: tpage, frag_count, length * frag_count frags (texinfo2, 4 x s16)
            if (p + 12 > end) return;
            U32 fragCount = cLE32(*(U32*)(p + 8));
            recSize = 12 + length * fragCount * 16;
            if (p + recSize > end) return;
            cNSSwap32Run(p + 4, 2);
            for (U32 f = 0; f < length * fragCount; f++) {
                U8* frag = p + 12 + f * 16;
                cNSSwap32Run(frag, 2);
                cNSSwap16Run(frag + 8, 4);
            }
            break;
        }
        default:
            return; // unknown record: stop, leave the rest in file order
        }
        p += recSize;
    }
}

static void cNSSwapZoneHeader(U8* item, U32 size)
{
    // world_count .. unknown_g: 195 words; then 3 rgb8 + pad; then 2 x 24 halfwords
    const U32 words = (U32)((U8*)&((cZoneHeader*)0)->sky_color - (U8*)0) / 4;
    const U32 colorOffset = (U32)((U8*)&((cZoneHeader*)0)->object_colors - (U8*)0);

    if (size >= words * 4)
        cNSSwap32Run(item, words);
    if (size >= colorOffset + 96)
        cNSSwap16Run(item + colorOffset, 48);
}

static void cNSSwapEntity(U8* item, U32 size)
{
    if (size < 20) return;
    cNSSwap32Run(item, 1);           // parent_zone
    cNSSwap16Run(item + 4, 7);       // spawn_flags, group, id, path_length, init flags/rot
    cNSSwap16Run(item + 20, (size - 20) / 2); // path points
}

static void cNSSwapEntryItems(cEntry* en)
{
    S32 i;

    switch (en->type) {
    case eCrashEntry_GOOL:
        for (i = 0; i < en->item_count; i++) {
            U8* item = RAW_ITEM(en, i);
            U32 size = RAW_ITEM_SIZE(en, i);
            switch (i) {
            case 0: // header
            case 1: // code
            case 2: // data (constants, EIDs)
                cNSSwap32Run(item, size / 4);
                break;
            case 3: // event/subtype -> state maps
                cNSSwap16Run(item, size / 2);
                break;
            case 4: // states: flags, status_c, extern_idx, pc_event, pc_trans, pc_code
                for (U32 s = 0; s + 16 <= size; s += 16) {
                    cNSSwap32Run(item + s, 2);
                    cNSSwap16Run(item + s + 8, 4);
                }
                break;
            case 5: // animations
                cNSSwapGoolAnims(item, size);
                break;
            }
        }
        break;
    case eCrashEntry_ZDAT: {
        U8* header;
        U32 pathsIdx, pathCount, entityCount;

        if (en->item_count < 1) break;
        header = RAW_ITEM(en, 0);
        cNSSwapZoneHeader(header, RAW_ITEM_SIZE(en, 0));
        if (en->item_count >= 2) { // zone rect + octree
            U8* rect = RAW_ITEM(en, 1);
            U32 size = RAW_ITEM_SIZE(en, 1);
            if (size >= 28) {
                cNSSwap32Run(rect, 7);
                cNSSwap16Run(rect + 28, (size - 28) / 2);
            }
        }
        pathsIdx = ((cZoneHeader*)header)->paths_idx;
        pathCount = ((cZoneHeader*)header)->path_count;
        entityCount = ((cZoneHeader*)header)->entity_count;
        for (i = 0; i < (S32)pathCount; i++) {
            S32 idx = pathsIdx + i;
            if (idx >= en->item_count) break;
            U8* path = RAW_ITEM(en, idx);
            U32 size = RAW_ITEM_SIZE(en, idx);
            if (size < 30) continue;
            cNSSwap32Run(path, 3);                  // slst, parent_zone, neighbor_path_count
            cNSSwap16Run(path + 30, (size - 30) / 2); // length .. direction, points
        }
        for (i = 0; i < (S32)entityCount; i++) {
            S32 idx = pathsIdx + pathCount + i;
            if (idx >= en->item_count) break;
            cNSSwapEntity(RAW_ITEM(en, idx), RAW_ITEM_SIZE(en, idx));
        }
        break;
    }
    case eCrashEntry_MDAT:
        if (en->item_count >= 1)
            cNSSwap32Run(RAW_ITEM(en, 0), RAW_ITEM_SIZE(en, 0) / 4);
        for (i = 2; i < en->item_count; i++)
            cNSSwapEntity(RAW_ITEM(en, i), RAW_ITEM_SIZE(en, i));
        break;
    case eCrashEntry_SVTX:
    case eCrashEntry_CVTX:
        for (i = 0; i < en->item_count; i++) {
            if (RAW_ITEM_SIZE(en, i) >= CRASH_SVTX_FRAME_WORDS * 4)
                cNSSwap32Run(RAW_ITEM(en, i), CRASH_SVTX_FRAME_WORDS);
        }
        break;
    case eCrashEntry_TGEO:
        if (en->item_count >= 1)
            cNSSwap32Run(RAW_ITEM(en, 0), RAW_ITEM_SIZE(en, 0) / 4);
        if (en->item_count >= 2)
            cNSSwap16Run(RAW_ITEM(en, 1), RAW_ITEM_SIZE(en, 1) / 2);
        break;
    case eCrashEntry_WGEO: {
        // header and texinfos: words; polygons: two words each; vertices: r, g, b, z8
        // bytes, then two halfwords of packed x/y/z bits
        U8* verts;
        U32 vsize, v;
        if (en->item_count >= 1)
            cNSSwap32Run(RAW_ITEM(en, 0), RAW_ITEM_SIZE(en, 0) / 4);
        if (en->item_count >= 2)
            cNSSwap32Run(RAW_ITEM(en, 1), RAW_ITEM_SIZE(en, 1) / 4);
        if (en->item_count >= 3) {
            verts = RAW_ITEM(en, 2);
            vsize = RAW_ITEM_SIZE(en, 2);
            for (v = 0; v + 8 <= vsize; v += 8)
                cNSSwap16Run(verts + v + 4, 2);
        }
        break;
    }
    default:
        // Sort lists, audio, music and images stay in file order; nothing here reads
        // them. An audio backend reads them through cLE16/cLE32.
        break;
    }
}

// Swap a page header and its entries' headers and items into host order
static S32 cNSSwapPage(cPage* pg)
{
    U16 magic = cNSReadLE16((U8*)pg);
    U16 type = cNSReadLE16((U8*)pg + 2);
    U32 count, i;

    if (magic != CRASH_MAGIC_PAGE)
        return CRASH_ERROR_INVALID_MAGIC;

    if (type == 1) { // texture page: header only, pixels stay as they are
        cNSSwap16Run(pg, 2);
        cNSSwap32Run((U8*)pg + 4, 3);
        return CRASH_SUCCESS;
    }

    cNSSwap16Run(pg, 2);
    cNSSwap32Run((U8*)pg + 4, 3);
    count = pg->entry_count;
    if (count > 256)
        return CRASH_ERROR_INVALID_MAGIC;
    cNSSwap32Run(pg->entry_offsets, count + 1);

    for (i = 0; i < count; i++) {
        cEntry* en;
        U32 offset = pg->entry_offsets[i];
        S32 itemCount;

        if (offset + 16 > CRASH_PAGE_SIZE)
            return CRASH_ERROR_INVALID_MAGIC;
        en = (cEntry*)((U8*)pg + offset);
        if (cNSReadLE32((U8*)en) != CRASH_MAGIC_ENTRY)
            return CRASH_ERROR_INVALID_MAGIC;
        itemCount = (S32)cNSReadLE32((U8*)en + 12);
        if (itemCount < 0 || itemCount > 128)
            return CRASH_ERROR_INVALID_MAGIC;
        cNSSwap32Run(en, 4 + itemCount + 1);
        cNSSwapEntryItems(en);
    }
    return CRASH_SUCCESS;
}

// ----------------------------------------------------------------------------
// Pages
// ----------------------------------------------------------------------------

U32 NSPageDecompress(const U8* src, U32 srcAvail, U8* dst)
{
    const U8* start = src;
    const U8* srcEnd = src + srcAvail;
    U8* d = dst;
    U32 length, skip, remainder, i;

    if (srcAvail < 12)
        return 0;

    if (cNSReadLE16(src) == CRASH_MAGIC_PAGE) {
        if (srcAvail < CRASH_PAGE_SIZE)
            return 0;
        cPlatformMemCopy(dst, src, CRASH_PAGE_SIZE);
        return CRASH_PAGE_SIZE;
    }

    length = cNSReadLE32(src + 4);
    skip = cNSReadLE32(src + 8);
    if (length > CRASH_PAGE_SIZE)
        return 0;
    src += 12;

    while ((U32)(d - dst) < length) {
        U8 prefix;

        if (src >= srcEnd)
            return 0;
        prefix = *src++;
        if (prefix & 0x80) {
            U32 data, span, seek;

            if (src >= srcEnd)
                return 0;
            data = ((U32)prefix << 8) | *src++;
            span = data & 7;
            seek = (data >> 3) & 0xFFF;
            span = span == 7 ? 0x40 : span + 3;
            if ((U32)(d - dst) < seek || (U32)(d - dst) + span > CRASH_PAGE_SIZE)
                return 0;
            for (i = 0; i < span; i++, d++)
                *d = *(d - seek);
        } else {
            if (src + prefix > srcEnd || (U32)(d - dst) + prefix > CRASH_PAGE_SIZE)
                return 0;
            for (i = 0; i < prefix; i++)
                *d++ = *src++;
        }
    }

    src += skip;
    remainder = CRASH_PAGE_SIZE - length;
    if (src + remainder > srcEnd || (U32)(d - dst) + remainder > CRASH_PAGE_SIZE)
        return 0;
    for (i = 0; i < remainder; i++)
        *d++ = *src++;

    return (U32)(src - start);
}

// ----------------------------------------------------------------------------
// Entries as assets
// ----------------------------------------------------------------------------

// Marks on readied data, so it's readied once however many levels are built from it
#define CRASH_ENTRY_READIED 0x43454E54 // replaces the entry magic
#define CRASH_TPAG_READIED 0x4354      // replaces the texture page magic

S32 cNSResolvedType(const void* data, eid_t* eid)
{
    const cEntry* en = (const cEntry*)data;
    const cTPage* tp = (const cTPage*)data;

    if (!data)
        return CRASH_ERROR_INVALID_REF;
    if (en->magic == CRASH_ENTRY_READIED) {
        if (eid)
            *eid = en->eid;
        return en->type;
    }
    if (tp->magic == CRASH_TPAG_READIED) {
        if (eid)
            *eid = tp->eid;
        return eCrashEntry_TPAG;
    }
    return CRASH_ERROR_INVALID_MAGIC;
}

static void cNSZoneOnLoad(cEntry* zone);
static void cNSMdatOnLoad(cEntry* mdat);
static void cNSReset();

S32 cNSResolveEntryData(void* data, U32 size)
{
    U8* p = (U8*)data;
    cEntry* en = (cEntry*)data;
    S32 itemCount, i, type;
    U32 prev, headerEnd;

    if (!p || size < 16)
        return CRASH_ERROR_INVALID_MAGIC;
    type = cNSResolvedType(data, NULL);
    if (!CRASH_ISERRORCODE(type))
        return type;

    if (cNSReadLE16(p) == CRASH_MAGIC_PAGE) { // a texture page: its header, the pixels as they are
        if (size < CRASH_PAGE_SIZE || cNSReadLE16(p + 2) != 1)
            return CRASH_ERROR_INVALID_MAGIC;
        cNSSwap16Run(p, 2);
        cNSSwap32Run(p + 4, 3);
        ((cTPage*)p)->magic = CRASH_TPAG_READIED;
        return eCrashEntry_TPAG;
    }

    if (cNSReadLE32(p) != CRASH_MAGIC_ENTRY)
        return CRASH_ERROR_INVALID_MAGIC;
    itemCount = (S32)cNSReadLE32(p + 12);
    if (itemCount < 0 || itemCount > 128)
        return CRASH_ERROR_INVALID_MAGIC;
    headerEnd = 16 + (U32)(itemCount + 1) * 4;
    if (headerEnd > size)
        return CRASH_ERROR_INVALID_MAGIC;
    prev = headerEnd;
    for (i = 0; i <= itemCount; i++) { // items in order, inside the data
        U32 offset = cNSReadLE32(p + 16 + i * 4);
        if (offset < prev || offset > size)
            return CRASH_ERROR_INVALID_MAGIC;
        prev = offset;
    }

    cNSSwap32Run(en, 4 + itemCount + 1);
    cNSSwapEntryItems(en);
    for (i = en->item_count; i >= 0; i--)
        en->items[i] = p + en->item_offsets[i];
    if (en->type == eCrashEntry_ZDAT && en->item_count >= 1)
        cNSZoneOnLoad(en);
    else if (en->type == eCrashEntry_MDAT && en->item_count >= 3)
        cNSMdatOnLoad(en);
    en->magic = CRASH_ENTRY_READIED;
    return en->type;
}

S32 cNSInitFromEntries(void* const* entries, S32 count)
{
    cNSD* nsd;
    cNSPte* table;
    cNSLdat* ldat;
    U32 n = 0, total, i, j;
    S32 b, k;
    char name[16];

    cNSKill();
    cNSReset();
    if (count < 0)
        count = 0;

    total = sizeof(cNSD) + (U32)count * sizeof(cNSPte) + sizeof(cNSLdat);
    nsd = (cNSD*)cPlatformAlloc(total, 32);
    if (!nsd)
        return CRASH_ERROR_MALLOC_FAILED;
    cPlatformMemSet(nsd, 0, total);
    table = CRASH_NSD_PAGE_TABLE(nsd);

    // the page table, sorted by bucket as an NSD's is (lookups start at the EID's bucket)
    for (b = 0; b < CRASH_NSD_PTB_COUNT; b++) {
        nsd->ptb_offsets[b] = n;
        for (k = 0; k < count; k++) {
            eid_t eid;
            S32 type = cNSResolvedType(entries[k], &eid);
            S32 dup = 0;
            if (CRASH_ISERRORCODE(type) || (S32)((eid >> 15) & 0xFF) != b)
                continue;
            for (j = nsd->ptb_offsets[b]; j < n; j++) {
                if (table[j].eid == eid)
                    dup = 1;
            }
            if (dup) {
                cPlatformLog("[crash] NS: two assets hold the same entry; the first is used");
                cPlatformLog(NSEIDToString(eid, name));
                continue;
            }
            table[n].entry = (cEntry*)entries[k];
            table[n].eid = eid;
            n++;
        }
    }
    nsd->page_table_size = n;
    nsd->page_count = 0;

    // level data: no spawn zone, and the exec map the executables say they belong in
    ldat = CRASH_NSD_LDAT(nsd);
    ldat->magic = CRASH_LDAT_MAGIC;
    ldat->lid = 0;
    ldat->zone_spawn = CRASH_EID_NONE;
    for (i = 0; i < CRASH_NSD_EXEC_COUNT; i++)
        ldat->exec_map[i] = CRASH_EID_NONE;
    for (i = 0; i < n; i++) {
        cEntry* en = table[i].entry;
        U32 slot;
        if (cNSResolvedType(en, NULL) != eCrashEntry_GOOL || en->item_count < 1)
            continue;
        slot = *(U32*)CRASH_ITEM(en, 0); // gool_header::type, the executable's exec map index
        if (slot >= CRASH_NSD_EXEC_COUNT) {
            cPlatformLog("[crash] NS: GOOL executable with no exec map index; only an asset can run it");
            cPlatformLog(NSEIDToString(en->eid, name));
            continue;
        }
        if (ldat->exec_map[slot] != CRASH_EID_NONE) {
            cPlatformLog("[crash] NS: two GOOL executables share an exec map index; the second is left out");
            cPlatformLog(NSEIDToString(en->eid, name));
            continue;
        }
        ldat->exec_map[slot] = en->eid;
    }

    gCrashNS.nsd = nsd;
    gCrashNS.page_table = table;
    gCrashNS.ldat = ldat;
    gCrashNS.pte_buckets = nsd->page_table_buckets;
    for (b = 0; b < CRASH_NSD_PTB_COUNT; b++) {
        U32 offset = nsd->ptb_offsets[b];
        gCrashNS.pte_buckets[b] = &table[offset];
    }
    gCrashNS.page_count = 0;
    gCrashNS.lid = 0;
    gCrashNS.from_assets = 1;
    gCrashNS.inited = 1;
    return CRASH_SUCCESS;
}

static cNSPte* cNSProbeSafe(eid_t eid)
{
    cNSPte* pte;
    cNSPte* end;

    if (!gCrashNS.inited)
        return NULL;

    // the table is sorted by bucket: the EID is between its bucket's start and the next's
    pte = gCrashNS.pte_buckets[(eid >> 15) & 0xFF];
    end = ((eid >> 15) & 0xFF) < CRASH_NSD_PTB_COUNT - 1 ? gCrashNS.pte_buckets[((eid >> 15) & 0xFF) + 1]
                                                         : gCrashNS.page_table + gCrashNS.nsd->page_table_size;
    for (; pte < end; pte++) {
        if (pte->eid == eid)
            return pte;
    }
    return NULL;
}

static void cNSZoneOnLoad(cEntry* zone)
{
    cZoneHeader* header = (cZoneHeader*)CRASH_ITEM(zone, 0);
    S32 i, idx;

    for (i = 0; i < (S32)header->path_count; i++) {
        idx = header->paths_idx + i;
        if (idx < zone->item_count)
            ((cZonePath*)CRASH_ITEM(zone, idx))->parent_zone = zone;
    }
    for (i = 0; i < (S32)header->entity_count; i++) {
        idx = header->paths_idx + header->path_count + i;
        if (idx < zone->item_count)
            ((cZoneEntity*)CRASH_ITEM(zone, idx))->parent_zone = zone;
    }
}

static void cNSMdatOnLoad(cEntry* mdat)
{
    // mdat_header: w_idx, h_idx, ipal_count, entity_count, ...
    S32 count = ((S32*)CRASH_ITEM(mdat, 0))[3];
    S32 i;

    for (i = 0; i < count && 2 + i < mdat->item_count; i++)
        ((cZoneEntity*)CRASH_ITEM(mdat, 2 + i))->parent_zone = mdat;
}

// Swap, translate offsets to pointers and publish the page's entries in the page table
static S32 cNSPageResolve(S32 idx)
{
    cPage* pg;
    S32 res;
    U32 i;

    if (idx < 0 || idx >= gCrashNS.page_count)
        return CRASH_ERROR_INVALID_REF;
    if (gCrashNS.page_state[idx])
        return CRASH_SUCCESS;

    pg = gCrashNS.pages[idx];
    gCrashNS.page_state[idx] = 1;
    res = cNSSwapPage(pg);
    if (CRASH_ISERRORCODE(res)) {
        cPlatformLogHex("[crash] NS: bad page", idx);
        return res;
    }

    if (pg->type == 1) { // texture page: the page table entry points at the page itself
        cNSPte* pte = cNSProbeSafe(((cTPage*)pg)->eid);
        if (pte)
            pte->entry = (cEntry*)pg;
        return CRASH_SUCCESS;
    }

    // c1 NSPageTranslateOffsets
    for (i = 0; i < pg->entry_count; i++) {
        cEntry* en;
        S32 ii;

        pg->entries[i] = (cEntry*)((U8*)pg + pg->entry_offsets[i]);
        en = pg->entries[i];
        for (ii = en->item_count; ii >= 0; ii--)
            en->items[ii] = (U8*)en + en->item_offsets[ii];
    }
    pg->entries[pg->entry_count] = (cEntry*)((U8*)pg + pg->entry_offsets[pg->entry_count]);

    // c1 NSPageUpdateEntries
    for (i = 0; i < pg->entry_count; i++) {
        cEntry* en = pg->entries[i];
        cNSPte* pte = cNSProbeSafe(en->eid);

        if (pte)
            pte->entry = en;
        if (en->type == eCrashEntry_ZDAT && en->item_count >= 1)
            cNSZoneOnLoad(en);
        else if (en->type == eCrashEntry_MDAT && en->item_count >= 3)
            cNSMdatOnLoad(en);
    }
    return CRASH_SUCCESS;
}

static cEntry* cNSResolve(cNSPte* pte)
{
    if (pte->pgid & 1) {
        cNSPageResolve((S32)(pte->pgid >> 1));
        if (pte->pgid & 1)
            return (cEntry*)CRASH_ERROR_INVALID_REF;
    }
    return pte->entry;
}

// ----------------------------------------------------------------------------
// Loading
// ----------------------------------------------------------------------------

static S32 cNSSetupNSD(cNSD* nsd, U32 size)
{
    cNSPte* table;
    U32 i;

    if (size < sizeof(cNSD))
        return CRASH_ERROR_INVALID_MAGIC;

    // header, then the page table
    cNSSwap32Run(nsd, sizeof(cNSD) / 4);
    if (sizeof(cNSD) + nsd->page_table_size * sizeof(cNSPte) + sizeof(cNSLdat) > size)
        return CRASH_ERROR_INVALID_MAGIC;
    table = CRASH_NSD_PAGE_TABLE(nsd);
    cNSSwap32Run(table, nsd->page_table_size * 2);
    cNSSwap32Run(CRASH_NSD_LDAT(nsd), sizeof(cNSLdat) / 4);

    gCrashNS.nsd = nsd;
    gCrashNS.page_table = table;
    gCrashNS.ldat = CRASH_NSD_LDAT(nsd);
    gCrashNS.pte_buckets = nsd->page_table_buckets;
    for (i = 0; i < CRASH_NSD_PTB_COUNT; i++) {
        U32 offset = nsd->ptb_offsets[i];
        if (offset > nsd->page_table_size)
            offset = nsd->page_table_size;
        gCrashNS.pte_buckets[i] = &table[offset];
    }
    gCrashNS.page_count = nsd->page_count;
    return CRASH_SUCCESS;
}

// Read NSF pages, one after another. read(ctx, offset, size, dst) copies file bytes.
typedef S32 (*cNSReadFunc)(void* ctx, U32 offset, U32 size, void* dst);

// A compressed page takes at most a page plus its literal-run prefixes and skip
#define CRASH_NS_WINDOW (CRASH_PAGE_SIZE + 0x2000)

static S32 cNSLoadPages(cNSReadFunc read, void* ctx, U32 fileSize)
{
    U32 offset = gCrashNS.nsd->pages_offset * CRASH_SECTOR_SIZE;
    U8* window = NULL; // allocated at the first compressed page
    S32 i;

    gCrashNS.pages = (cPage**)cPlatformAlloc(gCrashNS.page_count * sizeof(cPage*), 4);
    gCrashNS.page_state = (U8*)cPlatformAlloc(gCrashNS.page_count, 4);
    if (!gCrashNS.pages || !gCrashNS.page_state)
        return CRASH_ERROR_MALLOC_FAILED;
    cPlatformMemSet(gCrashNS.page_state, 0, gCrashNS.page_count);

    for (i = 0; i < gCrashNS.page_count; i++) {
        U8 head[12];
        U32 avail, used;
        cPage* pg;

        if (offset + 12 > fileSize)
            break;
        avail = fileSize - offset;
        if (!read(ctx, offset, 12, head))
            return CRASH_ERROR_READ_FAILED;

        pg = (cPage*)cPlatformAlloc(CRASH_PAGE_SIZE, 32);
        if (!pg) {
            cPlatformLogHex("[crash] NS: out of memory loading page", i);
            cPlatformLogHex("[crash] NS: pages in the level", gCrashNS.page_count);
            return CRASH_ERROR_MALLOC_FAILED;
        }

        if (cNSReadLE16(head) == CRASH_MAGIC_PAGE) {
            if (avail < CRASH_PAGE_SIZE || !read(ctx, offset, CRASH_PAGE_SIZE, pg))
                return CRASH_ERROR_READ_FAILED;
            used = CRASH_PAGE_SIZE;
        } else if (cNSReadLE16(head) == CRASH_MAGIC_COMPRESSED) {
            if (!window) {
                window = (U8*)cPlatformAlloc(CRASH_NS_WINDOW, 32);
                if (!window)
                    return CRASH_ERROR_MALLOC_FAILED;
            }
            if (avail > CRASH_NS_WINDOW)
                avail = CRASH_NS_WINDOW;
            if (!read(ctx, offset, avail, window))
                return CRASH_ERROR_READ_FAILED;
            used = NSPageDecompress(window, avail, (U8*)pg);
            if (!used) {
                cPlatformLogHex("[crash] NS: corrupt compressed page", i);
                return CRASH_ERROR_INVALID_MAGIC;
            }
        } else {
            cPlatformLogHex("[crash] NS: bad page magic at offset", offset);
            return CRASH_ERROR_INVALID_MAGIC;
        }

        gCrashNS.pages[i] = pg;
        gCrashNS.bytes_loaded += CRASH_PAGE_SIZE;
        offset += used;
    }

    cPlatformFree(window);
    if (i < gCrashNS.page_count) {
        cPlatformLogHex("[crash] NS: NSF ends early; pages read:", i);
        gCrashNS.page_count = i;
    }
    return CRASH_SUCCESS;
}

struct cNSMemFile
{
    const U8* data;
    U32 size;
};

static S32 cNSReadMem(void* ctx, U32 offset, U32 size, void* dst)
{
    cNSMemFile* f = (cNSMemFile*)ctx;
    if (offset + size > f->size)
        return 0;
    cPlatformMemCopy(dst, f->data + offset, size);
    return 1;
}

static void cNSReset()
{
    cPlatformMemSet(&gCrashNS, 0, sizeof(gCrashNS));
}

S32 cNSInitFromMemory(const U8* nsdData, U32 nsdSize, const U8* nsfData, U32 nsfSize)
{
    cNSMemFile mem;
    cNSD* nsd;
    S32 res;

    cNSKill();
    cNSReset();

    nsd = (cNSD*)cPlatformAlloc(nsdSize, 32);
    if (!nsd)
        return CRASH_ERROR_MALLOC_FAILED;
    cPlatformMemCopy(nsd, nsdData, nsdSize);
    res = cNSSetupNSD(nsd, nsdSize);
    if (CRASH_ISERRORCODE(res))
        return res;

    mem.data = nsfData;
    mem.size = nsfSize;
    res = cNSLoadPages(cNSReadMem, &mem, nsfSize);
    if (CRASH_ISERRORCODE(res))
        return res;

    gCrashNS.lid = gCrashNS.ldat->lid;
    gCrashNS.inited = 1;
    return CRASH_SUCCESS;
}

void cNSKill()
{
    S32 i;

    if (gCrashNS.pages) {
        for (i = 0; i < gCrashNS.page_count; i++)
            cPlatformFree(gCrashNS.pages[i]);
        cPlatformFree(gCrashNS.pages);
    }
    if (gCrashNS.page_state)
        cPlatformFree(gCrashNS.page_state);
    if (gCrashNS.nsd)
        cPlatformFree(gCrashNS.nsd);
    cNSReset();
}

// ----------------------------------------------------------------------------
// Lookups
// ----------------------------------------------------------------------------

cNSPte* NSProbe(eid_t eid)
{
    return cNSProbeSafe(eid);
}

cEntry* NSLookup(void* ref)
{
    U32* r = (U32*)ref;
    cNSPte* pte;

    if (!r || !gCrashNS.inited)
        return (cEntry*)CRASH_ERROR_INVALID_REF;
    if (*r == CRASH_EID_NONE)
        return (cEntry*)CRASH_ERROR_INVALID_REF;
    if (CRASH_REF_IS_EID(*r)) {
        pte = cNSProbeSafe(*r);
        if (!pte)
            return (cEntry*)CRASH_ERROR_INVALID_REF;
        if (gCrashNS.from_assets) // the reference is in an asset, which outlives this table
            return cNSResolve(pte);
        *r = (U32)pte;
    }
    pte = (cNSPte*)*r;
    return cNSResolve(pte);
}

cEntry* NSLookupEID(eid_t eid)
{
    eid_t ref = eid;
    return NSLookup(&ref);
}

cEntry* NSOpen(void* ref, S32, S32)
{
    return NSLookup(ref);
}

S32 NSClose(void*, S32)
{
    return 1;
}

S32 NSCountAvailablePages()
{
    // Everything is resident: report a full PS1 page pool (22 pages) as free
    return 22;
}

S32 NSCountAvailablePages2(void*, S32)
{
    // Pages that would have to be loaded for the listed entries: none
    return 0;
}

S32 NSCountEntries(S32 type)
{
    S32 count = 0;
    U32 i;

    if (!gCrashNS.inited)
        return 0;
    for (i = 0; i < gCrashNS.nsd->page_table_size; i++) {
        if (NSEIDType(gCrashNS.page_table[i].eid) == type)
            count++;
    }
    return count;
}

void NSForEachEntry(S32 type, void (*func)(cEntry* en, void* context), void* context)
{
    U32 i;

    if (!gCrashNS.inited)
        return;
    for (i = 0; i < gCrashNS.nsd->page_table_size; i++) {
        cNSPte* pte = &gCrashNS.page_table[i];
        cEntry* en;

        if (NSEIDType(pte->eid) != type)
            continue;
        en = cNSResolve(pte);
        if (!CRASH_ISERRORCODE(en) && en->type == type)
            func(en, context);
    }
}

S32 NSEntryItemSize(cEntry* en, S32 idx)
{
    if (!en->item_count)
        return 0;
    return (S32)(en->items[idx + 1] - en->items[idx]);
}
