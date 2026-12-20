#include "xCommon.h"
#include "xSplineAsset.h"

#include "xString.h"
#if RAT
#include "xRenderState.h"
#endif

#include "decomp.h"

#define MAX_DEPTH ((U32)10) // GUESSED NAME

#if RAT
const S32 NURBS_DRAW_MAX = 256;
#endif

F32 xNurbs::approximate_length(S32 divisions) NURBS_CONST
{
    F32 division_size = (end() - start()) / divisions;
    F32 length = 0.0f;

#if RAT
    xVec3 last_point;
    evaluate(start(), last_point);
#else
    xVec3 last_point = evaluate(start());
#endif

    for (F32 t = division_size + start(); t <= end(); t += division_size) {
#if RAT
        xVec3 point;
        evaluate(t, point);
#else
        xVec3 point = evaluate(t);
#endif
#if RAT || ROTU
        length += point.Distance(last_point);
#else
        length += (point - last_point).length();
#endif
        last_point = point;
    }

    return length;
}
S32 xNurbs::find_span(F32 u) NURBS_CONST
{
    if (u == knot[controlMaxIndex + 1]) {
        return controlMaxIndex;
    }
    S32 low = degree;
    S32 high = controlMaxIndex + 1;
    S32 mid = (low + high) / 2;

    while (u < knot[mid] || u >= knot[mid + 1]) {
        if (u < knot[mid]) {
#if !IN_JUL19
            if (high <= mid)
                break;
#endif
            high = mid;
        } else {
#if !IN_JUL19
            if (low >= mid)
                break;
#endif
            low = mid;
        }
        mid = (low + high) / 2;
    }

    return mid;
}
#if !DEBUG
DECOMP_FORCEFLOAT(0.5f)
#endif
static const S32 MAX_DEGREE = 4;
void xNurbs::find_basis_functions(F32 u, S32 i, F32* N) NURBS_CONST
{
    N[0] = 1.0f;

    xASSERT_L(91, degree <= MAX_DEGREE);

    F32 left[5], right[5];
    for (S32 j = 1; j <= degree; j++) {
        left[j] = u - knot[i + 1 - j];
        right[j] = knot[i + j] - u;
        F32 saved = 0.0f;
        for (S32 r = 0; r < j; r++) {
            F32 temp = N[r] / (right[r + 1] + left[j - r]);
            N[r] = temp * right[r + 1] + saved;
            saved = temp * left[j - r];
        }
        N[j] = saved;
    }
}
void xNurbs::find_derivative_basis_functions(F32 u, S32 i, S32 order, F32 ders[5][5]) NURBS_CONST
{
    // My brain hurts.

    xASSERT_L(119, degree <= MAX_DEGREE);

    F32 ndu[5][5];
    ndu[0][0] = 1.0f;

    F32 left[5], right[5];
    S32 j;
    for (j = 1; j <= degree; j++) {
        left[j] = u - knot[i + 1 - j];
        right[j] = knot[i + j] - u;
        F32 saved = 0.0f;
        for (S32 r = 0; r < j; r++) {
            ndu[j][r] = right[r + 1] + left[j - r];
            F32 temp = ndu[r][j - 1] / ndu[j][r];
            ndu[r][j] = temp * right[r + 1] + saved;
            saved = temp * left[j - r];
        }
        ndu[j][j] = saved;
    }
    for (j = 0; j <= degree; j++) {
        ders[0][j] = ndu[j][degree];
    }

    F32 a[2][5];
    S32 r;
    for (r = 0; r <= degree; r++) {
        S32 s1 = 0, s2 = 1;
        a[0][0] = 1.0f;
        for (S32 k = 1; k <= order; k++) {
            F32 d = 0.0f;
            S32 rk = r - k;
            S32 pk = degree - k;
            if (r >= k) {
                a[s2][0] = a[s1][0] / ndu[pk + 1][rk];
                d = a[s2][0] * ndu[rk][pk];
            }
            S32 j1, j2;
            if (rk >= -1)
                j1 = 1;
            else
                j1 = -rk;
            if (r - 1 <= pk)
                j2 = k - 1;
            else
                j2 = degree - r;
            for (S32 j = j1; j <= j2; j++) {
                a[s2][j] = (a[s1][j] - a[s1][j - 1]) / ndu[pk + 1][rk + j];
                d += a[s2][j] * ndu[rk + j][pk];
            }
            if (r <= pk) {
                a[s2][k] = -a[s1][k - 1] / ndu[pk + 1][r];
                d += a[s2][k] * ndu[r][pk];
            }
            ders[k][r] = d;

            S32 temp = s1;
            s1 = s2;
            s2 = temp;
        }
    }

    r = degree;
    for (S32 k = 1; k <= order; k++) {
        for (S32 j = 0; j <= degree; j++) {
            ders[k][j] *= r;
        }
        r *= degree - k;
    }
}
F32 xNurbs::start() NURBS_CONST
{
    return knot[degree];
}
F32 xNurbs::end() NURBS_CONST
{
    return knot[controlMaxIndex + 1];
}

