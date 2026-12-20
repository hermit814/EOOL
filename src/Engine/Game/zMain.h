#ifndef ZMAIN_H
#define ZMAIN_H

#include "types.h"

typedef enum _tagGameVidMode
{
    eGameVidModeNTSC,
    eGameVidModePAL
} eGameVidMode; // GUESSED NAME

extern U32 FB_XRES;
extern U32 FB_YRES;
extern F32 SECS_PER_VBLANK;
extern F32 VBLANKS_PER_SEC;
extern eGameVidMode gVidMode;
#if !IN_JUL19
extern S32 GCN_DEMO_PARAM;
#endif
extern U32 SCENE_ID_MNU_START;
extern F32 ShortbreadCookieJar;

#if !RAT && !ROTU
#define ZPLAYER (xglobals->___player_ent_dont_use_directly) // GUESSED NAME
#endif

void zMainSetPAL();
void zMainSetNTSC();
void zMainFirstScreen(S32 mode);
void zMainMemCardSpaceQuery();
#if !RAT
void zMainMemCardRenderText(const char* text, bool enabled);
#endif
const char* zStealthDebugGetAssertionHeader();
const char* zStealthDebugGetAssertionInfo();
#if !IN_JUL19
void zMainShowProgressBar(S32 percentage);
#endif

inline bool zMainIsPAL() { return gVidMode == eGameVidModePAL; }

inline bool zMainIsNTSC() { return gVidMode == eGameVidModeNTSC; }

#endif
