#include "xCommon.h"
#include "crash/zDebugView.h"

#include "iModel.h"
#include "xLightKit.h"
#include "xMath3.h"
#include "xModel.h"
#include "zGlobals.h"

#include <rwcore.h>
#include <rpworld.h>
#include <rphanim.h>
#include <string.h>

U32 gDebugViewFlags;
S32 gDebugViewMaterial;

static xModelInstance* sViewer;

#define DV_LINE_VERTS 2048
#define DV_MAX_VERTS 6000      // models with more vertices get no wireframe or normals
#define DV_MAX_GAMEPLAY 384    // models remembered for the gameplay displays each frame
#define DV_MAX_MATERIALS 64    // per atomic, for untextured drawing

static RwIm3DVertex sLines[DV_LINE_VERTS];
static S32 sLineCount;
static xVec3 sPosA[DV_MAX_VERTS];
static xVec3 sPosB[DV_MAX_VERTS];

static xModelInstance* sDrawn[DV_MAX_GAMEPLAY];
static S32 sDrawnCount;
static zDebugViewStats sLastStats;

// ----------------------------------------------------------------------------
// Lines
// ----------------------------------------------------------------------------

static void Flush()
{
    if (!sLineCount)
        return;
    if (RwIm3DTransform(sLines, sLineCount, NULL, rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA)) {
        RwIm3DRenderPrimitive(rwPRIMTYPELINELIST);
        RwIm3DEnd();
    }
    sLineCount = 0;
}

static void Line(const xVec3* a, const xVec3* b, U8 r, U8 g, U8 bl, U8 al)
{
    RwIm3DVertex* v;
    if (sLineCount + 2 > DV_LINE_VERTS)
        Flush();
    v = &sLines[sLineCount++];
    RwIm3DVertexSetPos(v, a->x, a->y, a->z);
    RwIm3DVertexSetRGBA(v, r, g, bl, al);
    v = &sLines[sLineCount++];
    RwIm3DVertexSetPos(v, b->x, b->y, b->z);
    RwIm3DVertexSetRGBA(v, r, g, bl, al);
}

static void BeginLines()
{
    sLineCount = 0;
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE); // drawn over the models
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
}

static void EndLines()
{
    Flush();
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
}

// p by a matrix
static void Xform(const RwMatrix* m, const xVec3* p, xVec3* out)
{
    F32 x = p->x, y = p->y, z = p->z;
    out->x = m->right.x * x + m->up.x * y + m->at.x * z + m->pos.x;
    out->y = m->right.y * x + m->up.y * y + m->at.y * z + m->pos.y;
    out->z = m->right.z * x + m->up.z * y + m->at.z * z + m->pos.z;
}

static void Axes(const RwMatrix* m, F32 len)
{
    xVec3 o, e;
    o.x = m->pos.x;
    o.y = m->pos.y;
    o.z = m->pos.z;
    e.x = o.x + m->right.x * len;
    e.y = o.y + m->right.y * len;
    e.z = o.z + m->right.z * len;
    Line(&o, &e, 255, 40, 40, 255);
    e.x = o.x + m->up.x * len;
    e.y = o.y + m->up.y * len;
    e.z = o.z + m->up.z * len;
    Line(&o, &e, 40, 255, 40, 255);
    e.x = o.x + m->at.x * len;
    e.y = o.y + m->at.y * len;
    e.z = o.z + m->at.z * len;
    Line(&o, &e, 60, 120, 255, 255);
}

static void Circle(const xVec3* c, F32 r, S32 plane, U8 cr, U8 cg, U8 cb)
{
    const S32 n = 24;
    xVec3 prev, cur;
    S32 i;
    for (i = 0; i <= n; i++) {
        F32 a = 2.0f * 3.14159265f * i / n, s = isin(a) * r, k = icos(a) * r;
        cur = *c;
        if (plane == 0) {
            cur.x += k;
            cur.y += s;
        } else if (plane == 1) {
            cur.y += k;
            cur.z += s;
        } else {
            cur.x += k;
            cur.z += s;
        }
        if (i)
            Line(&prev, &cur, cr, cg, cb, 255);
        prev = cur;
    }
}