#if !RAT
xVec3 xNurbs::evaluate(F32 u) NURBS_CONST
{
    xVec3 point;
    evaluate(u, point);
    return point;
}
#endif

void xNurbs::evaluate(F32 u, xVec3& point) NURBS_CONST
{
    xASSERT_L(222, (u >= start()) && (u <= end()));

    S32 span = find_span(u);
    F32 N[5];
    find_basis_functions(u, span, N);

    point = xVec3::m_Null;
    for (S32 i = 0; i <= degree; i++) {
        xVEC3ADDSCALETO(point, control[span - degree + i], N[i]);
    }
}

xVec3 xNurbs::evaluate(F32 u, S32 d) NURBS_CONST
{
    xVec3 point;
    evaluate(u, d, point);
    return point;
}

void xNurbs::evaluate(F32 u, S32 d, xVec3& point) NURBS_CONST
{
#if !IN_JUL19
    u = CLAMP(u, start(), end());
#endif
    point = xVec3::m_Null;

    if (d > degree) {
        return;
    }

    S32 span = find_span(u);
    F32 ders[5][5];
    find_derivative_basis_functions(u, span, d, ders);

    for (S32 j = 0; j <= degree; j++) {
        xVEC3ADDSCALETO(point, control[span - degree + j], ders[d][j]);
    }
}

