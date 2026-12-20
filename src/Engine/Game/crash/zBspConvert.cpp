#include "crash/zBspConvert.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define RWID_STRUCT 0x01
#define RWID_EXTENSION 0x03
#define RWID_MATERIAL 0x07
#define RWID_MATLIST 0x08
#define RWID_ATOMICSECT 0x09
#define RWID_PLANESECT 0x0A
#define RWID_WORLD 0x0B
#define RWID_FRAMELIST 0x0E
#define RWID_GEOMETRY 0x0F
#define RWID_CLUMP 0x10
#define RWID_ATOMIC 0x14
#define RWID_GEOMETRYLIST 0x1A
#define RWID_BINMESH 0x50E

#define WORLD_TEXTURED 0x04
#define WORLD_PRELIT 0x08
#define WORLD_NORMALS 0x10
#define WORLD_TEXTURED2 0x80
#define WORLD_NATIVE 0x01000000
#define GEOM_POSITIONS 0x02
#define GEOM_KEEP 0x7C // textured, prelit, normals, light, modulate material color

#define SECTOR_HEADER 44
#define MAX_GEOM_TRIS 21845 // keeps every mesh index (3 per triangle) in 16 bits
#define MAX_DEPTH 30
#define LEAF_TRIS 8

// ----------------------------------------------------------------------------
// Little-endian helpers
// ----------------------------------------------------------------------------

static U32 LE32(const U8* p)
{
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((U32)p[3] << 24);
}

static U16 LE16(const U8* p)
{
    return (U16)(p[0] | (p[1] << 8));
}

static F32 LEF32(const U8* p)
{
    U32 v = LE32(p);
    F32 f;
    memcpy(&f, &v, 4);
    return f;
}

static U32 ChunkVersion(U32 libraryID)
{
    if (!(libraryID & 0xFFFF0000))
        return libraryID << 8;
    return (((libraryID >> 14) & 0x3FF00) + 0x30000) | ((libraryID >> 16) & 0x3F);
}

struct zChunk
{
    U32 type;
    U32 size;
    U32 version;
    const U8* data; // the body
    const U8* end;  // past the body
};

// The chunk at p (bounded by end)
static S32 ReadChunk(const U8* p, const U8* end, zChunk* c)
{
    if (p + 12 > end)
        return 0;
    c->type = LE32(p);
    c->size = LE32(p + 4);
    c->version = ChunkVersion(LE32(p + 8));
    c->data = p + 12;
    if (c->size > (U32)(end - c->data))
        return 0;
    c->end = c->data + c->size;
    return 1;
}

// The first child of a chunk with the given type, searching the chunks from p on
static S32 FindChunk(const U8* p, const U8* end, U32 type, zChunk* c)
{
    while (ReadChunk(p, end, c)) {
        if (c->type == type)
            return 1;
        p = c->end;
    }
    return 0;
}

// ----------------------------------------------------------------------------
// Reading the world
// ----------------------------------------------------------------------------

struct zSector
{
    U32 base;
    U32 numVerts;
    U32 numTris;
    const U8* verts;
    const U8* normals;
    const U8* colors;
    const U8* uvs; // all sets, one after the other
    const U8* tris;
    S32 matFirst; // the triangle record's field order: material index first, or last
    U32 vertOffset; // in the world's vertices
};

struct zWorld
{
    U32 flags;
    S32 numTexSets;
    S32 numMats;
    const U8** matChunk; // per material, its whole chunk (header and body)
    U32* matChunkSize;
    S32 numSectors;
    S32 maxSectors;
    zSector* sectors;
    U32 totalVerts;
    char* err;
    U32 errSize;
};

static S32 Fail(zWorld* w, const char* msg)
{
    if (w->err && w->errSize) {
        strncpy(w->err, msg, w->errSize - 1);
        w->err[w->errSize - 1] = 0;
    }
    return 0;
}

