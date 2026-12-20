#ifndef CPLATFORM_H
#define CPLATFORM_H

// The services the Crash/GOOL core needs from the engine. cPlatformEE.cpp implements them
// with EvilEngine's memory manager, file system and output manager. Keeping them behind
// this header lets the core (cMath, cNS, cGool) build and be tested off the GameCube.

#include "types.h"

struct cFile
{
    void* handle;
    U32 size;
};

// Memory. Allocations live until cPlatformFree, or until the scene heap is reset when the
// engine's implementation allocates from it (cPlatformFree is then a no-op).
void* cPlatformAlloc(U32 size, U32 align);
void cPlatformFree(void* ptr);

// Files. Paths are relative to the game's file root (the disc's files/ folder).
// Return nonzero on success.
S32 cPlatformFileOpen(const char* path, cFile* file);
S32 cPlatformFileRead(cFile* file, U32 offset, U32 size, void* dst);
void cPlatformFileClose(cFile* file);

// Diagnostics
void cPlatformLog(const char* msg);
void cPlatformLogHex(const char* msg, U32 value);

void cPlatformMemSet(void* dst, S32 value, U32 size);
void cPlatformMemCopy(void* dst, const void* src, U32 size);

#endif
