#include "crash/cGool.h"

// Fallbacks for the parts of the PS1 game that GOOL calls into but that a host may not
// provide. zGoolObject installs EvilEngine's versions over these.

cGoolHost gGoolHost;

static U32 cGoolHostPadRead(S32)
{
    return 0;
}

// Without level collision, objects that would stop at solid matter just move. With
// GOOL_FLAG_SOLID_GROUND set, GoolObjectPhysics still lands them on floor_y.
static void cGoolHostMoveStopAtSolid(gool_object* obj, cVec* velocity)
{
    obj->trans.x += velocity->x;
    obj->trans.y += velocity->y;
    obj->trans.z += velocity->z;
}

static S32 cGoolHostZoneRebound(gool_object*, cVec*, cVec*)
{
    return 0;
}

static U32 cGoolHostZoneFindNode(gool_object*, cVec*, S32, S32, S32)
{
    return 0;
}

static void cGoolHostProject(const cVec* in, cVec* out)
{
    *out = *in;
}

static void cGoolHostToCamera(const cVec* in, cVec* out, S32)
{
    *out = *in;
}

static S32 cGoolHostVoiceCreate(gool_object*, U32*, S32)
{
    return -2; // no voice
}

static S32 cGoolHostCardControl(S32, S32)
{
    return 1;
}

void cGoolHostSetDefaults(cGoolHost* host)
{
    host->padRead = cGoolHostPadRead;
    host->draw = NULL;
    host->stepBegin = NULL;
    host->solidFloorY = NULL;
    host->solidPushOut = NULL;
    host->moveStopAtSolid = cGoolHostMoveStopAtSolid;
    host->zoneRebound = cGoolHostZoneRebound;
    host->zoneFindNode = cGoolHostZoneFindNode;
    host->zoneColorsSeek = NULL;
    host->zoneFindNeighbor = NULL;
    host->project = cGoolHostProject;
    host->toCamera = cGoolHostToCamera;
    host->voiceCreate = cGoolHostVoiceCreate;
    host->audioControl = NULL;
    host->voiceFree = NULL;
    host->midiControl = NULL;
    host->levelSaveState = NULL;
    host->levelRestart = NULL;
    host->levelChange = NULL;
    host->levelResetGlobals = NULL;
    host->cardControl = cGoolHostCardControl;
    host->eventFilter = NULL;
    host->eventDelivered = NULL;
    host->objectKilled = NULL;
    host->zoneKeep = NULL;
    host->entityPathBase = NULL;
}
