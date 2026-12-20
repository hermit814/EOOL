#include "xCommon.h"
#include "xSubTitles.h"

#include "xRand.h"
#include "xSubtitlesAsset.h"
#include "xFont.h"
#include "xstransvc.h"
#include "xDebugTweak.h"
#include "zVar.h"

#include <string.h>

#if !IN_JUL19
namespace {

F32 subtitleFontWidth = 20.0f;
F32 subtitleFontHeight = 20.0f;
F32 subtitleSize;
xSubtitlesAsset* m_pCurrentAsset;
U32 m_uLastTimeKey;

}

void xSubTitlesInit()
{
    subtitleSize = 0.25f;

    switch (xSTGetLocalizationEnum()) {
    case eRegionJP:
        subtitleFontWidth = 30.0f;
        subtitleFontHeight = 30.0f;
        break;
    case eRegionKR:
        subtitleFontWidth = 25.0f;
        subtitleFontHeight = 25.0f;
        break;
    default:
        subtitleFontWidth = 20.0f;
        subtitleFontHeight = 20.0f;
        break;
    }

#if DEBUG || RELEASE
    xTWEAK("FX|Subtitles|subtitleFontWidth", &subtitleFontWidth, 0.0f, 100.0f, NULL, NULL, 0);
    xTWEAK("FX|Subtitles|subtitleFontHeight", &subtitleFontHeight, 0.0f, 100.0f, NULL, NULL, 0);
#endif
}
#endif

void* xSubTitlesRead(void*, U32 aid, void* indata, U32 insize, U32* outsize)
{
    xSubtitlesAsset* pSubTitleAsset = (xSubtitlesAsset*)xMEMALLOC_L(insize, 0, eMemMgrTag_Subtitle, aid, 88);
    memcpy(pSubTitleAsset, indata, insize);
    *outsize = insize;
    return pSubTitleAsset;
}

void xSubTitlesUnloaded(void* userdata, U32)
{
    xSubtitlesAsset* pSubTitleAsset = (xSubtitlesAsset*)userdata;
}

bool xSubTitlesRender(U32 aid, F32 fTime)
{
#if IN_JUL19
    static xSubtitlesAsset* m_pCurrentAsset = NULL;
    static U32 m_uLastTimeKey = 0;
#endif

    if (aid == 0 || !zVarEntryCB_SubtitlesOn(NULL)) {
        return false;
    }
    if (!m_pCurrentAsset || m_pCurrentAsset->id != aid) {
        m_pCurrentAsset = (xSubtitlesAsset*)xSTFindAsset(aid);
#if !IN_JUL19
        m_uLastTimeKey = 0;
#endif
    }
    if (!m_pCurrentAsset) {
#if RAT || ROTU
        static U32 last_failed_aid = 0;
        if (aid != last_failed_aid) {
            iprintf("Unable to find subtitles asset id %X\n", aid);
            last_failed_aid = aid;
        }
#endif
        return false;
    }
#if !IN_JUL19
    if (m_pCurrentAsset->m_uAssetNumLines == 0) {
        return false;
    }
#endif

    if (fTime > m_pCurrentAsset->m_paSubtitleLines[m_pCurrentAsset->m_uAssetNumLines-1].fStopTime ||
        fTime < m_pCurrentAsset->m_paSubtitleLines[0].fStartTime) {
        return false;
    }

#if IN_JUL19
    if (m_pCurrentAsset->m_uAssetNumLines == 0) {
        return false;
    }
#endif

    U32 uSearchIndex = 0;
    if (fTime > m_pCurrentAsset->m_paSubtitleLines[m_uLastTimeKey].fStartTime) {
        uSearchIndex = m_uLastTimeKey;
    }
    for (; uSearchIndex < m_pCurrentAsset->m_uAssetNumLines; uSearchIndex++) {
        xASSERT_L(135,
                  fTime < m_pCurrentAsset->m_paSubtitleLines[m_pCurrentAsset->m_uAssetNumLines-1].fStopTime);

        if (fTime >= m_pCurrentAsset->m_paSubtitleLines[uSearchIndex].fStartTime &&
            fTime < m_pCurrentAsset->m_paSubtitleLines[uSearchIndex].fStopTime) {
            m_uLastTimeKey = uSearchIndex;
        }
        else if (fTime >= m_pCurrentAsset->m_paSubtitleLines[uSearchIndex].fStopTime &&
                 fTime < m_pCurrentAsset->m_paSubtitleLines[uSearchIndex+1].fStartTime) {
            return false;
        }
    }

    char* pszDisplay = (char*)(m_pCurrentAsset->m_paSubtitleLines + m_pCurrentAsset->m_uAssetNumLines);
#if !IN_JUL19
    if (m_uLastTimeKey >= m_pCurrentAsset->m_uAssetNumLines)
        return false;
#endif
    pszDisplay += m_pCurrentAsset->m_paSubtitleLines[m_uLastTimeKey].uStringOffset;
    xColor cText = { 184, 196, 200, 255 };
    xColor cBackGnd = { 16, 16, 16, 188 };
#if IN_JUL19
    static xtextbox m_tbSubtitles =
        xtextbox::create(xfont::create(1, NSCREENX(27.0f), NSCREENY(32.0f), 0.0f, cText));

    m_tbSubtitles.set_text(pszDisplay);
    m_tbSubtitles.bounds.w = m_tbSubtitles.font.bounds(pszDisplay).w;
    m_tbSubtitles.bounds.x = 0.5f - 0.5f * m_tbSubtitles.bounds.w;
    m_tbSubtitles.bounds.expand(0.01f);
    m_tbSubtitles.bounds.h = m_tbSubtitles.yextent();
    m_tbSubtitles.bounds.y = NSCREENY(380.0f);
    m_tbSubtitles.font.clip = m_tbSubtitles.bounds;
    render_fill_rect(m_tbSubtitles.font.clip, cBackGnd);
    m_tbSubtitles.render();
#else
    xtextbox tbSubtitles = xtextbox::create(xfont::create(0, NSCREENX(subtitleFontWidth),
                                                          NSCREENY(subtitleFontHeight), 0.0f, cText));
    tbSubtitles.set_text(pszDisplay);
    tbSubtitles.bounds.x = 0.05f;
    tbSubtitles.bounds.w = 0.9f;
    tbSubtitles.bounds.h = subtitleSize;
#if IN_OCT05
    switch (xSTGetLocalizationEnum()) {
    case eRegionKR:
        tbSubtitles.bounds.h = 1.2f * subtitleSize;
        break;
    }
#endif
    tbSubtitles.bounds.y = 1.0f - tbSubtitles.bounds.h;
    tbSubtitles.font.clip = tbSubtitles.bounds;
    tbSubtitles.render();
#endif
    return true;
}

#if !IN_JUL19
void xSubTitlesSetSize(F32 size)
{
    subtitleSize = size;
}

F32 xSubTitlesGetSize()
{
    return subtitleSize;
}
#endif
