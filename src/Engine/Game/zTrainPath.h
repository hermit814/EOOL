#ifndef ZTRAINPATH_H
#define ZTRAINPATH_H

#include "xBase.h"
#include "xDynAsset.h"
#include "zTrainPathJunctionAsset.h"
#include "xSplineAsset.h"

class zTrainPathJunction : public xBase
{
    zTrainPathJunctionAsset* junct_asset;
    xNurbs* in_spline;
    xNurbs* out1_spline;
    xNurbs* out2_spline;
    bool use_out1;
    zTrainPathJunction* next;

    static zTrainPathJunction* all_junctions;

public:
    static void AddJunction(zTrainPathJunction* junction);
    static void InitDone();
    static zTrainPathJunction* GetPathEnd(xNurbs* curve, bool along_increasing_u);
    static void Init(xBase& data, xDynAsset& asset, size_t);
    static void Event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                      xBase* toParamWidget, U32 toParamWidgetID);
    static void Reset();

    void Init(zTrainPathJunctionAsset* asset);
    void GetCurrentOut(xNurbs*& out_curve, bool& travel_increasing_u);
    void Event(xBase*, U32 toEvent, const F32*, xBase*, U32);
};

#endif
