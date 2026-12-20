#ifndef XEVENT_H
#define XEVENT_H
// test mock of EvilEngine's xEvent.h (same declarations as the real one)
#include "xBase.h"
enum ForceEvent { FE_YES, FE_NO };
void zEntEvent(xBase* from, U32 fromEvent, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget = NULL, U32 toParamWidgetID = 0, ForceEvent forceEvent = FE_NO);
inline void zEntEvent(xBase* to, U32 toEvent) { zEntEvent(NULL, 0, to, toEvent, NULL); }
inline void zEntEvent(xBase* from, xBase* to, U32 toEvent, const F32* toParam) { zEntEvent(from, 0, to, toEvent, toParam); }
#endif
