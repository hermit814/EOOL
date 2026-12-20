#include "crash/zJspBuild.h"

#include <math.h>
#include <string.h>

#define RWID_STRUCT 0x01
#define RWID_EXTENSION 0x03
#define RWID_MATERIAL 0x07
#define RWID_MATLIST 0x08
#define RWID_FRAMELIST 0x0E
#define RWID_GEOMETRY 0x0F
#define RWID_CLUMP 0x10
#define RWID_ATOMIC 0x14
#define RWID_GEOMETRYLIST 0x1A
#define RWID_BINMESH 0x50E

#define GEOM_POSITIONS 0x02
#define GEOM_TEXTURED 0x04
#define GEOM_PRELIT 0x08

#define MAX_GEOM_TRIS 21845 // keeps every vertex index (3 per triangle) in 16 bits
#define MAX_DEPTH 30
#define LEAF_TRIS 8

// ----------------------------------------------------------------------------
// The stream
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
    nb = (U8*)zJspAlloc(cap);
    if (!nb) {
        wr->failed = 1;
        return;
    }
    if (wr->buf) {
        memcpy(nb, wr->buf, wr->size);
        zJspFree(wr->buf);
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

// ----------------------------------------------------------------------------
// The clump
// ----------------------------------------------------------------------------

// One geometry: tris[0..n), each with three vertices of its own
static void WriteGeometry(zWriter* wr, const zJspTri* tris, U32 n, zJspGeom* geom, F32* triVerts)
{
    U32 i, k, at, sat;
    F32 lo[3] = { 1e30f, 1e30f, 1e30f }, hi[3] = { -1e30f, -1e30f, -1e30f }, c[3], r = 0.0f;

    geom->numVerts = n * 3;
    geom->numTris = n;
    for (k = 0; k < 3; k++)
        geom->firstVert[k] = tris[0].pos[0][k];
    for (i = 0; i < n; i++) {
        for (k = 0; k < 9; k++) {
            F32 f = tris[i].pos[k / 3][k % 3];
            triVerts[i * 9 + k] = f;
            if (f < lo[k % 3])
                lo[k % 3] = f;
            if (f > hi[k % 3])
                hi[k % 3] = f;
        }
    }
    for (k = 0; k < 3; k++)
        c[k] = (lo[k] + hi[k]) * 0.5f;
    for (i = 0; i < n * 3; i++) {
        const F32* p = tris[i / 3].pos[i % 3];
        F32 d = (p[0] - c[0]) * (p[0] - c[0]) + (p[1] - c[1]) * (p[1] - c[1]) + (p[2] - c[2]) * (p[2] - c[2]);
        if (d > r)
            r = d;
    }
    r = (F32)sqrt(r);

    at = BeginChunk(wr, RWID_GEOMETRY);
    sat = BeginChunk(wr, RWID_STRUCT);
    Put32(wr, GEOM_POSITIONS | GEOM_TEXTURED | GEOM_PRELIT | (1 << 16)); // one texture coordinate set
    Put32(wr, n);
    Put32(wr, n * 3);
    Put32(wr, 1); // morph targets
    for (i = 0; i < n * 3; i++)
        PutBytes(wr, tris[i / 3].rgba[i % 3], 4);
    for (i = 0; i < n * 3; i++) {
        PutF32(wr, tris[i / 3].uv[i % 3][0]);
        PutF32(wr, tris[i / 3].uv[i % 3][1]);
    }
    for (i = 0; i < n; i++) {
        Put32(wr, ((i * 3) << 16) | (i * 3 + 1));
        Put32(wr, ((i * 3 + 2) << 16) | 0); // material 0
    }
    PutF32(wr, c[0]);
    PutF32(wr, c[1]);
    PutF32(wr, c[2]);
    PutF32(wr, r);
    Put32(wr, 1); // has vertices
    Put32(wr, 0); // no normals
    for (i = 0; i < n * 3; i++) {
        PutF32(wr, tris[i / 3].pos[i % 3][0]);
        PutF32(wr, tris[i / 3].pos[i % 3][1]);
        PutF32(wr, tris[i / 3].pos[i % 3][2]);
    }
    EndChunk(wr, sat);

    {
        U32 ml = BeginChunk(wr, RWID_MATLIST), mst = BeginChunk(wr, RWID_STRUCT), m, ms, me;
        Put32(wr, 1);
        Put32(wr, 0xFFFFFFFF);
        EndChunk(wr, mst);
        m = BeginChunk(wr, RWID_MATERIAL);
        ms = BeginChunk(wr, RWID_STRUCT);
        Put32(wr, 0);          // flags
        Put32(wr, 0xFFFFFFFF); // white
        Put32(wr, 0);
        Put32(wr, 0);          // no texture: given once the clump is read
        PutF32(wr, 1.0f);      // ambient
        PutF32(wr, 1.0f);      // specular
        PutF32(wr, 1.0f);      // diffuse
        EndChunk(wr, ms);
        me = BeginChunk(wr, RWID_EXTENSION);
        EndChunk(wr, me);
        EndChunk(wr, m);
        EndChunk(wr, ml);
    }

    {
        U32 ext = BeginChunk(wr, RWID_EXTENSION), bm = BeginChunk(wr, RWID_BINMESH);
        Put32(wr, 0); // triangle list
        Put32(wr, 1); // meshes
        Put32(wr, n * 3);
        Put32(wr, n * 3);
        Put32(wr, 0); // material
        for (i = 0; i < n * 3; i++)
            Put32(wr, i);
        EndChunk(wr, bm);
        EndChunk(wr, ext);
    }
    EndChunk(wr, at);
}

void zJspMeshFree(zJspMesh* mesh)
{
    zJspFree(mesh->clump);
    zJspFree(mesh->geoms);
    zJspFree(mesh->triVerts);
    memset(mesh, 0, sizeof(*mesh));
}

S32 zJspBuildMesh(const zJspMat* mats, S32 numMats, U32 libraryID, zJspMesh* out)
{
    zWriter wr;
    S32 numGeoms = 0, totalTris = 0, m, g;
    U32 triAt = 0;

    memset(out, 0, sizeof(*out));
    memset(&wr, 0, sizeof(wr));
    wr.libraryID = libraryID;
    for (m = 0; m < numMats; m++) {
        if (!mats[m].numTris)
            continue;
        numGeoms += (S32)((mats[m].numTris + MAX_GEOM_TRIS - 1) / MAX_GEOM_TRIS);
        totalTris += (S32)mats[m].numTris;
    }
    if (!numGeoms)
        return 0;
    out->geoms = (zJspGeom*)zJspAlloc(numGeoms * sizeof(zJspGeom));
    out->triVerts = (F32*)zJspAlloc(totalTris * 9 * sizeof(F32));
    if (!out->geoms || !out->triVerts) {
        zJspMeshFree(out);
        return 0;
    }
    memset(out->geoms, 0, numGeoms * sizeof(zJspGeom));

    {
        U32 clump = BeginChunk(&wr, RWID_CLUMP), st, fl, gl, ext, i;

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
        g = 0;
        for (m = 0; m < numMats; m++) {
            U32 left = mats[m].numTris, first = 0;
            while (left) {
                U32 n = left > MAX_GEOM_TRIS ? MAX_GEOM_TRIS : left;
                zJspGeom* geom = &out->geoms[g];
                geom->triStart = triAt;
                geom->matIndex = (U32)m;
                geom->sortOrder = mats[m].sortOrder;
                geom->nodeFlags = mats[m].nodeFlags;
                WriteGeometry(&wr, mats[m].tris + first, n, geom, out->triVerts + triAt * 9);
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
        zJspFree(wr.buf);
        zJspMeshFree(out);
        return 0;
    }
    out->clump = wr.buf;
    out->clumpSize = wr.size;
    out->numGeoms = numGeoms;
    out->numTris = totalTris;
    return 1;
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

S32 zJspBuildCollTree(const zJspMesh* conv, zJspCollTree* out)
{
    zTreeBuild b;
    S32 i, n = conv->numTris;

    memset(out, 0, sizeof(*out));
    if (n <= 0 || n >= (1 << 20))
        return 0;
    b.tv = conv->triVerts;
    b.maxBranches = n; // a tree with leaves of at least one triangle has fewer branches
    b.numBranches = 0;
    b.order = (S32*)zJspAlloc(n * sizeof(S32));
    b.more = (U8*)zJspAlloc(n);
    b.info = (U32*)zJspAlloc(b.maxBranches * 2 * sizeof(U32));
    b.value = (F32*)zJspAlloc(b.maxBranches * 2 * sizeof(F32));
    if (!b.order || !b.more || !b.info || !b.value) {
        zJspFree(b.order);
        zJspFree(b.more);
        zJspFree(b.info);
        zJspFree(b.value);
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

void zJspCollTreeFree(zJspCollTree* tree)
{
    zJspFree(tree->branchInfo);
    zJspFree(tree->branchValue);
    zJspFree(tree->triOrder);
    zJspFree(tree->triMore);
    memset(tree, 0, sizeof(*tree));
}