static S32 ReadMaterials(zWorld* w, const zChunk* list)
{
    zChunk st, c;
    const U8* p;
    S32 i, numUnique = 0, n;
    const U8** unique;
    U32* uniqueSize;

    if (!FindChunk(list->data, list->end, RWID_STRUCT, &st) || st.size < 4)
        return Fail(w, "no material list");
    n = (S32)LE32(st.data);
    if (n < 0 || n > 0x10000 || st.size < 4 + 4 * (U32)n)
        return Fail(w, "bad material list");
    w->numMats = n;
    w->matChunk = (const U8**)zBspAlloc((n + 1) * sizeof(U8*) * 2);
    w->matChunkSize = (U32*)zBspAlloc((n + 1) * sizeof(U32) * 2);
    if (!w->matChunk || !w->matChunkSize)
        return Fail(w, "out of memory");
    unique = w->matChunk + n + 1;
    uniqueSize = w->matChunkSize + n + 1;

    // the materials written in full, in order
    p = st.end;
    for (i = 0; i < n; i++) {
        if ((S32)LE32(st.data + 4 + i * 4) >= 0)
            continue;
        if (!FindChunk(p, list->end, RWID_MATERIAL, &c))
            return Fail(w, "missing material");
        unique[numUnique] = c.data - 12;
        uniqueSize[numUnique] = c.size + 12;
        numUnique++;
        p = c.end;
    }
    // and every entry: one of those, or a reference to an earlier entry
    numUnique = 0;
    for (i = 0; i < n; i++) {
        S32 ref = (S32)LE32(st.data + 4 + i * 4);
        if (ref < 0) {
            w->matChunk[i] = unique[numUnique];
            w->matChunkSize[i] = uniqueSize[numUnique];
            numUnique++;
        } else if (ref < i) {
            w->matChunk[i] = w->matChunk[ref];
            w->matChunkSize[i] = w->matChunkSize[ref];
        } else {
            return Fail(w, "bad material reference");
        }
    }
    return 1;
}

static S32 TrisValid(const zWorld* w, const zSector* s, S32 matFirst)
{
    U32 i;
    for (i = 0; i < s->numTris; i++) {
        const U8* t = s->tris + i * 8;
        U32 m = LE16(matFirst ? t : t + 6);
        const U8* v = matFirst ? t + 2 : t;
        if (s->base + m >= (U32)w->numMats)
            return 0;
        if (LE16(v) >= s->numVerts || LE16(v + 2) >= s->numVerts || LE16(v + 4) >= s->numVerts)
            return 0;
    }
    return 1;
}

static S32 ReadSector(zWorld* w, const zChunk* sect)
{
    zChunk st;
    zSector s;
    const U8* p;
    U32 need, nv;

    if (!FindChunk(sect->data, sect->end, RWID_STRUCT, &st) || st.size < SECTOR_HEADER)
        return Fail(w, "bad world sector");
    memset(&s, 0, sizeof(s));
    s.base = LE32(st.data);
    s.numTris = LE32(st.data + 4);
    s.numVerts = nv = LE32(st.data + 8);
    if (!s.numTris)
        return 1; // nothing to draw or collide with
    if (nv > 0xFFFF)
        return Fail(w, "world sector with too many vertices");
    need = SECTOR_HEADER + nv * 12 + (w->flags & WORLD_NORMALS ? nv * 4 : 0) + (w->flags & WORLD_PRELIT ? nv * 4 : 0)
           + w->numTexSets * nv * 8 + s.numTris * 8;
    if (st.size < need)
        return Fail(w, "world sector data is shorter than its counts say");
    p = st.data + SECTOR_HEADER;
    s.verts = p;
    p += nv * 12;
    if (w->flags & WORLD_NORMALS) {
        s.normals = p;
        p += nv * 4;
    }
    if (w->flags & WORLD_PRELIT) {
        s.colors = p;
        p += nv * 4;
    }
    if (w->numTexSets) {
        s.uvs = p;
        p += w->numTexSets * nv * 8;
    }
    s.tris = p;
    if (TrisValid(w, &s, 1))
        s.matFirst = 1;
    else if (TrisValid(w, &s, 0))
        s.matFirst = 0;
    else
        return Fail(w, "world sector triangles out of range");

    if (w->numSectors == w->maxSectors) {
        S32 m = w->maxSectors ? w->maxSectors * 2 : 64;
        zSector* ns = (zSector*)zBspAlloc(m * sizeof(zSector));
        if (!ns)
            return Fail(w, "out of memory");
        if (w->sectors) {
            memcpy(ns, w->sectors, w->numSectors * sizeof(zSector));
            zBspFree(w->sectors);
        }
        w->sectors = ns;
        w->maxSectors = m;
    }
    s.vertOffset = w->totalVerts;
    w->totalVerts += nv;
    w->sectors[w->numSectors++] = s;
    return 1;
}