xVec3 xNurbs::project_point(const xVec3& point, F32* u, F32* distance, F32 guess) NURBS_CONST
{
    F32 length2;
    xVec3 curve_point = { 0.0f, 0.0f, 0.0f };

#if IN_JUL19
    if (guess == HUGE) {
#else
    if (guess > HUGE/2) {
#endif
#if RAT || ROTU
        F32 interval_distance = 0.05f * (end() - start());
#else
        F32 interval_distance = 5.0f;
#endif
        length2 = HUGE;

        for (F32 u = start(); u <= end(); u += interval_distance) {
#if IN_JUL19
            xVec3 test_point = evaluate(u);
#else
            xVec3 test_point;
            evaluate(u, test_point);
#endif
#if RAT || ROTU
            F32 test_length2 = point.Distance2(test_point);
#else
            F32 test_length2 = (point - test_point).length2();
#endif
            if (test_length2 < length2) {
                length2 = test_length2;
                guess = u;
                curve_point = test_point;
            }
        }

        xASSERT_L(315, (guess >= start()) && (guess <= end()));
    } else {
#if IN_JUL19
        curve_point = evaluate(guess);
#else
        evaluate(guess, curve_point);
#endif
#if RAT || ROTU
        length2 = point.Distance2(curve_point);
#else
        length2 = (point - curve_point).length2();
#endif
    }

#if RAT
    F32 minLength2 = length2;
    F32 minU = guess;
    xVec3 minPoint = curve_point;
#endif

    for (S32 depth = 0; depth < MAX_DEPTH; depth++) {
        if (length2 < 0.01f) {
#if RAT
            if (u)
                *u = minU;
            if (distance) {
                *distance = xsqrt(minLength2);
            }
            return minPoint;
#else
            if (u)
                *u = guess;
            if (distance) {
                *distance = xsqrt(length2);
            }
            return curve_point;
#endif
        }

#if IN_JUL19
        // 1.5550884f = 90deg - 0.9deg
        F32 max_cos = icos(M_PI_2 - DEG2RAD(0.9f));
        xVec3 point_to_curve = curve_point - point;
        xVec3 curve_tangent = evaluate(guess, 1);

        if (xabs(curve_tangent.dot(point_to_curve) / (point_to_curve.length() * curve_tangent.length())) < max_cos) {
#else
        xVec3 point_to_curve = {
            curve_point.x - point.x,
            curve_point.y - point.y,
            curve_point.z - point.z
        };
        xVec3 curve_tangent;
        evaluate(guess, 1, curve_tangent);

        // 0.015707318f = sin(0.9deg)
        if (xabs(curve_tangent.dot(point_to_curve)) <
            0.015707318f * xabs(point_to_curve.length() * curve_tangent.length())) {
#endif
#if RAT
            if (u)
                *u = minU;
            if (distance) {
                *distance = xsqrt(minLength2);
            }
            return minPoint;
#else
            if (u)
                *u = guess;
            if (distance) {
                *distance = xsqrt(length2);
            }
            return curve_point;
#endif
        }

#if IN_JUL19
        xVec3 curve_2nd_derivative = evaluate(guess, 2);
#else
        xVec3 curve_2nd_derivative;
        evaluate(guess, 2, curve_2nd_derivative);
#endif

        F32 last_guess = guess;
        F32 denom = curve_2nd_derivative.dot(point_to_curve) + curve_tangent.length2();
#if RAT
        if (xabs(denom) < 0.25f) {
            denom = 1.0f;
        }

        guess -= curve_tangent.dot(point_to_curve) / denom;
#else
        if (denom < 0.25f) {
#if IN_JUL19
            guess += curve_tangent.dot(point - curve_point);
#else
            guess += curve_tangent.x * (point.x - curve_point.x) +
                     curve_tangent.y * (point.y - curve_point.y) +
                     curve_tangent.z * (point.z - curve_point.z);
#endif
        } else {
            guess -= curve_tangent.dot(point_to_curve) / denom;
        }
#endif
        guess = CLAMP(guess, start(), end());

#if IN_JUL19
        curve_point = evaluate(guess);
#else
        evaluate(guess, curve_point);
#endif

#if RAT
        length2 = curve_point.Distance2(point);
        if (length2 <= minLength2) {
            minLength2 = length2;
            minPoint = curve_point;
            minU = guess;
        }

        if (xsqr(guess - last_guess) * curve_tangent.length2() < xsqr(0.01f)) {
            if (u)
                *u = minU;
            if (distance) {
                *distance = xsqrt(minLength2);
            }
            return minPoint;
        }
#else
        if (xabs(last_guess - guess) < 0.05f) {
            if (u)
                *u = guess;
            if (distance) {
                *distance = xsqrt(length2);
            }
            return curve_point;
        }
#endif
    }

    if (u)
        *u = guess;
    if (distance) {
        *distance = xsqrt(length2);
    }
    return curve_point;
}

#if RAT || ROTU
xNurbs::xNurbs(S32 degree, S32 knot_count, xVec3* control, F32* knot)
#else
xNurbs::NURBS(S32 degree, S32 knot_count, xVec3* control, F32* knot)
#endif
    : degree(degree), knotMaxIndex(knot_count - 1), controlMaxIndex(knotMaxIndex - degree - 1), knot(knot), control(control)
{
}

#if RAT
void xNurbs::getBoundBox(xBox& box) NURBS_CONST
{
    box.upper = box.lower = control[0];
    for (S32 i = 1; i <= controlMaxIndex; i++) {
        iBoxBoundVec(&box, &box, &control[i]);
    }
}

static RwIm3DVertex gSectionVerts[NURBS_DRAW_MAX];
static S32 gTotalSectionVerts;

void xNurbs::AddCrossSectionPos(xVec3& lastPos, xVec3& centerLinePos, F32 halfWidth) NURBS_CONST
{
    xASSERT_ONCE_L(454, (gTotalSectionVerts+2) <= NURBS_DRAW_MAX && "Tight rope is too large to draw!?!?");

    xVec3 dirVec;
    dirVec.Sub(centerLinePos, lastPos);
    F32 rx = dirVec.x, rz = dirVec.z;
    dirVec.x = rz;
    dirVec.z = -rx;

    xVec3 posLeft = centerLinePos;
    xVec3 posRight = posLeft;

    dirVec *= halfWidth;
    posLeft -= dirVec;
    posRight += dirVec;

    RwIm3DVertex* vp = gSectionVerts + gTotalSectionVerts;

    RwIm3DVertexSetPos(vp, posLeft.x, posLeft.y, posLeft.z);
    RwIm3DVertexSetRGBA(vp, 255, 255, 128, 255);
    RwIm3DVertexSetNormal(vp, 0.0f, 1.0f, 0.0f);
    RwIm3DVertexSetUV(vp, 0.0f, 0.0f);

    RwIm3DVertexSetPos(vp + 1, posRight.x, posRight.y, posRight.z);
    RwIm3DVertexSetRGBA(vp + 1, 255, 255, 128, 255);
    RwIm3DVertexSetNormal(vp + 1, 0.0f, 1.0f, 0.0f);
    RwIm3DVertexSetUV(vp + 1, 1.0f, 0.0f);

    gTotalSectionVerts += 2;
}

void xNurbs::DrawCrossSection(S32 segments, F32 width) NURBS_CONST
{
    gTotalSectionVerts = 0;

    F32 increment;
    F32 fstart = start();
    F32 fend = end();
    if (segments < 0) {
        increment = 0.05f;
    } else {
        increment = (fend - fstart) / segments;
    }

    xMat3x3 rotMat;
    xMat3x3Identity(&rotMat);

    F32 halfWidth = 0.5f * width;
    xVec3 centerLinePos;
    evaluate(fstart, centerLinePos);
    xVec3 lastPos = centerLinePos;
    AddCrossSectionPos(lastPos, centerLinePos, halfWidth);

    for (F32 curr = fstart + increment; curr <= fend; curr += increment) {
        evaluate(curr, centerLinePos);
        AddCrossSectionPos(lastPos, centerLinePos, halfWidth);
        lastPos = centerLinePos;
    }

    RwBlendFunction srcBlend, destBlend;
    xRenderStateBlendModesGet(&srcBlend, &destBlend);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)NULL);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
    xRenderStateBlendAndZModesSet(rwBLENDONE, rwBLENDZERO, TRUE, TRUE);

    RwIm3DTransform(gSectionVerts, gTotalSectionVerts, NULL, rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
    RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
    RwIm3DEnd();

    xRenderStateBlendAndZModesSet(srcBlend, destBlend, TRUE, TRUE);
}
#endif

namespace {

struct search_end
{
    F32 u;
    xVec3 pos;
    F32 dist_to_circle;
};

void VerifyBounds(NURBS_CONST xNurbs* curve, F32& begin_u, F32& end_u)
{
    if (begin_u > end_u) {
        F32 temp = begin_u;
        begin_u = end_u;
        end_u = temp;
    }

    if (begin_u < curve->start()) {
        begin_u = curve->start();
    }

    if (end_u > curve->end()) {
        end_u = curve->end();
    }
}

U8 BothEndsOutside(NURBS_CONST xNurbs* curve, search_end& begin, search_end& end, const xVec3& circle_center, F32 circle_radius, F32& intersect_u, xVec3& intersect_vec)
{
    F32 middle_u = begin.u + 0.5f * (end.u - begin.u);

    if (curve->circle_intersect(intersect_u, intersect_vec, begin.u, middle_u, circle_center, circle_radius) == 1) {
        return 1;
    }

    return curve->circle_intersect(intersect_u, intersect_vec, middle_u, end.u, circle_center, circle_radius) == 1;
}

void GetNewGuess(NURBS_CONST xNurbs* curve, search_end* inside, search_end* outside, const xVec3& circle_center, F32 circle_radius, search_end* guess)
{
    guess->u = inside->u + (outside->u - inside->u) * (circle_radius - inside->dist_to_circle) /
                               (outside->dist_to_circle - inside->dist_to_circle);
    curve->evaluate(guess->u, guess->pos);
    xVec3 to_guess;
    to_guess.x = guess->pos.x - circle_center.x;
    to_guess.y = guess->pos.y - circle_center.y;
    to_guess.z = guess->pos.z - circle_center.z;
    guess->dist_to_circle = to_guess.length();
}

}

U8 xNurbs::circle_intersect(F32& intersect_u, xVec3& intersect_vec, F32 begin_u, F32 end_u, const xVec3& circle_center, F32 circle_radius) NURBS_CONST
{
    VerifyBounds(this, begin_u, end_u);

    search_end begin;
    search_end end;
    begin.u = begin_u;
    end.u = end_u;
    evaluate(begin.u, begin.pos);
    evaluate(end.u, end.pos);
    xVec3 to_begin;
    to_begin.x = begin.pos.x - circle_center.x;
    to_begin.y = begin.pos.y - circle_center.y;
    to_begin.z = begin.pos.z - circle_center.z;
    xVec3 to_end;
    to_end.x = end.pos.x - circle_center.x;
    to_end.y = end.pos.y - circle_center.y;
    to_end.z = end.pos.z - circle_center.z;
    begin.dist_to_circle = to_begin.length();
    end.dist_to_circle = to_end.length();

    F32 circle_radius_lower = circle_radius - 0.001f;
    F32 circle_radius_upper = circle_radius + 0.001f;

    search_end* inside;
    search_end* outside;
    if (begin.dist_to_circle < circle_radius_lower) {
        inside = &begin;
        if (end.dist_to_circle < circle_radius_lower) {
            return 0;
        }
        if (end.dist_to_circle < circle_radius_upper) {
            intersect_u = end.u;
            intersect_vec = end.pos;
            return 1;
        }
        outside = &end;
    } else if (begin.dist_to_circle > circle_radius_upper) {
        outside = &begin;
        if (end.dist_to_circle > circle_radius_upper) {
            if (to_begin.dot(to_end) < 0.0f) {
                return BothEndsOutside(this, begin, end, circle_center, circle_radius, intersect_u, intersect_vec);
            }
            return 0;
        }
        if (end.dist_to_circle > circle_radius_lower) {
            intersect_u = end.u;
            intersect_vec = end.pos;
            return 1;
        }
        inside = &end;
    } else {
        intersect_u = begin.u;
        intersect_vec = begin.pos;
        return 1;
    }

    search_end third;
    search_end* guess = &third;
    GetNewGuess(this, inside, outside, circle_center, circle_radius, guess);

    S32 iterations = 0;
    static S32 total_it = 0;
    while ((guess->dist_to_circle < circle_radius_lower || guess->dist_to_circle > circle_radius_upper) && iterations < 15) {
        iterations++;
        if (guess->dist_to_circle < circle_radius_lower) {
            search_end* temp = inside;
            inside = guess;
            guess = temp;
        } else {
            search_end* temp = outside;
            outside = guess;
            guess = temp;
        }
        GetNewGuess(this, inside, outside, circle_center, circle_radius, guess);
    }

    intersect_u = guess->u;
    intersect_vec = guess->pos;
    return 1;
}

bool xNurbs::advance_u(F32 start_u, F32 distance, bool forward, F32& new_u) NURBS_CONST
{
    F32 spline_start = start();
    F32 spline_end = end();

    if (start_u < spline_start) start_u = spline_start; else if (start_u > spline_end) start_u = spline_end;

    new_u = start_u;

    xVec3 velocity_vec;
    evaluate(start_u, 1, velocity_vec);

    F32 vel_mag = xVec3NormalizeSafe(velocity_vec);
    if (vel_mag == 0.0f) {
        return false;
    }

    if (forward == true) {
        new_u = start_u + distance / vel_mag;
        if (new_u > spline_end) {
            new_u = spline_end;
            return false;
        }
    } else {
        new_u = start_u - distance / vel_mag;
        if (new_u < spline_start) {
            new_u = spline_start;
            return false;
        }
    }

    return true;
}
