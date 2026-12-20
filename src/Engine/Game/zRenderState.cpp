#include "xCommon.h"
#include "zRenderState.h"

#include "iCamera.h"
#include "xRenderState.h"
#include "xstransvc.h"

static SDRenderState sRS;
static U32 sRSBits = 0xFFFFFFFF;

#if DEBUG
namespace
{
    struct state_list
    {
        RwInt32 texturefilter;
        RwInt32 textureaddress;
        RwBool fogenable;
        RwBool vertexalphaenable;
        RwInt32 cullmode;
        RwBlendFunction srcblend;
        RwBlendFunction destblend;
        RwInt32 shademode;
        RwBool zwriteenable;
        RwBool ztestenable;
    };

    state_list old_states;

    void store_states(state_list& s)
    {
        RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, &s.texturefilter);
        RwRenderStateGet(rwRENDERSTATETEXTUREADDRESS, &s.textureaddress);
        RwRenderStateGet(rwRENDERSTATEFOGENABLE, &s.fogenable);
        RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &s.vertexalphaenable);
        RwRenderStateGet(rwRENDERSTATECULLMODE, &s.cullmode);
        xRenderStateBlendModesGet(&s.srcblend, &s.destblend);
        RwRenderStateGet(rwRENDERSTATESHADEMODE, &s.shademode);
        RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &s.zwriteenable);
        RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &s.ztestenable);
    }

    void debug_store_states()
    {
        store_states(old_states);
    }
    void debug_verify_states()
    {
        state_list states;
        store_states(states);
        xASSERT_L(75, states.texturefilter == old_states.texturefilter);
        xASSERT_L(76, states.textureaddress == old_states.textureaddress);
        xASSERT_L(83, states.zwriteenable == old_states.zwriteenable);
        xASSERT_L(84, states.ztestenable == old_states.ztestenable);
    }
} // namespace
#endif

void zRenderStateInit()
{
#if RAT || ROTU
    sRS = eRenderStateUnknown;
#else
    sRS = SDRS_Unknown;
#endif
    sRSBits = 0xFFFFFFFF;
}

SDRenderState zRenderStateCurrent()
{
    return sRS;
}

void zRenderStateBegin()
{
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);

    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSWRAP);

    iCameraSetFogRenderStates();

    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);

    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);

#if RAT || ROTU
    xRenderStateBlendAndZModesSet(rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, TRUE, TRUE);

    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEGOURAUD);

    sRS = eRenderStateDefault;
#else
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);

    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEGOURAUD);

    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);

    sRS = SDRS_Default;
#endif
    sRSBits = 0;

    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEARMIPLINEAR);
}