static void Box(const xVec3* lo, const xVec3* hi, U8 r, U8 g, U8 b)
{
    xVec3 c[8];
    S32 i;
    static const U8 e[12][2] = { { 0, 1 }, { 1, 3 }, { 3, 2 }, { 2, 0 }, { 4, 5 }, { 5, 7 },
                                 { 7, 6 }, { 6, 4 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };
    for (i = 0; i < 8; i++) {
        c[i].x = i & 1 ? hi->x : lo->x;
        c[i].y = i & 2 ? hi->y : lo->y;
        c[i].z = i & 4 ? hi->z : lo->z;
    }
    for (i = 0; i < 12; i++)
        Line(&c[e[i][0]], &c[e[i][1]], r, g, b, 255);
}

// ----------------------------------------------------------------------------
// One atomic's displays
// ----------------------------------------------------------------------------

static RpGeometry* Geometry(xModelInstance* m)
{
    return (m && m->Data) ? RpAtomicGetGeometry(m->Data) : NULL;
}

// The atomic's vertices where they're drawn (skinned ones posed) into sPosA
static S32 EvalVerts(xModelInstance* m)
{
    RpGeometry* g = Geometry(m);
    if (!g || !m->Mat || g->numVertices <= 0 || g->numVertices > DV_MAX_VERTS)
        return 0;
    return (S32)iModelVertEval(m->Data, 0, g->numVertices, m->Mat, NULL, sPosA);
}

// The first material of this atomic in the chain's count
static S32 MaterialBase(xModelInstance* chain, xModelInstance* m)
{
    S32 base = 0;
    for (; chain && chain != m; chain = chain->Next) {
        RpGeometry* g = Geometry(chain);
        if (g)
            base += g->matList.numMaterials;
    }
    return chain ? base : -1;
}

static void DrawAtomic(xModelInstance* m, xModelInstance* chain, U32 flags, F32 scale)
{
    RpGeometry* g = Geometry(m);
    S32 nv = 0, i, k, highlight = -1;

    if (!g || !m->Mat)
        return;
    if ((flags & DV_HIGHLIGHT) && chain) {
        S32 base = MaterialBase(chain, m);
        if (base >= 0 && gDebugViewMaterial >= base && gDebugViewMaterial < base + g->matList.numMaterials)
            highlight = gDebugViewMaterial - base;
    }
    if (flags & (DV_WIREFRAME | DV_NORMALS | DV_BOUNDS) || highlight >= 0)
        nv = EvalVerts(m);

    // wireframe, and the highlighted material's triangles
    if (nv && g->triangles && ((flags & DV_WIREFRAME) || highlight >= 0)) {
        for (i = 0; i < g->numTriangles; i++) {
            const RpTriangle* t = &g->triangles[i];
            S32 hl = t->matIndex == highlight;
            if (!(flags & DV_WIREFRAME) && !hl)
                continue;
            for (k = 0; k < 3; k++) {
                const xVec3* a = &sPosA[t->vertIndex[k]];
                const xVec3* b = &sPosA[t->vertIndex[(k + 1) % 3]];
                if (hl)
                    Line(a, b, 255, 230, 40, 255);
                else
                    Line(a, b, 220, 220, 230, 160);
            }
        }
    }

    // normals: from each vertex along its normal (posed like the vertex)
    if (nv && (flags & DV_NORMALS) && g->morphTarget && g->morphTarget[0].normals && g->morphTarget[0].verts) {
        const RwV3d* v = g->morphTarget[0].verts;
        const RwV3d* n = g->morphTarget[0].normals;
        F32 len = g->morphTarget[0].boundingSphere.radius * 0.08f;
        if (len <= 0.0f)
            len = 0.05f;
        for (i = 0; i < nv; i++) {
            sPosB[i].x = v[i].x + n[i].x * len;
            sPosB[i].y = v[i].y + n[i].y * len;
            sPosB[i].z = v[i].z + n[i].z * len;
        }
        iModelVertEval(m->Data, 0, nv, m->Mat, sPosB, sPosB);
        for (i = 0; i < nv; i++)
            Line(&sPosA[i], &sPosB[i], 60, 230, 255, 255);
    }

    // bounds: the atomic's bounding sphere, and the box around its vertices as drawn
    if (flags & DV_BOUNDS) {
        if (g->morphTarget) {
            const RwSphere* s = &g->morphTarget[0].boundingSphere;
            xVec3 c, ax;
            F32 r;
            c.x = s->center.x;
            c.y = s->center.y;
            c.z = s->center.z;
            Xform(m->Mat, &c, &c);
            ax.x = m->Mat->right.x;
            ax.y = m->Mat->right.y;
            ax.z = m->Mat->right.z;
            r = s->radius * xsqrt(ax.x * ax.x + ax.y * ax.y + ax.z * ax.z);
            Circle(&c, r, 0, 80, 255, 80);
            Circle(&c, r, 1, 80, 255, 80);
            Circle(&c, r, 2, 80, 255, 80);
        }
        if (nv) {
            xVec3 lo = sPosA[0], hi = sPosA[0];
            for (i = 1; i < nv; i++) {
                if (sPosA[i].x < lo.x) lo.x = sPosA[i].x;
                if (sPosA[i].y < lo.y) lo.y = sPosA[i].y;
                if (sPosA[i].z < lo.z) lo.z = sPosA[i].z;
                if (sPosA[i].x > hi.x) hi.x = sPosA[i].x;
                if (sPosA[i].y > hi.y) hi.y = sPosA[i].y;
                if (sPosA[i].z > hi.z) hi.z = sPosA[i].z;
            }
            Box(&lo, &hi, 255, 160, 40);
        }
    }

    // skeleton: each bone to its parent, and its axes (when the bone matrices are posed)
    if ((flags & DV_SKELETON) && m->BoneCount && (m->Anim || chain)) {
        RpHAnimHierarchy* h = iModelGetHierarchy(m->Data);
        if (h && h->numNodes > 0 && h->numNodes <= m->BoneCount) {
            S32 stack[64], top = 0, parent = -1;
            xVec3 pos[256];
            S32 nn = h->numNodes > 256 ? 256 : h->numNodes;
            for (i = 0; i < nn; i++) {
                RwMatrix w;
                xVec3 o;
                o.x = m->Mat[1 + i].pos.x;
                o.y = m->Mat[1 + i].pos.y;
                o.z = m->Mat[1 + i].pos.z;
                Xform(m->Mat, &o, &pos[i]);
                if (parent >= 0)
                    Line(&pos[parent], &pos[i], 255, 80, 255, 255);
                // the joint's axes, in the world
                xMat4x3Mul((xMat4x3*)&w, (const xMat4x3*)&m->Mat[1 + i], (const xMat4x3*)m->Mat);
                Axes(&w, scale * 0.04f);
                // the hierarchy's push / pop flags give each next node's parent
                if (h->pNodeInfo[i].flags & rpHANIMPUSHPARENTMATRIX) {
                    if (top < 64)
                        stack[top++] = parent;
                }
                if (h->pNodeInfo[i].flags & rpHANIMPOPPARENTMATRIX)
                    parent = top > 0 ? stack[--top] : -1;
                else
                    parent = i;
            }
        }
    }

    // the atomic's frame axes
    if (flags & DV_AXES)
        Axes(m->Mat, scale * 0.25f);
}

static F32 ChainScale(xModelInstance* m)
{
    RpGeometry* g = Geometry(m);
    F32 r = (g && g->morphTarget) ? g->morphTarget[0].boundingSphere.radius : 1.0f;
    if (m->Mat) {
        F32 s = xsqrt(m->Mat->right.x * m->Mat->right.x + m->Mat->right.y * m->Mat->right.y +
                      m->Mat->right.z * m->Mat->right.z);
        r *= s;
    }
    return r > 0.0f ? r : 1.0f;
}

void zDebugView_DrawChain(xModelInstance* model)
{
    xModelInstance* m;
    U32 flags = gDebugViewFlags & ~DV_GAMEPLAY;
    if (!model || !(flags & (DV_WIREFRAME | DV_BOUNDS | DV_NORMALS | DV_SKELETON | DV_AXES | DV_HIGHLIGHT)))
        return;
    BeginLines();
    for (m = model; m; m = m->Next)
        DrawAtomic(m, model, flags, ChainScale(model));
    EndLines();
}

void zDebugView_DrawGameplay()
{
    S32 i;
    U32 flags = gDebugViewFlags & ~(DV_GAMEPLAY | DV_HIGHLIGHT);

    // the counts of what was drawn
    memset(&sLastStats, 0, sizeof(sLastStats));
    for (i = 0; i < sDrawnCount; i++) {
        RpGeometry* g = Geometry(sDrawn[i]);
        sLastStats.atomics++;
        if (!sDrawn[i]->Parent)
            sLastStats.models++;
        if (g) {
            sLastStats.vertices += g->numVertices;
            sLastStats.triangles += g->numTriangles;
            sLastStats.materials += g->matList.numMaterials;
        }
        sLastStats.bones += sDrawn[i]->BoneCount;
    }

    if (sDrawnCount && (gDebugViewFlags & DV_GAMEPLAY) &&
        (flags & (DV_WIREFRAME | DV_BOUNDS | DV_NORMALS | DV_SKELETON | DV_AXES))) {
        BeginLines();
        for (i = 0; i < sDrawnCount; i++)
            DrawAtomic(sDrawn[i], NULL, flags, ChainScale(sDrawn[i]));
        EndLines();
    }
    sDrawnCount = 0;
}

void zDebugView_GetStats(xModelInstance* model, zDebugViewStats* stats)
{
    xModelInstance* m;
    if (!model) {
        *stats = sLastStats;
        return;
    }
    memset(stats, 0, sizeof(*stats));
    stats->models = 1;
    for (m = model; m; m = m->Next) {
        RpGeometry* g = Geometry(m);
        stats->atomics++;
        if (g) {
            stats->vertices += g->numVertices;
            stats->triangles += g->numTriangles;
            stats->materials += g->matList.numMaterials;
        }
    }
    stats->bones = model->BoneCount;
}

S32 zDebugView_MaterialCount(xModelInstance* model)
{
    S32 n = 0;
    for (; model; model = model->Next) {
        RpGeometry* g = Geometry(model);
        if (g)
            n += g->matList.numMaterials;
    }
    return n;
}

// ----------------------------------------------------------------------------
// Drawing changes, around each model's render
// ----------------------------------------------------------------------------

void zDebugView_SetViewerModel(xModelInstance* model)
{
    sViewer = model;
}

static S32 InViewer(xModelInstance* m)
{
    xModelInstance* c;
    for (c = sViewer; c; c = c->Next) {
        if (c == m)
            return 1;
    }
    return 0;
}

// Whether the displays apply to this model: the viewer's while it's open, every model in
// gameplay (when that's on)
static S32 Applies(xModelInstance* m)
{
    if (sViewer)
        return InViewer(m);
    return (gDebugViewFlags & DV_GAMEPLAY) != 0;
}

static RwTexture* sSavedTex[DV_MAX_MATERIALS];
static RwRGBA sSavedColor;
static RpMaterial* sTinted;
static S32 sStripped;
static S32 sLit;

// A light kit of one white ambient light: everything at its full color
static xLightKit* FullBright()
{
    static struct
    {
        xLightKit kit;
        xLightKitLight light;
    } sKit;
    static xLightKit* sPrepared;
    if (!sPrepared) {
        memset(&sKit, 0, sizeof(sKit));
        sKit.kit.tagID = 'LKIT';
        sKit.kit.lightCount = 1;
        sKit.light.type = 1; // ambient
        sKit.light.color.red = sKit.light.color.green = sKit.light.color.blue = sKit.light.color.alpha = 1.0f;
        sPrepared = xLightKit_Prepare(&sKit);
    }
    return sPrepared;
}

void zDebugView_ModelPreRender(xModelInstance* m)
{
    RpGeometry* g;
    S32 i;

    sStripped = 0;
    sTinted = NULL;
    sLit = 0;
    if (!gDebugViewFlags || !Applies(m) || !(g = Geometry(m)))
        return;

    // remembered for the gameplay displays
    if (!sViewer && sDrawnCount < DV_MAX_GAMEPLAY) {
        for (i = 0; i < sDrawnCount && sDrawn[i] != m; i++) {
        }
        if (i == sDrawnCount)
            sDrawn[sDrawnCount++] = m;
    }

    if ((gDebugViewFlags & DV_NOTEXTURES) && g->matList.numMaterials <= DV_MAX_MATERIALS) {
        for (i = 0; i < g->matList.numMaterials; i++) {
            sSavedTex[i] = g->matList.materials[i]->texture;
            g->matList.materials[i]->texture = NULL;
        }
        sStripped = 1;
    }
    if ((gDebugViewFlags & DV_HIGHLIGHT) && sViewer) {
        S32 base = MaterialBase(sViewer, m);
        if (base >= 0 && gDebugViewMaterial >= base && gDebugViewMaterial < base + g->matList.numMaterials) {
            sTinted = g->matList.materials[gDebugViewMaterial - base];
            sSavedColor = sTinted->color;
            sTinted->color.red = 255;
            sTinted->color.green = 230;
            sTinted->color.blue = 40;
        }
    }
    if ((gDebugViewFlags & DV_FULLBRIGHT) && FullBright() && xglobals->currWorld) {
        xLightKit_Enable(FullBright(), xglobals->currWorld);
        sLit = 1;
    }
}

void zDebugView_ModelPostRender(xModelInstance* m)
{
    RpGeometry* g = Geometry(m);
    S32 i;

    if (sStripped && g) {
        for (i = 0; i < g->matList.numMaterials && i < DV_MAX_MATERIALS; i++)
            g->matList.materials[i]->texture = sSavedTex[i];
    }
    if (sTinted)
        sTinted->color = sSavedColor;
    if (sLit && xglobals->currWorld)
        xLightKit_Enable(*m, xglobals->currWorld); // its own lighting again
    sStripped = 0;
    sTinted = NULL;
    sLit = 0;
}