// A plane section's or atomic section's chunk (its own header at p)
static S32 ReadNode(zWorld* w, const zChunk* node, S32 depth)
{
    zChunk st, c;
    const U8* p;
    S32 i;

    if (depth > 64)
        return Fail(w, "world sector tree is too deep");
    if (node->type == RWID_ATOMICSECT)
        return ReadSector(w, node);
    if (node->type != RWID_PLANESECT)
        return Fail(w, "unexpected chunk in the world sector tree");
    if (!FindChunk(node->data, node->end, RWID_STRUCT, &st))
        return Fail(w, "bad plane section");
    p = st.end;
    for (i = 0; i < 2; i++) { // left, then right
        do {
            if (!ReadChunk(p, node->end, &c))
                return Fail(w, "plane section without two children");
            p = c.end;
        } while (c.type != RWID_ATOMICSECT && c.type != RWID_PLANESECT);
        if (!ReadNode(w, &c, depth + 1))
            return 0;
    }
    return 1;
}

static S32 ReadWorld(zWorld* w, const U8* data, U32 size)
{
    zChunk world, st, c;
    const U8* p;

    if (!FindChunk(data, data + size, RWID_WORLD, &world))
        return Fail(w, "no world chunk");
    if (!FindChunk(world.data, world.end, RWID_STRUCT, &st) || st.size < 40)
        return Fail(w, "bad world header");
    // RenderWare 3.4 on: 64 bytes with the flags at 36 (then the bounding box); before:
    // ends with the flags
    w->flags = st.size >= 64 ? LE32(st.data + 36) : LE32(st.data + st.size - 4);
    if (w->flags & WORLD_NATIVE)
        return Fail(w, "the world is in a platform's native layout");
    w->numTexSets = (w->flags >> 16) & 0xFF;
    if (!w->numTexSets)
        w->numTexSets = w->flags & WORLD_TEXTURED2 ? 2 : (w->flags & WORLD_TEXTURED ? 1 : 0);
    if (w->numTexSets > 8)
        return Fail(w, "bad world flags");

    if (!FindChunk(st.end, world.end, RWID_MATLIST, &c) || !ReadMaterials(w, &c))
        return 0;
    p = c.end;
    while (ReadChunk(p, world.end, &c)) {
        if (c.type == RWID_ATOMICSECT || c.type == RWID_PLANESECT)
            return ReadNode(w, &c, 0);
        p = c.end;
    }
    return Fail(w, "world without sectors");
}

// ----------------------------------------------------------------------------
// Writing the clump
// ----------------------------------------------------------------------------

struct zWriter
{
    U8* buf;
    U32 size;
    U32 cap;
    U32 libraryID;
    S32 failed;
};

static void Reserve(zWriter* wr, U32 extra)
{
    U8* nb;
    U32 cap;
    if (wr->failed || wr->size + extra <= wr->cap)
        return;
    cap = wr->cap ? wr->cap : 4096;
    while (cap < wr->size + extra)
        cap *= 2;
    nb = (U8*)zBspAlloc(cap);
    if (!nb) {
        wr->failed = 1;
        return;
    }
    if (wr->buf) {
        memcpy(nb, wr->buf, wr->size);
        zBspFree(wr->buf);
    }
    wr->buf = nb;
    wr->cap = cap;
}

static void PutBytes(zWriter* wr, const void* p, U32 n)
{
    Reserve(wr, n);
    if (wr->failed)
        return;
    memcpy(wr->buf + wr->size, p, n);
    wr->size += n;
}