void zRenderState(SDRenderState next)
{
#if RAT || ROTU
    if (next == sRS && sRSBits == 0) {
#if DEBUG
        static bool enable_verify = false;
        static S32 recur_depth = 0;
        if (enable_verify) {
            if (recur_depth == 0) {
                debug_store_states();
                recur_depth++;
                zRenderState(sRS);
                recur_depth--;
                debug_verify_states();
                return;
            }
        } else {
            return;
        }
#else
        return;
#endif
    }
#else
    if (next == sRS) {
        return;
    }

    zRenderStateBegin();
#endif

    sRS = next; U32 customBits = 0;
    switch (sRS) {
#if RAT || ROTU
    case eRenderStateDefault:
    case eRenderStateAlphaModels:
    case eRenderStateProjectile:
#if RAT
    case eRenderStateSkyDome3D:
#endif
        break;
    case eRenderStateOpaqueModels:
        customBits = k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        xRenderStateBlendAndZModesSet(rwBLENDONE, rwBLENDZERO, TRUE, TRUE);
        break;
    case eRenderStateBlastRing:
        customBits = k_ZRENDERSTATE_ZWRITE;
        xRenderStateZModesSet(FALSE, TRUE);
        break;
    case eRenderStateUI:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
#if RAT
        iCameraSetFog(false);
#else
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
#endif
        xRenderStateZModesSet(FALSE, FALSE);
        break;
    case eRenderStateTide:
    case eRenderStateEnvironment:
        customBits = k_ZRENDERSTATE_CULLMODE;
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
        break;
    case eRenderStateParticles:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SHADEMODE | k_ZRENDERSTATE_ZWRITE;
        xRenderStateZModesSet(FALSE, TRUE);
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
        break;
    case eRenderStateLightning:
        customBits = k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        xRenderStateBlendAndZModesSet(rwBLENDSRCALPHA, rwBLENDONE, FALSE, TRUE);
        break;
    case eRenderStateSkidMark:
    case eRenderStateStreak:
        customBits = k_ZRENDERSTATE_ZWRITE;
        xRenderStateZModesSet(FALSE, TRUE);
        break;
    case eRenderStateGlare:
    case eRenderStateIncrediSlam:
    case eRenderStateWaterHose:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        iCameraSetFog(false);
        xRenderStateBlendAndZModesSet(rwBLENDSRCALPHA, rwBLENDONE, FALSE, TRUE);
        break;
    case eRenderStatePlayerEffects:
        customBits = k_ZRENDERSTATE_TEXTUREADDRESS | k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_DESTBLEND |
                     k_ZRENDERSTATE_ZWRITE;
        iCameraSetFog(false);
        xRenderStateBlendAndZModesSet(rwBLENDSRCALPHA, rwBLENDONE, FALSE, TRUE);
        break;
    case eRenderStatePlayerIdentifier:
        customBits = k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_SHADEMODE |
                     k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
        xRenderStateBlendAndZModesSet(rwBLENDSRCALPHA, rwBLENDONE, FALSE, TRUE);
        break;
    case eRenderStateFont:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SHADEMODE | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        iCameraSetFog(false);
#if !RAT
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
#endif
        RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
        xRenderStateZModesSet(FALSE, FALSE);
        break;
    case eRenderStateHUD:
        customBits = k_ZRENDERSTATE_FOG;
        iCameraSetFog(false);
        break;
    case eRenderStateBubble:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_CULLMODE;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
        break;
    case eRenderStateSkyDomeBack:
#if RAT
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZTEST;
        xRenderStateZModesSet(TRUE, FALSE);
        iCameraSetFog(false);
        break;
    case eRenderStateSkyDomeFlat:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        xRenderStateZModesSet(FALSE, FALSE);
#else
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        xRenderStateZModesSet(FALSE, FALSE);
        iCameraSetFog(false);
#endif
        break;
    case eRenderStateFill:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_SHADEMODE | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        iCameraSetFog(false);
        xRenderStateBlendAndZModesSet(rwBLENDONE, rwBLENDZERO, FALSE, FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
        break;
    case eRenderStateFireCards:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        iCameraSetFog(false);
        xRenderStateBlendAndZModesSet(rwBLENDONE, rwBLENDONE, FALSE, TRUE);
        break;
    case eRenderStateSplashCones:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        iCameraSetFog(false);
        xRenderStateBlendAndZModesSet(rwBLENDSRCALPHA, rwBLENDONE, FALSE, TRUE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        break;
    case eRenderStateWater:
        customBits = k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND;
        xRenderStateBlendModesSet(rwBLENDONE, rwBLENDZERO);
        break;
    case eRenderStateGrass:
        customBits = k_ZRENDERSTATE_TEXTUREADDRESS | k_ZRENDERSTATE_FOG;
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
        iCameraSetFog(false);
        break;
    case eRenderStateWaterSkyDome:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_SRCBLEND |
                     k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        xRenderStateBlendAndZModesSet(rwBLENDONE, rwBLENDZERO, FALSE, FALSE);
        break;
    case eRenderStateLaserBeam:
        customBits = k_ZRENDERSTATE_TEXTUREADDRESS | k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND;
        xRenderStateBlendModesSet(rwBLENDONE, rwBLENDONE);
        iCameraSetFog(false);
        break;
    case eRenderStateSpotlight:
        customBits = k_ZRENDERSTATE_TEXTUREADDRESS | k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        xRenderStateBlendAndZModesSet(rwBLENDONE, rwBLENDONE, FALSE, TRUE);
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
        iCameraSetFog(false);
        break;
    case eRenderStateLightVolume:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        xRenderStateBlendAndZModesSet(rwBLENDONE, rwBLENDONE, FALSE, TRUE);
        iCameraSetFog(false);
        break;
    case eRenderStateRibbon:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE;
        xRenderStateZModesSet(FALSE, TRUE);
        iCameraSetFog(false);
        break;
    case eRenderStateScanLaser:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_CULLMODE | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        xRenderStateBlendAndZModesSet(rwBLENDONE, rwBLENDONE, FALSE, TRUE);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
        iCameraSetFog(false);
        break;
    case eRenderStateHDRBeginRender:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE;
        xRenderStateZModesSet(FALSE, TRUE);
        iCameraSetFog(false);
        break;
    case eRenderStateBlurAlpha:
        customBits = k_ZRENDERSTATE_TEXTUREADDRESS | k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND;
        xRenderStateBlendModesSet(rwBLENDONE, rwBLENDZERO);
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
        iCameraSetFog(false);
        break;
    case eRenderStateZParPTank:
        customBits = k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        xRenderStateBlendAndZModesSet(rwBLENDSRCALPHA, rwBLENDONE, FALSE, TRUE);
        break;
    case eRenderStateXPTankPool:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE;
#if RAT
        iCameraSetFog(false);
#else
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
#endif
        xRenderStateZModesSet(FALSE, TRUE);
        break;
    case eRenderStateForceField:
        customBits = k_ZRENDERSTATE_TEXTUREADDRESS | k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_CULLMODE | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
#if RAT
        iCameraSetFog(false);
#else
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
#endif
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
        break;
    case eRenderStateFrozone:
        customBits = k_ZRENDERSTATE_FOG;
#if RAT
        iCameraSetFog(false);
#else
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
#endif
        break;
    case eRenderStateSmashRing:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE;
#if RAT
        iCameraSetFog(false);
#else
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
#endif
        xRenderStateZModesSet(FALSE, TRUE);
        break;
    case eRenderStateLaserBolt:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE;
        xRenderStateZModesSet(FALSE, TRUE);
        iCameraSetFog(false);
        break;
    case eRenderStateFrostBlast:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE;
        xRenderStateZModesSet(FALSE, TRUE);
        iCameraSetFog(false);
        break;
    case eRenderStateDecal:
        customBits = k_ZRENDERSTATE_TEXTUREADDRESS | k_ZRENDERSTATE_CULLMODE | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
        xRenderStateZModesSet(FALSE, TRUE);
        break;
    case eRenderStateUberLaser:
        customBits = k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND;
        xRenderStateBlendModesSet(rwBLENDONE, rwBLENDONE);
        break;
    case eRenderStateGCWaterBumpGen:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        xRenderStateBlendAndZModesSet(rwBLENDSRCALPHA, rwBLENDONE, FALSE, FALSE);
        iCameraSetFog(false);
        break;
    case eRenderStateScrFX:
        customBits = k_ZRENDERSTATE_TEXTUREFILTER | k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERNEAREST);
#if RAT
        iCameraSetFog(false);
#else
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
#endif
        xRenderStateZModesSet(FALSE, FALSE);
        break;
    case eRenderStateFreezingNPCs:
        customBits = k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        xRenderStateBlendAndZModesSet(rwBLENDONE, rwBLENDONE, FALSE, TRUE);
        break;
    case eRenderStateBlurCards:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        xRenderStateBlendAndZModesSet(rwBLENDSRCALPHA, rwBLENDONE, FALSE, TRUE);
        iCameraSetFog(false);
        break;
    case eRenderStateBossBrain:
        customBits = k_ZRENDERSTATE_ZWRITE;
        xRenderStateZModesSet(FALSE, TRUE);
        break;
    case eRenderStateAlphaModelsExplicit:
        customBits = k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND;
        xRenderStateBlendModesSet(rwBLENDSRCALPHA, rwBLENDINVSRCALPHA);
        break;
    case eRenderStateUnknown:
    default:
        xFAIL_L(529);
        break;
#else
    case SDRS_Default:
    case SDRS_OpaqueModels:
    case SDRS_AlphaModels:
    case SDRS_Projectile:
        break;
    case SDRS_UI:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        break;
    case SDRS_Tide:
    case SDRS_Environment:
        customBits = k_ZRENDERSTATE_CULLMODE;
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
        break;
    case SDRS_Particles:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SHADEMODE | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
        break;
    case SDRS_Lightning:
        customBits = k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        break;
    case SDRS_SkidMark:
    case SDRS_Streak:
        customBits = k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        break;
    case SDRS_Glare:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        break;
    case SDRS_NPCVisual:
        customBits = k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        break;
    case SDRS_NPCBossMeter:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_SRCBLEND |
                     k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
        break;
    case SDRS_NPCMatter:
        customBits = k_ZRENDERSTATE_VERTEXALPHA;
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        break;
    case SDRS_Font:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_SRCBLEND |
                     k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDZERO);
        break;
    case SDRS_HUD:
        customBits = k_ZRENDERSTATE_FOG;
        iCameraSetFog(false);
        break;
    case SDRS_Bubble:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_CULLMODE;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
        break;
    case SDRS_SkyBack:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        iCameraSetFog(false);
        break;
    case SDRS_Fill:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_SRCBLEND |
                     k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_SHADEMODE | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDZERO);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
        break;
    case SDRS_OOBFade:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SHADEMODE | k_ZRENDERSTATE_ZTEST;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
        break;
    case SDRS_OOBPlayerZ:
        customBits = k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND |
                     k_ZRENDERSTATE_SHADEMODE;
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDZERO);
        break;
    case SDRS_OOBPlayerAlpha:
        customBits = k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_DESTBLEND;
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        break;
    case SDRS_OOBHand:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_SRCBLEND |
                     k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDZERO);
        break;
    case SDRS_Newsfish:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_SRCBLEND |
                     k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZTEST;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDZERO);
        break;
    case SDRS_CruiseHUD:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        break;
    case SDRS_DiscoFloorGlow:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        break;
    case SDRS_FireCards:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        break;
    case SDRS_SplashCones:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        break;
    case SDRS_Water:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        break;
    case SDRS_Grass:
        customBits = k_ZRENDERSTATE_TEXTUREADDRESS | k_ZRENDERSTATE_FOG;
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
        iCameraSetFog(false);
        break;
    case SDRS_WaterSkyDome:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_SRCBLEND |
                     k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDZERO);
        iCameraSetFog(false);
        break;
    case SDRS_LaserBeam:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        iCameraSetFog(false);
        break;
    case SDRS_Spotlight:
        customBits = k_ZRENDERSTATE_TEXTUREADDRESS | k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SRCBLEND |
                     k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
        iCameraSetFog(false);
        break;
    case SDRS_LightVolume:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        iCameraSetFog(false);
        break;
    case SDRS_Ribbon:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        iCameraSetFog(false);
        break;
    case SDRS_ScanLaser:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_CULLMODE | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND |
                     k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
        iCameraSetFog(false);
        break;
    case SDRS_HDRBeginRender:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        iCameraSetFog(false);
        break;
    case SDRS_BlurAlpha:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND;
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDZERO);
        iCameraSetFog(false);
        break;
    case SDRS_ZParPTank:
        customBits = k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        break;
    case SDRS_XPTankPool:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        break;
    case SDRS_IncrediBall:
        customBits = k_ZRENDERSTATE_TEXTUREADDRESS | k_ZRENDERSTATE_FOG;
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
        break;
    case SDRS_Frozone:
        customBits = k_ZRENDERSTATE_FOG;
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
        break;
