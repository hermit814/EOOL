#ifndef CNS_H
#define CNS_H

// NS: Crash Bandicoot's entry system (c1 ns.c), adapted for EvilEngine.
//
// On the PS1 a level is an NSD (page table, level data, executable map) and an NSF (64 KB
// pages of entries, some LZ-compressed). In EvilEngine each entry is an asset of its own
// (zCrashAssets): cNSResolveEntryData readies it in place (byte-swapped, its offsets turned
// into pointers, as a page's entries were the first time one was looked up) and
// cNSInitFromEntries makes a page table of the loaded ones, so the rest of the code sees
// host-order structures, found by EID, exactly as the PS1 did. cNSInitFromMemory still
// reads whole NSD/NSF images.

#include "crash/cTypes.h"

struct cNSState
{
    S32 inited;
    lid_t lid;
    cNSD* nsd;
    cNSPte** pte_buckets;
    cNSPte* page_table;
    cNSLdat* ldat;
    S32 page_count;
    cPage** pages;   // page_count pages
    U8* page_state;  // page_count states: 0 = raw (file order), 1 = resolved
    S32 bytes_loaded;
    S32 from_assets; // built from HIP/HOP assets (cNSInitFromEntries), not an NSD/NSF
};

extern cNSState gCrashNS;

// Load a level from NSD and NSF images already in memory (copied; the caller keeps them).
S32 cNSInitFromMemory(const U8* nsd, U32 nsdSize, const U8* nsf, U32 nsfSize);
void cNSKill();

// Levels made of assets: each Crash entry (or texture page) is its own HIP/HOP asset, as it
// was in its NSF page, in PS1 byte order.
//
// cNSResolveEntryData readies one in place, once: byte-swaps it and turns its item offsets
// into pointers, as a page's entries are when the page is first used. It returns the entry
// type (eCrashEntry_*, eCrashEntry_TPAG for a texture page), or an error code for data that
// isn't an entry or a texture page. Data already readied returns its type again unchanged.
S32 cNSResolveEntryData(void* data, U32 size);
// The type and EID of readied data (cNSResolveEntryData), or an error code
S32 cNSResolvedType(const void* data, eid_t* eid);
// Makes a level of readied entries: a page table of them, and an exec map from their GOOL
// executables' own exec indices (header word 0). There are no pages and no NSD: lookups find
// the entries where they are, and leave references as EIDs (the entries outlive the level).
S32 cNSInitFromEntries(void* const* entries, S32 count);

// Entry references (c1 entry_ref): ref points at an EID or page table entry pointer, which
// NSLookup and NSOpen replace in place with the page table entry pointer, as on the PS1.
cNSPte* NSProbe(eid_t eid);       // NULL if the EID is not in this level
cEntry* NSLookup(void* ref);      // entry, or an error code cast to a pointer
cEntry* NSLookupEID(eid_t eid);   // same, without a reference to update
cEntry* NSOpen(void* ref, S32 flag, S32 count);
S32 NSClose(void* ref, S32 count);
S32 NSCountAvailablePages();
S32 NSCountAvailablePages2(void* list, S32 len);
S32 NSCountEntries(S32 type);
// Calls func for every entry of the given type (resolving pages as needed).
void NSForEachEntry(S32 type, void (*func)(cEntry* en, void* context), void* context);

S32 NSEntryItemSize(cEntry* en, S32 idx);

// EID names: five characters from [0-9a-zA-Z_!], e.g. "CrashC" style names in tools
const char* NSEIDToString(eid_t eid, char* buf);
eid_t NSStringToEID(const char* str);
S32 NSEIDType(eid_t eid);

// LZ page decompression (c1 NSPageDecompress). Returns bytes consumed from src.
U32 NSPageDecompress(const U8* src, U32 srcAvail, U8* dst);

#endif
