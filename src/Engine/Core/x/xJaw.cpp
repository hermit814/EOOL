#include "xCommon.h"
#include "xJaw.h"

#include "xRand.h"
#include "xstransvc.h"

#include <cmath>

struct xJawDataTable
{
    U32 soundHashID;
    U32 dataStart;
    U32 dataLength;
};

#if RAT || ROTU
xJawData* xJawData::Find(U32 soundID)
#else
void* xJaw_FindData(U32 soundID)
#endif
{
    S32 i;
    S32 numJawTables = xSTAssetCountByType('JAW ');
    for (i = 0; i < numJawTables; i++) {
        U32 j;
        void* data = xSTFindAssetByType('JAW ', i, NULL);
        U32 jawcount = *(U32*)data;
        xJawDataTable* tbl = (xJawDataTable*)((U8*)data + sizeof(U32));
        void* rawdata = (void*)((U8*)tbl + jawcount * sizeof(xJawDataTable));

        for (j = 0; j < jawcount; j++) {
            if (soundID == tbl[j].soundHashID) {
                return (xJawData*)((U8*)rawdata + tbl[j].dataStart);
            }
        }
    }
    iprintf("Missing JAW data for %08X (%s)!\n", soundID, xSTAssetName(soundID));
    return NULL;
}

xJawSpeaker xJawData::GetIndex(S32 index, F32& value)
{
    value = (F32)(samples[index] & 63) / 63;
    return (xJawSpeaker)(samples[index] >> 6);
}

xJawSpeaker xJawData::Eval(F32 time, F32& jawValue)
{
    F32 lerp;
    U32 idx;
    xASSERT_FMT_L(53, header.numSamples <= 65535, "The jaw header doesn't seem to be swapped... This will break");

    time *= 60.0f;
    idx = std::floorf(time);
    lerp = time - std::floorf(time);

    if (idx < 0) {
        jawValue = 0.0f;
#if RAT
        return exJawSpeaker_Remy;
#else
        return exJawSpeaker_MrIncredible;
#endif
    }
    if (idx >= header.numSamples - 1) {
        jawValue = 0.0f;
#if RAT
        return exJawSpeaker_Remy;
#else
        return exJawSpeaker_MrIncredible;
#endif
    }
    F32 thisFrameValue, nextFrameValue;
    xJawSpeaker thisFrameSpeaker = GetIndex(idx, thisFrameValue);
    if (thisFrameSpeaker != GetIndex(idx + 1, nextFrameValue)) {
        nextFrameValue = 0.0f;
    }
    jawValue = thisFrameValue * (1.0f - lerp) + nextFrameValue * lerp;

    return thisFrameSpeaker;
}

#define swap(data)                              \
    {                                           \
        U8 c;                                   \
        c = ((U8*)(data))[3];                   \
        ((U8*)(data))[3] = ((U8*)(data))[0];    \
        ((U8*)(data))[0] = c;                   \
        c = ((U8*)(data))[2];                   \
        ((U8*)(data))[2] = ((U8*)(data))[1];    \
        ((U8*)(data))[1] = c;                   \
    }

F32 xJaw_EvalData(void* data, F32 time)
{
    F32 lerp;
    S32 idx;
    S32 numdata;

    numdata = *(S32*)data;

    if (numdata > (U32)0xFFFF) {
        swap(data);
    }

    time *= 60.0f;

    idx = std::floorf(time);
    lerp = time - std::floorf(time);

    if (idx < 0) {
        return 0.0f;
    } else if (idx >= numdata - 1) {
        return 0.0f;
    } else {
        U8* jawdata = (U8*)data + sizeof(S32);

        return ((1.0f - lerp) * jawdata[idx] + lerp * jawdata[idx + 1]) / 255.0f;
    }
}
