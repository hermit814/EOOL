#ifndef ZUIINCREDIBLES_H
#define ZUIINCREDIBLES_H

#include "types.h"
#if !RAT && !ROTU
#include "zUICustom.h"
#endif

struct xIniFile;
struct xSerial;
typedef struct _xCounter xCounter;
#if !RAT && !ROTU
class zUIImage;
class zUIText;
#endif

enum ePauseType
{
    PAUSE_NORMAL,
    PAUSE_STATS,
    PAUSE_JOIN,
    PAUSE_UPGRADE,
    PAUSE_MAINMENU
};

enum UnlockFeature
{
    Unlock_Scenes
};

extern char sceneBaseName[32];
extern char sceneBaseDescription[256];

#if !RAT && !ROTU
namespace stats
{
    void reset();
    void add(const char* name, F32 value);
    void set(const char* name, F32 value);
    F32 get(const char* name);
    S32 get_index_by_name(const char* name);
}

class zUICustomLevelManager : public zUICustom
{
public:
    zUICustomLevelManager(zUI* ui);

    virtual void Init();
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

private:
    void UpdateText();

    S32 numItems;
    zUIText** items;
    xCounter* counter;
    S32* sceneList;
    S32 sceneListCount;
    S32 sceneListDisplay;
    S32 activeItem;
    char levelBuffer[384];
};

class zUICustomMovieManager : public zUICustom
{
public:
    zUICustomMovieManager(zUI* ui);

    virtual void Init();
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

private:
    void UpdateText();
    void UpdateMovie();

    S32 numItems;
    zUIText** items;
    char nameBuffer[384];
    xBase* dispatcher;
    zUIImage* control;
    U32* movies;
    S32 maxMovies;
    S32 activeItem;
    S32 selectedMovie;
    S32 displayIndex;
};
#endif

bool zUIIncrediblesIsSceneCompleted(S32 idx);
bool zUIIncrediblesIsSceneUnlocked(S32 idx);
#if RAT || ROTU
bool zUIIncrediblesAdvanceStage();
#else
void zUIIncrediblesAdvanceStage();
#endif
bool zUIIncrediblesAllGoalsCompleted(U32 i);
bool zUIIncrediblesAllGoalsCompleted();
S32 zUIIncrediblesGoalsCompletedInPercent();
S32 zUIIncrediblesScenesCompletedInPercent();
bool zUIIncrediblesAllScenesCompleted();
bool zUIIncrediblesAllCompleted();
void zUIIncrediblesUnlockStage(U32 sceneID);
void zUIIncrediblesUnlock(UnlockFeature feature);
void zUIIncrediblesInitINI(xIniFile* ini);
void zUIIncrediblesStartup();
void zUIIncrediblesInit();
void zUIIncrediblesResetGame();
void zUIIncrediblesSceneSetup();
U32 zUIIncrediblesGetTotalCheckpoints();
U32 zUIIncrediblesGetHitCheckpoints();
void zUIIncrediblesWarp(xCounter* counter);
void zUIIncrediblesWarpDirect(U32 sceneIndex);
void zUIIncrediblesWarp(U32 sceneCode);
void zUIIncrediblesHitCheckPoint();
void zUIIncrediblesPlayedMovie(S32 index);
void zUIIncrediblesOpenBonus(S32 index);
#if !RAT && !ROTU
void zUIIncrediblesFlagLevel();
#endif
void zUIIncrediblesSave(xSerial* serial);
#if IN_JUL19
S32 zUIIncrediblesGetPauseType();
void zUIIncrediblesSetPauseType(S32 type);
#else
ePauseType zUIIncrediblesGetPauseType();
void zUIIncrediblesSetPauseType(ePauseType type);
void zUIIncrediblesUnlockUpToLatest(); // UNUSED
#endif
#if !RAT && !ROTU
void zUIIncrediblesSetUpdateUnlock();
#endif
void zUIIncrediblesLoad(xSerial* serial);
#if IN_JUL19
void zUIIncrediblesSetLatestSceneToCur();
#endif
U32 zUIIncrediblesGetGameProgress();
U32 zUIIncrediblesGetAutoSaveStage();

#endif
