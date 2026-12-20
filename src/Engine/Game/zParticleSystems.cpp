#include "xCommon.h"
#include "zParticleSystems.h"

#include "xCam.h"
#include "xSpacePartitionTree.h"
#if RAT || ROTU
#include "zParticleSystemBurrowKickup.h"
#include "zParticleSystemEarthDust.h"
#include "zParticleSystemPop.h"
#include "zParticleSystemPuffer.h"
#include "zParticleSystemRain.h"
#include "zParticleSystemSnow.h"
#endif
#include "zParticleSystemWaterfall.h"
#include "zPlayerContainer.h"

class zParticleSystemDummy : public zParticleSystem
{
public:
    zParticleSystemDummy() : zPARTICLESYSTEM(zParticleAsset::SYSTEM_DUMMY, 0, "Dummy") {}

    virtual zParticleGenerator* create_generator(zParticleAsset&) { return NULL; }
    virtual S32 get_asset_size() const { return 0; }
};

zParticleSystem** zParticleSystemCreateAll()
{
    zParticleSystem** systems = xMEMNEW(eMemMgrTag_Particle) zParticleSystem*[zParticleAsset::MAX_SYSTEM];

    systems[zParticleAsset::SYSTEM_DUMMY] = xMEMNEW(eMemMgrTag_Particle) zParticleSystemDummy;
    systems[zParticleAsset::SYSTEM_WATERFALL] = xMEMNEW(eMemMgrTag_Particle) zParticleSystemWaterfall;
    systems[zParticleAsset::SYSTEM_WATERFALL_MIST] = xMEMNEW(eMemMgrTag_Particle) zParticleSystemWaterfallMist;
    systems[zParticleAsset::SYSTEM_WATERFALL_SPLASH] = xMEMNEW(eMemMgrTag_Particle) zParticleSystemWaterfallSplash;
#if RAT || ROTU
    systems[zParticleAsset::SYSTEM_SNOW] = xMEMNEW(eMemMgrTag_Particle) zParticleSystemSnow;
    systems[zParticleAsset::SYSTEM_RAIN] = xMEMNEW(eMemMgrTag_Particle) zParticleSystemRain;
    systems[zParticleAsset::SYSTEM_EARTH_DUST] = xMEMNEW(eMemMgrTag_Particle) zParticleSystemEarthDust;
    systems[zParticleAsset::SYSTEM_POP] = xMEMNEW(eMemMgrTag_Particle) zParticleSystemPop;
    systems[zParticleAsset::SYSTEM_BURROW_KICKUP] = xMEMNEW(eMemMgrTag_Particle) zParticleSystemBurrowKickup;
    systems[zParticleAsset::SYSTEM_PUFFER] = xMEMNEW(eMemMgrTag_Particle) zParticleSystemPuffer;
#endif

    return systems;
}