static void Put32(zWriter* wr, U32 v)
{
    U8 b[4] = { (U8)v, (U8)(v >> 8), (U8)(v >> 16), (U8)(v >> 24) };
    PutBytes(wr, b, 4);
}

static void PutF32(zWriter* wr, F32 f)
{
    U32 v;
    memcpy(&v, &f, 4);
    Put32(wr, v);
}

// Starts a chunk; EndChunk fills in its size
static U32 BeginChunk(zWriter* wr, U32 type)
{
    U32 at = wr->size;
    Put32(wr, type);
    Put32(wr, 0);
    Put32(wr, wr->libraryID);
    return at;
}

static void EndChunk(zWriter* wr, U32 at)
{
    U32 n = wr->size - at - 12;
    if (wr->failed)
        return;
    wr->buf[at + 4] = (U8)n;
    wr->buf[at + 5] = (U8)(n >> 8);
    wr->buf[at + 6] = (U8)(n >> 16);
    wr->buf[at + 7] = (U8)(n >> 24);
}

// A triangle of the world: its sector and index there
struct zTriRef
{
    S32 sector;
    U32 tri;
};

static void TriVerts(const zSector* s, U32 tri, U32 v[3], U32* mat)
{
    const U8* t = s->tris + tri * 8;
    const U8* vi = s->matFirst ? t + 2 : t;
    *mat = s->base + LE16(s->matFirst ? t : t + 6);
    v[0] = LE16(vi);
    v[1] = LE16(vi + 2);
    v[2] = LE16(vi + 4);
}

static S16 MaterialSortOrder(const U8* matChunk, U32 size)
{
    zChunk st;
    // a material's struct: flags, color (RGBA), ...
    if (FindChunk(matChunk + 12, matChunk + size, RWID_STRUCT, &st) && st.size >= 8 && st.data[7] < 255)
        return 2;
    return 0;
}