#if !IN_JUL19
    case SDRS_SmashRing:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        break;
    case SDRS_LaserBolt:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        iCameraSetFog(false);
        break;
    case SDRS_Decal:
        customBits = k_ZRENDERSTATE_TEXTUREADDRESS | k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA |
                     k_ZRENDERSTATE_CULLMODE | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND |
                     k_ZRENDERSTATE_SHADEMODE | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEGOURAUD);
        break;
    case SDRS_PatStunRings:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_SRCBLEND |
                     k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        break;
    case SDRS_UberLaser:
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        customBits |= k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND;
        break;
#if !IN_SEP12 && !IN_SEP13
    case SDRS_GCWaterBumpGen:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        iCameraSetFog(false);
        break;
#endif
#endif
    case SDRS_Unknown:
    default:
        break;
#endif
    }

    U32 diffBits = sRSBits & ~customBits;
    if (diffBits) {
        if (diffBits & k_ZRENDERSTATE_TEXTUREFILTER) {
            RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
        }

        if (diffBits & k_ZRENDERSTATE_TEXTUREADDRESS) {
            RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSWRAP);
        }

        if (diffBits & k_ZRENDERSTATE_FOG) {
            iCameraSetFog(true);
        }

        if (diffBits & k_ZRENDERSTATE_VERTEXALPHA) {
            RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
        }

        if (diffBits & k_ZRENDERSTATE_CULLMODE) {
            RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
        }

