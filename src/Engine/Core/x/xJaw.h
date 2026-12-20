#ifndef XJAW_H
#define XJAW_H

#include "types.h"

enum xJawSpeaker
{
#if RAT
    exJawSpeaker_Remy,
#else
    // GUESSED NAMES
    exJawSpeaker_MrIncredible,
    exJawSpeaker_Frozone,
    exJawSpeaker_Other,
#endif
    exJawSpeaker_Count
};

enum xJawFlags
{
    exJawFlags_None,
    exJawFlags_Remy
};

inline xJawFlags xJawGetSpeakerFlag(xJawSpeaker speaker); // UNUSED

struct xJawHeader
{
    U32 numSamples;
    xJawFlags flags;
};

class xJawData
{
public:
    static xJawData* Find(U32 soundID);

    xJawSpeaker GetIndex(S32 index, F32& value);
    xJawSpeaker Eval(F32 time, F32& jawValue);
    inline xJawFlags GetFlags(); // UNUSED

private:
    xJawHeader header;
    U8 samples[1];
};

#if !RAT && !ROTU
void* xJaw_FindData(U32 soundID);
#endif
F32 xJaw_EvalData(void* data, F32 time);

#endif