static void WriteGeometry(zWriter* wr, const zWorld* w, const zTriRef* tris, U32 numTris, U32 mat, U16* remap,
                          U32* used, zBspGeom* geom, F32* triVerts)
{
    U32 i, j, k, numVerts = 0, at, sat, mat2, v[3];
    U32 flags = GEOM_POSITIONS | (w->flags & GEOM_KEEP) | ((U32)w->numTexSets << 16);
    F32 lo[3] = { 1e30f, 1e30f, 1e30f }, hi[3] = { -1e30f, -1e30f, -1e30f }, c[3], r = 0.0f;

    // this geometry's vertices: the world vertices its triangles use, in first-use order
    for (i = 0; i < numTris; i++) {
        const zSector* s = &w->sectors[tris[i].sector];
        TriVerts(s, tris[i].tri, v, &mat2);
        for (k = 0; k < 3; k++) {
            U32 gv = s->vertOffset + v[k];
            if (remap[gv] == 0xFFFF) {
                remap[gv] = (U16)numVerts;
                used[numVerts++] = gv;
            }
        }
    }

    geom->numVerts = numVerts;
    geom->numTris = numTris;
    geom->matIndex = mat;
    geom->sortOrder = MaterialSortOrder(w->matChunk[mat], w->matChunkSize[mat]);

#define FIND_SECTOR(gv, s, sv)                                                                     \
    {                                                                                              \
        S32 lo_ = 0, hi_ = w->numSectors - 1;                                                      \
        while (lo_ < hi_) {                                                                        \
            S32 mid_ = (lo_ + hi_ + 1) / 2;                                                        \
            if (w->sectors[mid_].vertOffset <= (gv))                                               \
                lo_ = mid_;                                                                        \
            else                                                                                   \
                hi_ = mid_ - 1;                                                                    \
        }                                                                                          \
        s = &w->sectors[lo_];                                                                      \
        sv = (gv) - s->vertOffset;                                                                 \
    }

    for (i = 0; i < numVerts; i++) {
        const zSector* s;
        U32 sv;
        FIND_SECTOR(used[i], s, sv);
        for (k = 0; k < 3; k++) {
            F32 f = LEF32(s->verts + sv * 12 + k * 4);
            if (i == 0)
                geom->firstVert[k] = f;
            if (f < lo[k])
                lo[k] = f;
            if (f > hi[k])
                hi[k] = f;
        }
    }
    for (k = 0; k < 3; k++)
        c[k] = (lo[k] + hi[k]) * 0.5f;
    for (i = 0; i < numVerts; i++) {
        const zSector* s;
        U32 sv;
        F32 d = 0.0f;
        FIND_SECTOR(used[i], s, sv);
        for (k = 0; k < 3; k++) {
            F32 e = LEF32(s->verts + sv * 12 + k * 4) - c[k];
            d += e * e;
        }
        if (d > r)
            r = d;
    }
    r = (F32)sqrt(r);

    at = BeginChunk(wr, RWID_GEOMETRY);
    sat = BeginChunk(wr, RWID_STRUCT);
    Put32(wr, flags);
    Put32(wr, numTris);
    Put32(wr, numVerts);
    Put32(wr, 1); // morph targets
    if (flags & WORLD_PRELIT) {
        for (i = 0; i < numVerts; i++) {
            const zSector* s;
            U32 sv;
            FIND_SECTOR(used[i], s, sv);
            PutBytes(wr, s->colors + sv * 4, 4);
        }
    }
    for (j = 0; j < (U32)w->numTexSets; j++) {
        for (i = 0; i < numVerts; i++) {
            const zSector* s;
            U32 sv;
            FIND_SECTOR(used[i], s, sv);
            PutBytes(wr, s->uvs + (j * s->numVerts + sv) * 8, 8);
        }
    }
    for (i = 0; i < numTris; i++) {
        const zSector* s = &w->sectors[tris[i].sector];
        TriVerts(s, tris[i].tri, v, &mat2);
        Put32(wr, ((U32)remap[s->vertOffset + v[0]] << 16) | remap[s->vertOffset + v[1]]);
        Put32(wr, ((U32)remap[s->vertOffset + v[2]] << 16) | 0); // one material per geometry
        for (k = 0; k < 3; k++) {
            U32 sv = v[k];
            triVerts[i * 9 + k * 3 + 0] = LEF32(s->verts + sv * 12);
            triVerts[i * 9 + k * 3 + 1] = LEF32(s->verts + sv * 12 + 4);
            triVerts[i * 9 + k * 3 + 2] = LEF32(s->verts + sv * 12 + 8);
        }
    }
    PutF32(wr, c[0]);
    PutF32(wr, c[1]);
    PutF32(wr, c[2]);
    PutF32(wr, r);
    Put32(wr, 1);                               // has vertices
    Put32(wr, flags & WORLD_NORMALS ? 1 : 0); // has normals
    for (i = 0; i < numVerts; i++) {
        const zSector* s;
        U32 sv;
        FIND_SECTOR(used[i], s, sv);
        PutBytes(wr, s->verts + sv * 12, 12);
    }
    if (flags & WORLD_NORMALS) { // world normals are packed in signed bytes
        for (i = 0; i < numVerts; i++) {
            const zSector* s;
            U32 sv;
            FIND_SECTOR(used[i], s, sv);
            for (k = 0; k < 3; k++)
                PutF32(wr, (F32)(signed char)s->normals[sv * 4 + k] / 127.0f);
        }
    }
    EndChunk(wr, sat);

    {
        U32 mat_at = BeginChunk(wr, RWID_MATLIST), mst = BeginChunk(wr, RWID_STRUCT);
        Put32(wr, 1);
        Put32(wr, 0xFFFFFFFF);
        EndChunk(wr, mst);
        PutBytes(wr, w->matChunk[mat], w->matChunkSize[mat]); // the world's material, as it is
        EndChunk(wr, mat_at);
    }

    {
        U32 ext = BeginChunk(wr, RWID_EXTENSION), bm = BeginChunk(wr, RWID_BINMESH);
        Put32(wr, 0); // triangle list
        Put32(wr, 1); // meshes
        Put32(wr, numTris * 3);
        Put32(wr, numTris * 3);
        Put32(wr, 0); // material
        for (i = 0; i < numTris; i++) {
            const zSector* s = &w->sectors[tris[i].sector];
            TriVerts(s, tris[i].tri, v, &mat2);
            for (k = 0; k < 3; k++)
                Put32(wr, remap[s->vertOffset + v[k]]);
        }
        EndChunk(wr, bm);
        EndChunk(wr, ext);
    }
    EndChunk(wr, at);

    for (i = 0; i < numVerts; i++)
        remap[used[i]] = 0xFFFF;
#undef FIND_SECTOR
}

