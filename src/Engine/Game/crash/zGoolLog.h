#ifndef ZGOOLLOG_H
#define ZGOOLLOG_H

// Crash/GOOL diagnostics that work in every build. EvilEngine's xOutWarn/xOutInfo compile
// to nothing outside DEBUG and RELEASE, so the module reports through OSReport (Dolphin
// shows it in its log window, category OSReport) when the game links it, and also keeps
// the last messages and a status block in memory, where a debugger or Dolphin's memory
// view can read them (symbols gGoolLogLines and gGoolStatus).

#include "types.h"

#define GOOL_LOG_LINES 16
#define GOOL_LOG_LINE_LEN 96

extern char gGoolLogLines[GOOL_LOG_LINES][GOOL_LOG_LINE_LEN];
extern S32 gGoolLogCount; // lines written so far; the newest is (count - 1) % GOOL_LOG_LINES

struct zGoolStatus
{
    U32 levelID;        // unused (levels are made of assets)
    S32 levelResult;    // 0 not tried, 1 made, else the cNSInitFromEntries error code
    S32 pageCount;      // entries in the level
    S32 pageBytes;      // unused
    S32 assets;         // Crash entities (CENT) in the scene
    S32 spawnAttempts;
    S32 spawned;        // objects the assets have spawned
    S32 spawnFailures;
    S32 lastSpawnError;
    S32 alive;          // live GOOL objects after the last GOOL frame
    S32 drawn;          // objects drawn in the last frame
    S32 triangles;      // triangles drawn in the last frame
    S32 frames;         // GOOL frames run
};
extern zGoolStatus gGoolStatus;

void zGoolLog(const char* fmt, ...);

#endif
