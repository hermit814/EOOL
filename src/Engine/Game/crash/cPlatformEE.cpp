#include "xCommon.h"
#include "crash/cPlatform.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include <dolphin.h>

#include "xFile.h"
#include "xMemMgr.h"
#include "xOutputMgr.h"
#include "crash/zGoolLog.h"

// cPlatform on EvilEngine. Memory comes from the active (scene) heap, so everything the
// Crash runtime allocates is released when the scene's heap state is popped; frees are
// no-ops. Files are read from the disc through iFile.

void* cPlatformAlloc(U32 size, U32 align)
{
    if (align < 4)
        align = 4;
    void* p = xMEMALLOC((size + 31) & ~31, align, eMemMgrTag_Scene, 0);
    if (p)
        memset(p, 0, size);
    return p;
}

void cPlatformFree(void*)
{
}

S32 cPlatformFileOpen(const char* path, cFile* file)
{
    xFile* xf = (xFile*)cPlatformAlloc(sizeof(xFile), 32);

    file->handle = NULL;
    file->size = 0;
    if (!xf)
        return 0;
    if (iFileOpen(path, IFILE_READ, xf) != 0)
        return 0;
    file->handle = xf;
    file->size = iFileGetSize(xf);
    return 1;
}

// DVD reads need 32-byte aligned buffers, offsets that are multiples of 4 and lengths that
// are multiples of 32, so reads go through an aligned bounce buffer.
#define CRASH_BOUNCE_SIZE 0x8000
static U8 sBounce[CRASH_BOUNCE_SIZE] ALIGN(32);

S32 cPlatformFileRead(cFile* file, U32 offset, U32 size, void* dst)
{
    xFile* xf = (xFile*)file->handle;
    U8* out = (U8*)dst;

    if (!xf || offset + size > file->size)
        return 0;

    while (size) {
        U32 aligned = offset & ~3;
        U32 lead = offset - aligned;
        U32 chunk = CRASH_BOUNCE_SIZE - 32;
        U32 len;

        if (chunk > size + lead)
            chunk = size + lead;
        len = (chunk + 31) & ~31;
        iFileSeek(xf, aligned, SEEK_SET);
        iFileRead(xf, sBounce, len);
        chunk -= lead;
        memcpy(out, sBounce + lead, chunk);
        out += chunk;
        offset += chunk;
        size -= chunk;
    }
    return 1;
}

void cPlatformFileClose(cFile* file)
{
    if (file->handle)
        iFileClose((xFile*)file->handle);
    file->handle = NULL;
}

char gGoolLogLines[GOOL_LOG_LINES][GOOL_LOG_LINE_LEN];
S32 gGoolLogCount;
zGoolStatus gGoolStatus;

void zGoolLog(const char* fmt, ...)
{
    char buf[256];
    char* line;
    va_list args;

    va_start(args, fmt);
    vsprintf(buf, fmt, args);
    va_end(args);

    line = gGoolLogLines[gGoolLogCount % GOOL_LOG_LINES];
    strncpy(line, buf, GOOL_LOG_LINE_LEN - 1);
    line[GOOL_LOG_LINE_LEN - 1] = '\0';
    gGoolLogCount++;

    if (OSReport) // weak: absent from some builds
        OSReport("[crash] %s\n", buf);
    xOutInfo("CRASH", "%s\n", buf);
}

static const char* zGoolStripPrefix(const char* msg)
{
    return strncmp(msg, "[crash] ", 8) == 0 ? msg + 8 : msg;
}

void cPlatformLog(const char* msg)
{
    zGoolLog("%s", zGoolStripPrefix(msg));
}

void cPlatformLogHex(const char* msg, U32 value)
{
    zGoolLog("%s 0x%X", zGoolStripPrefix(msg), value);
}

void cPlatformMemSet(void* dst, S32 value, U32 size)
{
    memset(dst, value, size);
}

void cPlatformMemCopy(void* dst, const void* src, U32 size)
{
    memcpy(dst, src, size);
}