void zBspConvertFree(zBspConv* conv)
{
    zBspFree(conv->clump);
    zBspFree(conv->geoms);
    zBspFree(conv->triVerts);
    memset(conv, 0, sizeof(*conv));
}

S32 zBspConvert(const void* data, U32 size, U32 libraryID, zBspConv* out, char* err, U32 errSize)
{
    zWorld w;
    zWriter wr;
    zTriRef* tris = NULL;
    U32* matCount = NULL;
    U32* matStart = NULL;
    U16* remap = NULL;
    U32* used = NULL;
    U32 totalTris = 0, i, t;
    S32 m, s, numGeoms = 0, ok = 0;

    memset(&w, 0, sizeof(w));
    memset(&wr, 0, sizeof(wr));
    memset(out, 0, sizeof(*out));
    w.err = err;
    w.errSize = errSize;
    wr.libraryID = libraryID;

    if (!ReadWorld(&w, (const U8*)data, size))
        goto done;
    for (s = 0; s < w.numSectors; s++)
        totalTris += w.sectors[s].numTris;
    if (!totalTris) {
        Fail(&w, "the world has no triangles");
        goto done;
    }

    // triangles by material
    matCount = (U32*)zBspAlloc((w.numMats + 1) * sizeof(U32) * 2);
    tris = (zTriRef*)zBspAlloc(totalTris * sizeof(zTriRef));
    remap = (U16*)zBspAlloc(w.totalVerts * sizeof(U16));
    used = (U32*)zBspAlloc((MAX_GEOM_TRIS * 3 + 1) * sizeof(U32));
    out->triVerts = (F32*)zBspAlloc(totalTris * 9 * sizeof(F32));
    if (!matCount || !tris || !remap || !used || !out->triVerts) {
        Fail(&w, "out of memory");
        goto done;
    }
    matStart = matCount + w.numMats + 1;
    memset(matCount, 0, (w.numMats + 1) * sizeof(U32));
    memset(remap, 0xFF, w.totalVerts * sizeof(U16));
    for (s = 0; s < w.numSectors; s++) {
        for (t = 0; t < w.sectors[s].numTris; t++) {
            U32 v[3], mat;
            TriVerts(&w.sectors[s], t, v, &mat);
            matCount[mat]++;
        }
    }
    for (m = 0, i = 0; m < w.numMats; m++) {
        matStart[m] = i;
        i += matCount[m];
        numGeoms += (matCount[m] + MAX_GEOM_TRIS - 1) / MAX_GEOM_TRIS;
        matCount[m] = 0;
    }
    for (s = 0; s < w.numSectors; s++) {
        for (t = 0; t < w.sectors[s].numTris; t++) {
            U32 v[3], mat;
            TriVerts(&w.sectors[s], t, v, &mat);
            tris[matStart[mat] + matCount[mat]].sector = s;
            tris[matStart[mat] + matCount[mat]].tri = t;
            matCount[mat]++;
        }
    }
    out->geoms = (zBspGeom*)zBspAlloc(numGeoms * sizeof(zBspGeom));
    if (!out->geoms) {
        Fail(&w, "out of memory");
        goto done;
    }

    {
        U32 clump = BeginChunk(&wr, RWID_CLUMP), st, fl, gl, ext;
        S32 g = 0;
        U32 triAt = 0;

        st = BeginChunk(&wr, RWID_STRUCT);
        Put32(&wr, numGeoms); // atomics
        Put32(&wr, 0);        // lights
        Put32(&wr, 0);        // cameras
        EndChunk(&wr, st);

        fl = BeginChunk(&wr, RWID_FRAMELIST);
        st = BeginChunk(&wr, RWID_STRUCT);
        Put32(&wr, 1);
        {
            static const F32 ident[12] = { 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0 };
            for (i = 0; i < 12; i++)
                PutF32(&wr, ident[i]);
        }
        Put32(&wr, 0xFFFFFFFF); // no parent
        Put32(&wr, 0);
        EndChunk(&wr, st);
        ext = BeginChunk(&wr, RWID_EXTENSION);
        EndChunk(&wr, ext);
        EndChunk(&wr, fl);

        gl = BeginChunk(&wr, RWID_GEOMETRYLIST);
        st = BeginChunk(&wr, RWID_STRUCT);
        Put32(&wr, numGeoms);
        EndChunk(&wr, st);
        for (m = 0; m < w.numMats; m++) {
            U32 left = matCount[m], first = matStart[m];
            while (left) {
                U32 n = left > MAX_GEOM_TRIS ? MAX_GEOM_TRIS : left;
                out->geoms[g].triStart = triAt;
                WriteGeometry(&wr, &w, tris + first, n, m, remap, used, &out->geoms[g], out->triVerts + triAt * 9);
                triAt += n;
                first += n;
                left -= n;
                g++;
            }
        }
        EndChunk(&wr, gl);

        for (g = 0; g < numGeoms; g++) {
            U32 a = BeginChunk(&wr, RWID_ATOMIC);
            st = BeginChunk(&wr, RWID_STRUCT);
            Put32(&wr, 0); // frame
            Put32(&wr, g); // geometry
            Put32(&wr, 5); // collision test, render
            Put32(&wr, 0);
            EndChunk(&wr, st);
            ext = BeginChunk(&wr, RWID_EXTENSION);
            EndChunk(&wr, ext);
            EndChunk(&wr, a);
        }
        ext = BeginChunk(&wr, RWID_EXTENSION);
        EndChunk(&wr, ext);
        EndChunk(&wr, clump);
    }
    if (wr.failed) {
        Fail(&w, "out of memory");
        goto done;
    }

    out->clump = wr.buf;
    out->clumpSize = wr.size;
    wr.buf = NULL;
    out->numGeoms = numGeoms;
    out->numTris = totalTris;
    ok = 1;

done:
    zBspFree(wr.buf);
    zBspFree(tris);
    zBspFree(matCount);
    zBspFree(remap);
    zBspFree(used);
    zBspFree(w.sectors);
    zBspFree((void*)w.matChunk);
    zBspFree(w.matChunkSize);
    if (!ok)
        zBspConvertFree(out);
    return ok;
}