#if RAT || ROTU
        if ((diffBits & k_ZRENDERSTATE_SRCBLEND) || (diffBits & k_ZRENDERSTATE_DESTBLEND)) {
            if (diffBits & k_ZRENDERSTATE_ZWRITE) {
                xRenderStateBlendAndZModesSet(rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, TRUE, (customBits & k_ZRENDERSTATE_ZTEST) ? FALSE : TRUE);
            }
            else if (diffBits & k_ZRENDERSTATE_ZTEST) {
                xRenderStateBlendAndZModesSet(rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, (customBits & k_ZRENDERSTATE_ZWRITE) ? FALSE : TRUE, TRUE);
            } else {
                xRenderStateBlendModesSet(rwBLENDSRCALPHA, rwBLENDINVSRCALPHA);
            }
        } else {
            if (diffBits & k_ZRENDERSTATE_ZWRITE) {
                xRenderStateZModesSet(TRUE, (customBits & k_ZRENDERSTATE_ZTEST) ? FALSE : TRUE);
            }
            else if (diffBits & k_ZRENDERSTATE_ZTEST) {
                xRenderStateZModesSet((customBits & k_ZRENDERSTATE_ZWRITE) ? FALSE : TRUE, TRUE);
            }
        }
#else
        if (diffBits & k_ZRENDERSTATE_SRCBLEND) {
            RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
        }

        if (diffBits & k_ZRENDERSTATE_DESTBLEND) {
            RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
        }
#endif

        if (diffBits & k_ZRENDERSTATE_SHADEMODE) {
            RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEGOURAUD);
        }

#if !RAT && !ROTU
        if (diffBits & k_ZRENDERSTATE_ZWRITE) {
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
        }

        if (diffBits & k_ZRENDERSTATE_ZTEST) {
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
        }
#endif
    }

    sRSBits = customBits;
}

void zRenderStateSetDirty(U32 bits)
{
    sRSBits |= bits;
}
