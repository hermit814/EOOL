#ifndef XSPLINEASSET_H
#define XSPLINEASSET_H

#include "xBaseAsset.h"
#include "xMath3.h"

#if RAT || ROTU
#define NURBS_CONST const // ALIAS (evilengine)
#else
namespace x
{
    class NURBS;
}
#define xNurbs x::NURBS // ALIAS (evilengine)
#define NURBS_CONST // ALIAS (evilengine)
#endif

class xNurbs : public xBaseAsset
{
    friend void* Spline_Read(void*, U32, void* indata, U32 insize, U32* outsize);

    S32 degree;
    S32 knotMaxIndex;
    S32 controlMaxIndex;
    F32* knot;
    xVec3* control;

public:
    F32 approximate_length(S32 divisions) NURBS_CONST;
    S32 find_span(F32 u) NURBS_CONST;
    void find_basis_functions(F32 u, S32 i, F32* N) NURBS_CONST;
    void find_derivative_basis_functions(F32 u, S32 i, S32 order, F32 ders[5][5]) NURBS_CONST;
    F32 start() NURBS_CONST;
    F32 end() NURBS_CONST;
#if !RAT
    xVec3 evaluate(F32 u) NURBS_CONST;
#endif
    void evaluate(F32 u, xVec3& point) NURBS_CONST;
    xVec3 evaluate(F32 u, S32 d) NURBS_CONST;
    void evaluate(F32 u, S32 d, xVec3& point) NURBS_CONST;
    xVec3 project_point(const xVec3& point, F32* u, F32* distance, F32 guess) NURBS_CONST;
#if RAT || ROTU
    xNurbs(S32 degree, S32 knot_count, xVec3* control, F32* knot); // UNUSED
#else
    NURBS(S32 degree, S32 knot_count, xVec3* control, F32* knot);
#endif
#if RAT
    void getBoundBox(xBox& box) NURBS_CONST;
    void AddCrossSectionPos(xVec3& lastPos, xVec3& centerLinePos, F32 halfWidth) NURBS_CONST;
    void DrawCrossSection(S32 segments, F32 width) NURBS_CONST;
#endif
#if DEBUG || RELEASE
    void Draw(S32 segments) NURBS_CONST; // UNUSED
#endif
    U8 circle_intersect(F32& intersect_u, xVec3& intersect_vec, F32 begin_u, F32 end_u, const xVec3& circle_center, F32 circle_radius) NURBS_CONST;
    bool advance_u(F32 start_u, F32 distance, bool forward, F32& new_u) NURBS_CONST;

    S32 numKnots() NURBS_CONST
    {
        return knotMaxIndex + 1;
    }
};

#endif