// ----------------------------------------------------------------------------
// The collision tree
// ----------------------------------------------------------------------------

struct zTreeBuild
{
    const F32* tv;
    S32* order;
    U8* more;
    U32* info;
    F32* value;
    S32 numBranches;
    S32 maxBranches;
};

static F32 TriMin(const F32* tv, S32 t, S32 axis)
{
    const F32* p = tv + t * 9 + axis;
    F32 m = p[0];
    if (p[3] < m)
        m = p[3];
    if (p[6] < m)
        m = p[6];
    return m;
}

static F32 TriMax(const F32* tv, S32 t, S32 axis)
{
    const F32* p = tv + t * 9 + axis;
    F32 m = p[0];
    if (p[3] > m)
        m = p[3];
    if (p[6] > m)
        m = p[6];
    return m;
}

static F32 TriMid(const F32* tv, S32 t, S32 axis)
{
    const F32* p = tv + t * 9 + axis;
    return p[0] + p[3] + p[6];
}

// Puts the k-th smallest (by centroid) at k, smaller ones before it and larger after
static void Select(const F32* tv, S32* a, S32 n, S32 k, S32 axis)
{
    S32 lo = 0, hi = n - 1;
    while (lo < hi) {
        F32 pivot = TriMid(tv, a[(lo + hi) / 2], axis);
        S32 i = lo, j = hi;
        while (i <= j) {
            while (TriMid(tv, a[i], axis) < pivot)
                i++;
            while (TriMid(tv, a[j], axis) > pivot)
                j--;
            if (i <= j) {
                S32 t = a[i];
                a[i] = a[j];
                a[j] = t;
                i++;
                j--;
            }
        }
        if (k <= j)
            hi = j;
        else if (k >= i)
            lo = i;
        else
            break;
    }
}

// Returns the node's packed (type | index << 12) for its parent
static U32 BuildNode(zTreeBuild* b, S32 first, S32 n, S32 depth)
{
    S32 i, axis = 0, branch, half;
    F32 lo[3], hi[3], lv, rv;
    U32 left, right;

    if (n <= LEAF_TRIS || depth >= MAX_DEPTH || b->numBranches >= b->maxBranches) {
        for (i = 0; i < n; i++)
            b->more[first + i] = i < n - 1;
        return 1 | ((U32)first << 12);
    }

    // split at the median along the longest side of the triangles' centroids
    for (axis = 0; axis < 3; axis++) {
        lo[axis] = 1e30f;
        hi[axis] = -1e30f;
    }
    for (i = 0; i < n; i++) {
        for (axis = 0; axis < 3; axis++) {
            F32 c = TriMid(b->tv, b->order[first + i], axis);
            if (c < lo[axis])
                lo[axis] = c;
            if (c > hi[axis])
                hi[axis] = c;
        }
    }
    axis = 0;
    if (hi[1] - lo[1] > hi[axis] - lo[axis])
        axis = 1;
    if (hi[2] - lo[2] > hi[axis] - lo[axis])
        axis = 2;
    half = n / 2;
    Select(b->tv, b->order + first, n, half, axis);

    lv = -1e30f;
    rv = 1e30f;
    for (i = 0; i < half; i++) {
        F32 m = TriMax(b->tv, b->order[first + i], axis);
        if (m > lv)
            lv = m;
    }
    for (i = half; i < n; i++) {
        F32 m = TriMin(b->tv, b->order[first + i], axis);
        if (m < rv)
            rv = m;
    }

    branch = b->numBranches++;
    left = BuildNode(b, first, half, depth + 1);
    right = BuildNode(b, first + half, n - half, depth + 1);
    b->info[branch * 2] = left | (axis * 4);
    b->info[branch * 2 + 1] = right | (axis * 4);
    b->value[branch * 2] = lv;
    b->value[branch * 2 + 1] = rv;
    return 2 | ((U32)branch << 12);
}

S32 zBspBuildCollTree(const zBspConv* conv, zBspCollTree* out)
{
    zTreeBuild b;
    S32 i, n = conv->numTris;

    memset(out, 0, sizeof(*out));
    if (n <= 0 || n >= (1 << 20))
        return 0;
    b.tv = conv->triVerts;
    b.maxBranches = n; // a tree with leaves of at least one triangle has fewer branches
    b.numBranches = 0;
    b.order = (S32*)zBspAlloc(n * sizeof(S32));
    b.more = (U8*)zBspAlloc(n);
    b.info = (U32*)zBspAlloc(b.maxBranches * 2 * sizeof(U32));
    b.value = (F32*)zBspAlloc(b.maxBranches * 2 * sizeof(F32));
    if (!b.order || !b.more || !b.info || !b.value) {
        zBspFree(b.order);
        zBspFree(b.more);
        zBspFree(b.info);
        zBspFree(b.value);
        return 0;
    }
    for (i = 0; i < n; i++)
        b.order[i] = i;
    BuildNode(&b, 0, n, 0);
    out->numBranches = b.numBranches;
    out->branchInfo = b.info;
    out->branchValue = b.value;
    out->triOrder = b.order;
    out->triMore = b.more;
    return 1;
}

void zBspCollTreeFree(zBspCollTree* tree)
{
    zBspFree(tree->branchInfo);
    zBspFree(tree->branchValue);
    zBspFree(tree->triOrder);
    zBspFree(tree->triMore);
    memset(tree, 0, sizeof(*tree));
}
