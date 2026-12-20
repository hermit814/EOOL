#include "xCommon.h"
#include "zIncrediSlam.h"

#include "xDebugTweak.h"
#include "xEntMotion.h"
#include "xHud.h"
#include "xIM.h"
#include "xPad.h"
#include "xPtankPool.h"
#include "xRenderState.h"
#include "xScene.h"
#include "xScrFx.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xstransvc.h"
#include "xSurface.h"
#include "xutil.h"
#include "zBomb.h"
#include "zCommonPlayer.h"
#include "zGlobals.h"
#include "zNPCCommon.h"
#include "zScene.h"
#include "zSurface.h"
#if ROTU
#include "xSpacePartitionTree.h"
#endif
#if !RAT && !ROTU
#include "xCam.h"
#include "xRumbleManager.h"
#include "xScreenWarp.h"
#if IN_JUL19
#include "zCam.h"
#endif
#include "zHashes.h"
#include "zMain.h"
#endif

#include "decomp.h"

#define INCREDISLAM_MAX_ACTIVE 4 // GUESSED NAME

S32 zIncrediSlam::isStartOnKey;
xTWEAKABLE F32 shake_time = 0.25f;
xTWEAKABLE F32 shake_mag = 2.0f;
xTWEAKABLE F32 shake_cycle_max = 0.01f;
xTWEAKABLE F32 shake_rot_mag = 0.05f;
xTWEAKABLE F32 shake_radius = 0.0f;
U32 tweakSlamWaveTextureID;
U32 tweakSlamParticleTextureID;
zIncrediSlam::config zIncrediSlam::default_config;

void* zIncrediSlam::operator new(size_t size)
{
    zIncrediSlamMgr* mgr = zIncrediSlamMgr::Get();
    return mgr->GetMem(size);
}

zIncrediSlam::zIncrediSlam()
{
    texScroll = 0.0f;
    nextParticle = 0;

    particles = (WaveParticle*)(((U32)particleMem + 15) & ~15);

    for (S32 p = 0; p < INCREDISLAM_MAX_PARTICLES; p++) {
        particles[p].active = 0;
    }

    color.r = 0xFF;
    color.g = 0xFF;
    color.b = 0xFF;
    isFirstPass = true;
    friction = 0.0f;

#if RAT || ROTU
    default_config.SetDefaults();
#else
    tweakSlamParticleTextureID = xStrHash("IncrediSlamDust");
    tweakSlamWaveTextureID = xStrHash("IncrediSlamShockwave");

    default_config.use_scroll = true;
    default_config.gravity = 9.8f;
    default_config.start_alpha = 1.0f;
    default_config.delta_rot = 10.0f;
    default_config.genParTime = 0.01f;
    default_config.num_waves = 3;
    default_config.particleTex = (RwTexture*)xSTFindAsset(tweakSlamParticleTextureID);
#if !IN_JUL19
    default_config.decalDefault = (RwTexture*)xSTFindAsset(xStrHash("WallCrackDecal"));
    default_config.decalConcrete = (RwTexture*)xSTFindAsset(xStrHash("WallCrackDecal"));
    default_config.decalDirt = (RwTexture*)xSTFindAsset(xStrHash("WallCrackDecal"));
    default_config.decal_size = 3.0f;
#endif

    RwTexture* tex = (RwTexture*)xSTFindAsset(tweakSlamWaveTextureID);
#if IN_JUL19
    default_config.textureRaster = RwTextureGetRaster(tex);
#else
    if (tex) {
        default_config.textureRaster = RwTextureGetRaster(tex);
    }
#endif

    default_config.waveParams.speed = 80.0f;
    default_config.waveParams.life = 0.6f;
    default_config.waveParams.fadetime = 0.55f;
    default_config.waveParams.gentime = 0.038f;
    default_config.waveParams.parGenProb = 0.2f;
    default_config.waveParams.velMul.x = 1.0f;
    default_config.waveParams.velMul.y = 1.0f;
    default_config.waveParams.velMul.z = 1.0f;
    default_config.waveParams.velAdd.x = 0.0f;
    default_config.waveParams.velAdd.y = 1.5f;
    default_config.waveParams.velAdd.z = 0.0f;
    default_config.waveParams.startSize = 0.4f;
    default_config.waveParams.endSize = 0.6f;
    default_config.waveParams.plife = 0.4f;
    default_config.waveParams.pfadetime = 0.1f;
    default_config.waveParams.height = 1.0f;
    default_config.waveParams.scrollSpeed = 0.07f;

    default_config.center.decalTime = 10.0f;
    default_config.center.timeInit = 1.3f;
    default_config.center.genTimeInit = 0.01f;
    default_config.center.radius = 1.0f;
    default_config.center.velMul.x = 4.0f;
    default_config.center.velMul.y = 4.0f;
    default_config.center.velMul.z = 4.0f;
    default_config.center.velAdd.x = 0.0f;
    default_config.center.velAdd.y = 8.0f;
    default_config.center.velAdd.z = 0.0f;
    default_config.center.startSize = 0.3f;
    default_config.center.endSize = 0.4f;
    default_config.center.plife = 0.6f;
    default_config.center.pfadetime = 0.3f;
    default_config.center.enable = FALSE;
#endif

    hitPoints = 200;
    hitRadius = 4.0f;
    isActive = false;
    isStartOnKey = FALSE;

    AddTweaks("FX|Incredislam|", &default_config);
}

#if RAT || ROTU
void zIncrediSlam::config::SetDefaults()
{
    tweakSlamParticleTextureID = xStrHash("IncrediSlamDust");
    tweakSlamWaveTextureID = xStrHash("IncrediSlamShockwave");

    use_scroll = true;
    shake_camera = false;
    gravity = 9.8f;
    start_alpha = 1.0f;
    delta_rot = 10.0f;
    genParTime = 0.01f;
    num_waves = 3;
    particleTex = (RwTexture*)xSTFindAsset(tweakSlamParticleTextureID);
    decalDefault = (RwTexture*)xSTFindAsset(xStrHash("WallCrackDecal"));
    decalConcrete = (RwTexture*)xSTFindAsset(xStrHash("WallCrackDecal"));
    decalDirt = (RwTexture*)xSTFindAsset(xStrHash("WallCrackDecal"));
    decal_size = 4.5f;

    RwTexture* tex = (RwTexture*)xSTFindAsset(tweakSlamWaveTextureID);
    if (tex) {
        textureRaster = RwTextureGetRaster(tex);
    }

    waveParams.speed = 160.0f;
    waveParams.life = 0.3f;
    waveParams.fadetime = 1.0f;
    waveParams.gentime = 0.038f;
    waveParams.parGenProb = 0.2f;
    waveParams.velMul.x = 1.0f;
    waveParams.velMul.y = 1.0f;
    waveParams.velMul.z = 1.0f;
    waveParams.velAdd.x = 0.0f;
    waveParams.velAdd.y = 1.5f;
    waveParams.velAdd.z = 0.0f;
    waveParams.startSize = 0.4f;
    waveParams.endSize = 0.6f;
    waveParams.plife = 0.4f;
    waveParams.pfadetime = 0.1f;
    waveParams.height = 1.0f;
    waveParams.scrollSpeed = 0.07f;

    center.decalTime = 10.0f;
    center.timeInit = 1.3f;
    center.genTimeInit = 0.01f;
    center.radius = 1.0f;
    center.velMul.x = 4.0f;
    center.velMul.y = 4.0f;
    center.velMul.z = 4.0f;
    center.velAdd.x = 0.0f;
    center.velAdd.y = 8.0f;
    center.velAdd.z = 0.0f;
    center.startSize = 0.3f;
    center.endSize = 0.4f;
    center.plife = 0.6f;
    center.pfadetime = 0.3f;
    center.enable = FALSE;
}
#endif

void zIncrediSlam::Update(F32 dt)
{
    isCulled = Cull();

    if (isFirstPass) {
        isFirstPass = false;
        Init();
    }

    if (isActive) {
        isFinished = true;

        UpdateParticles(dt);
        if (!isCulled) {
            UpdatePTankPool();
        }
        UpdateWaves(dt);

        if (isFinished) {
            isActive = false;
        }
    }
}

bool zIncrediSlam::Cull()
{
#if IN_JUL19
    xMat4x3 mat = zCamGetMatrix();
    xVec3 pos = startMat.pos;
    F32 dist2 = xVec3Dist2(&pos, &mat.pos);
    if (dist2 > xsqr(30.0f)) {
        return true;
    }

    if (dist2 > xsqr(20.0f)) {
        cullFade = 1.0f - (dist2 - xsqr(20.0f)) / (xsqr(30.0f) - xsqr(20.0f));
    } else {
        cullFade = 1.0f;
    }

    xIF_SPHERE_VISIBLE(pos.m_RwV3d, 3.0f) {
        return false;
    }

    return true;
#else
    cullFade = 1.0f;
    return false;
#endif
}

void zIncrediSlam::Render()
{
    if (isActive) {
        if (!isCulled) {
            RenderWave();
        }
    }
}

void zIncrediSlam::Init()
{
    static const xDecal::curve_node footstep_curve[] = {
#if IN_JUL19
        { 0.0f, { 1.0f, 1.0f, 1.0f, 0.6f, 1.0f, 1.0f } },
        { 0.65f, { 1.0f, 1.0f, 1.0f, 0.4f, 1.0f, 1.0f } },
#else
        { 0.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } },
        { 0.01f, { 1.0f, 1.0f, 1.0f, 0.8f, 1.0f, 1.0f } },
#endif
        { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } },
    };

    curve.reset(6, footstep_curve, ARRAY_LENGTH(footstep_curve));

    ec.owner = IDTAG('S','L','A','M');
    ec.flags = xDecal::emit_context::FLAG_ANIM_COLOR;
    ec.priority = 0;
    ec.max_dist = 0.2f;
#if IN_JUL19
    ec.size.assign(2.0f, 2.0f);
#endif
    ec.blend_mode = xDecal::BLEND_MODE_AVERAGE;
    ec.uv[0].assign(0.0f, 0.0f);
    ec.uv[1].assign(1.0f, 1.0f);
    ec.curve = &curve;

#if IN_JUL19
    decalDefault = (RwTexture*)xSTFindAsset(xStrHash("WallCrackDecal"));
    decalConcrete = (RwTexture*)xSTFindAsset(xStrHash("WallCrackDecal"));
    decalDirt = (RwTexture*)xSTFindAsset(xStrHash("WallCrackDecal"));
#endif
    sound = xSndMgrGetSoundGroup(xStrHash("IncredislamGroup"));
}
void zIncrediSlam::AddTweaks(const char* prefix, config* slam)
{
    xAUTOTWEAK_BOOL_VAR(prefix, slam->use_scroll, NULL, NULL, 0, true);
#if RAT || ROTU
    xAUTOTWEAK_BOOL_VAR(prefix, slam->shake_camera, NULL, NULL, 0, true);
#endif
    xAUTOTWEAK_VAR(prefix, slam->gravity, -1000.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->delta_rot, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->start_alpha, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->genParTime, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->num_waves, 0, INCREDISLAM_MAX_WAVES, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->waveParams.height, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->waveParams.life, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->waveParams.speed, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->waveParams.fadetime, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->waveParams.gentime, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->waveParams.scrollSpeed, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->waveParams.plife, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->waveParams.pfadetime, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->waveParams.startSize, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->waveParams.endSize, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->waveParams.velMul, 0, 0, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->waveParams.velAdd, 0, 0, NULL, NULL, 0, true);

    xAUTOTWEAK_VAR(prefix, slam->center.enable, 0, 1, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->center.decalTime, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->center.timeInit, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->center.genTimeInit, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->center.radius, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->center.plife, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->center.pfadetime, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->center.startSize, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->center.endSize, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->center.velMul, 0, 0, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, slam->center.velAdd, 0, 0, NULL, NULL, 0, true);

    xAUTOTWEAK_VAR(prefix, shake_time, 0.0f, 10.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, shake_mag, 0.0f, 10.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, shake_cycle_max, 0.0f, 10.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, shake_rot_mag, 0.0f, 10.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, shake_radius, 0.0f, 10.0f, NULL, NULL, 0, true);
}

void zIncrediSlam::UpdatePTankPool()
{
    ptank_pool__pos_color_size_rot pool;
    pool.rs.texture = cfg->particleTex;
    pool.rs.src_blend = rwBLENDSRCALPHA;
    pool.rs.dst_blend = rwBLENDINVSRCALPHA;
    pool.rs.flags = 0;
    pool.reset();

    S32 p = 0;
    for (; p < INCREDISLAM_MAX_PARTICLES;) {
        WaveParticle& particle = particles[p];
        if (particle.active) {
            xASSERT_L(315, ((U32)&particle.pos & 0xf) == 0);

            xIF_SPHERE_VISIBLE(particle.pos.m_RwV3d, 1.0f) {
                pool.next();
                if (!pool.valid()) {
                    break;
                }

                *pool.pos = particle.pos;
                pool.SetRot(particle.rot);
                *pool.color = particle.col;
                pool.size->assign(particle.w, particle.h);
            }
        }
        p++;
    }

    pool.flush();
}

void zIncrediSlam::GenerateParticle(xVec3& pos, xVec3& vel, F32 size, F32 deltaSize, F32 life, F32 fadeTime, F32 alpha)
{
#if RAT || ROTU
    return;
#endif

    WaveParticle& particle = particles[nextParticle];
    if (!particle.active) {
        particle.alpha = alpha;
        particle.fadeTime = fadeTime;
        particle.pos = pos;
        particle.vel = vel;
        particle.col.r = 128;
        particle.col.g = 128;
        particle.col.b = 128;
        particle.col.a = alpha;
        particle.w = size;
        particle.h = size;
        particle.rot = M_PI * (2.0f * xurand()) - M_PI;
        particle.deltaRot = cfg->delta_rot * (M_PI * (2.0f * xurand()));
        particle.deltaSize = deltaSize;
        particle.life = life;
        particle.lifeAtStart = life;
        particle.active = 1;

        nextParticle++;
        if (nextParticle == INCREDISLAM_MAX_PARTICLES) {
            nextParticle = 0;
        }
    }
}

void zIncrediSlam::UpdateParticles(F32 dt)
{
    for (S32 p = 0; p < INCREDISLAM_MAX_PARTICLES; p++) {
        WaveParticle& particle = particles[p];
        if (particle.active) {
            isFinished = false;

            if (particle.life <= 0.0f) {
                particle.active = 0;
            } else {
                xVEC3ADDSCALETO(particle.pos, particle.vel, dt);
                particle.vel.y -= cfg->gravity * dt;
                particle.w += particle.deltaSize * dt;
                particle.h += particle.deltaSize * dt;
                particle.rot += particle.deltaRot * dt;
                if (particle.rot > M_PI) {
                    particle.rot -= 2.0f * M_PI;
                }

                F32 fadeTime = particle.lifeAtStart - particle.fadeTime;
                if (particle.life <= fadeTime) {
                    particle.col.a = particle.alpha * (particle.life / fadeTime);
                }
                particle.life -= dt;
            }
        }
    }
}

inline bool zIncrediSlam::IsActive()
{
    return isActive;
}

#if !IN_JUL19
inline void zIncrediSlam::SetInactive()
{
    isActive = false;
}
#endif

#if RAT || ROTU
void zIncrediSlam::Start(const xMat4x3& _startMat, F32 _hitRadius, S16 _hitPoints, config* new_cfg, xEnt* _owner, bool drawDecal, zHitSource _hitSource)
#else
void zIncrediSlam::Start(const xMat4x3& _startMat, F32 _hitRadius, S16 _hitPoints, config* new_cfg, xEnt* _owner, bool drawDecal)
#endif
{
    owner = _owner;
    cfg = new_cfg;
    hitRadius = _hitRadius;
    hitPoints = _hitPoints;
#if RAT || ROTU
    hitSource = _hitSource;
#endif

    xScene& scene = *globals.sceneCur;
#if RAT
    zCommonPlayer* player = (zCommonPlayer*)CURPLAYERS[0];
#elif ROTU
    zCommonPlayer* player = (zCommonPlayer*)CURPLAYERS.GetMrI();
#else
    zCommonPlayer* player = (zCommonPlayer*)ZPLAYER;
#endif

    startMat = _startMat;
    scaleOfEffect = xVec3Length(&startMat.right);
    scaleOfEffect *= xVec3Length(&startMat.up);
    scaleOfEffect *= xVec3Length(&startMat.at);
    if (scaleOfEffect < 0.001f) {
        scaleOfEffect = 0.001f;
    }
    nextWave = cfg->num_waves;
    waveTimer = 0.0f;
    cfg->center.pos = startMat.pos;
    cfg->center.time = cfg->center.timeInit;

    if (drawDecal) {
#if !IN_JUL19
        static xTWEAKABLE F32 cast_dist = 0.5f;
        static xTWEAKABLE F32 upbias = 0.25f;
#endif
        xRay3 ray;
        ray.origin = cfg->center.pos;
#if !IN_JUL19
        ray.origin.y += upbias;
#endif
        ray.dir.x = 0.0f;
        ray.dir.y = -1.0f;
        ray.dir.z = 0.0f;
        ray.min_t = 0.0f;
#if IN_JUL19
        ray.max_t = 0.1f;
#else
        ray.max_t = cast_dist;
#endif
        ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

        xCollis coll;
        coll.flags = k_HIT_CALC_DIST | k_HIT_CALC_NORM;
#if IN_JUL19
        xRayHitsSceneFlags(&scene, &ray, &coll, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_ENV);
#else
        xRayHitsSceneFlags(&scene, &ray, &coll, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
#endif

        if (coll.flags & k_HIT_IT) {
            xMat4x3 mat;

#if IN_JUL19
            xMat3x3LookVec3(mat, coll.norm);
            xMat4x3 matB;
            xMat3x3RotY(&matB, 2.0f * (M_PI * xurand()));
            xMat3x3Mul(&mat, &mat, &matB);
            xVEC3ADDSCALE(mat.pos, ray.origin, ray.dir, coll.dist);

            xSurface* surface = player->GetFloorSurface();
            ec.texture = decalDefault;
#else
            F32 rot = 2.0f * (M_PI * xurand());
            F32 cr = icos(rot), cs = isin(rot);
            mat.right.assign(cr, 0.0f, cs);
            mat.up.assign(-cs, 0.0f, cr);
            mat.at.assign(0.0f, -1.0f, 0.0f);
            xVEC3ADDSCALE(mat.pos, ray.origin, ray.dir, coll.dist);
            mat.pos.y += upbias;

            ec.max_dist = cast_dist;

            xSurface* surface = player->GetFloorSurface();
            ec.texture = cfg->decalDefault;
#endif
            const zSurfaceProps* sp = (const zSurfaceProps*)surface->moprops;
            if (sp && sp->asset) {
                U32 surfaceType = sp->asset->surf_type;
                if (surfaceType == 6) {
#if IN_JUL19
                    ec.texture = decalDirt;
#else
                    ec.texture = cfg->decalDirt;
#endif
                } else {
#if IN_JUL19
                    ec.texture = decalConcrete;
#else
                    ec.texture = cfg->decalConcrete;
#endif
                }
            }

            ec.life = cfg->center.decalTime;
#if !IN_JUL19
            ec.size.assign(cfg->decal_size, cfg->decal_size);
#endif

            xDecal::emit(ec, mat, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
        }
    }

#if RAT || ROTU
    if (cfg->shake_camera) {
        xCameraFXShake(shake_time, shake_mag, shake_cycle_max, shake_rot_mag, shake_radius, &cfg->center.pos, NULL, true);
    }
#else
    xCameraFXShake(shake_time, shake_mag, shake_cycle_max, shake_rot_mag, shake_radius, &cfg->center.pos, NULL, false);
    xScreenWarp::emit(cfg->center.pos, 1.0f, 0.8f, xScreenWarp::TYPE_RIPPLE, 2.0f, 20.0f, 0);
#endif

    xSndMgrPlay(sound, 0, NULL);

    isActive = true;

    SendDamage();
}

void zIncrediSlam::UpdateWaves(F32 dt)
{
    if (nextWave) {
        if (waveTimer == 0.0f) {
            nextWave--;

            waveTimer = cfg->waveParams.gentime;

            F32 lengthA = -cfg->waveParams.height;
            F32 lengthB;
            F32 dLength;
            F32 angleA;
            F32 velY;
            F32 velDY;
            S32 i, j;
            F32 angleB;
            for (i = 0, velY = 0.0f, velDY = 0.02f, angleA = 0.0f; i < INCREDISLAM_WAVE_LAYERS; i++, velY += velDY, velDY += 0.02f, angleA += M_PI * 10.0f / 180.0f) {
                F32 cosA = lengthA * icos(angleA);
                F32 sinA = lengthA * isin(angleA);
                lengthB = 0.01f;
                dLength = 20.0f * (lengthB / 20.0f);
                F32 ddLength = 2.0f * (-dLength / 20.0f);
                for (j = 0, angleB = 0.0f; j < INCREDISLAM_LAYER_POINTS; j++, lengthB += dLength, dLength += ddLength, angleB += 2.0f * M_PI / (INCREDISLAM_LAYER_POINTS - 1)) {
                    F32 cosB = icos(angleB);
                    F32 sinB = isin(angleB);
                    xVec3& pos = wave[nextWave].layer[i].point[j].pos;
                    pos.x = cosA * sinB - lengthB * sinB;
                    pos.y = sinA - lengthA;
                    pos.z = cosA * cosB - lengthB * cosB;
                    xVec3& vel = wave[nextWave].layer[i].point[j].vel;
                    vel.x = (-0.05f * sinB) * (cfg->waveParams.speed - 15.0f * (cfg->num_waves - nextWave));
                    vel.y = velY;
                    vel.z = (-0.05f * cosB) * (cfg->waveParams.speed - 15.0f * (cfg->num_waves - nextWave));

                    xMat4x3ToWorld(&pos, &startMat, &pos);
                    xMat3x3RMulVec(&vel, &startMat, &vel);
                }
            }
            wave[nextWave].enabled = true;
            wave[nextWave].life = cfg->waveParams.life;
            wave[nextWave].particleGenTime = 0.0f;
            wave[nextWave].particleGenDeltaTime = cfg->genParTime / scaleOfEffect;
        } else {
            waveTimer -= dt;
            if (waveTimer < 0.0f) {
                waveTimer = 0.0f;
            }
        }
    }

    for (S32 w = 0; w < cfg->num_waves; w++) {
        if (wave[w].enabled) {
            isFinished = false;

            if (wave[w].life / cfg->waveParams.life < cfg->waveParams.fadetime) {
                wave[w].alpha = cullFade * ((wave[w].life / cfg->waveParams.life) / cfg->waveParams.fadetime);
            } else {
                wave[w].alpha = cullFade;
            }

            for (S32 i = 0; i < INCREDISLAM_WAVE_LAYERS; i++) {
                for (S32 j = 0; j < INCREDISLAM_LAYER_POINTS; j++) {
                    xVEC3ADDSCALETO(wave[w].layer[i].point[j].pos, wave[w].layer[i].point[j].vel, dt);
                }
            }

            wave[w].life -= dt;
            if (wave[w].life <= 0.0f) {
                wave[w].enabled = false;
            }

            wave[w].particleGenTime -= dt;
            while (wave[w].particleGenTime < 0.0f) {
                xVec3 pos, vel;

                S32 i = INCREDISLAM_WAVE_LAYERS * xurand();
                S32 j = INCREDISLAM_LAYER_POINTS * xurand();
                pos.x = wave[w].layer[i].point[j].pos.x + 0.2f * xurand();
                pos.y = wave[w].layer[i].point[j].pos.y + 0.2f * xurand();
                pos.z = wave[w].layer[i].point[j].pos.z + 0.2f * xurand();
                vel.x = cfg->waveParams.velMul.x * (xurand() - 0.5f) + cfg->waveParams.velAdd.x;
                vel.y = cfg->waveParams.velMul.y * (xurand() - 0.5f) + cfg->waveParams.velAdd.y;
                vel.z = cfg->waveParams.velMul.z * (xurand() - 0.5f) + cfg->waveParams.velAdd.z;
                F32 deltaSize;
#if RAT || ROTU || IN_RETAIL
                if (cfg->waveParams.plife != 0.0f)
                    deltaSize = (cfg->waveParams.endSize - cfg->waveParams.startSize) / cfg->waveParams.plife;
                else
                    deltaSize = cfg->waveParams.endSize - cfg->waveParams.startSize;
#else
                deltaSize = (cfg->waveParams.endSize - cfg->waveParams.startSize) / cfg->waveParams.plife;
#endif
                GenerateParticle(pos, vel, cfg->waveParams.startSize, deltaSize, cfg->waveParams.plife, cfg->waveParams.pfadetime, 255.0f * cfg->start_alpha);
                wave[w].particleGenTime += wave[w].particleGenDeltaTime;
            }
        }
    }

    if (cfg->center.enable && cfg->center.time > 0.0f) {
        cfg->center.genTime -= dt;
        while (cfg->center.genTime < 0.0f) {
            xVec3 pos, vel;
            F32 angle = M_PI * (2.0f * xurand());

            pos.x = cfg->center.radius * isin(angle) * xurand() + cfg->center.pos.x;
            pos.y = cfg->center.pos.y;
            pos.z = cfg->center.radius * icos(angle) * xurand() + cfg->center.pos.z;

            vel.x = cfg->center.velMul.x * (xurand() - 0.5f) + cfg->center.velAdd.x;
            vel.y = cfg->center.velMul.y * (xurand() - 0.5f) + cfg->center.velAdd.y;
            vel.z = cfg->center.velMul.z * (xurand() - 0.5f) + cfg->center.velAdd.z;

            F32 deltaSize;
#if RAT || ROTU || IN_RETAIL
            if (cfg->center.plife != 0.0f)
                deltaSize = (cfg->center.endSize - cfg->center.startSize) / cfg->center.plife;
            else
                deltaSize = cfg->center.endSize - cfg->center.startSize;
#else
            deltaSize = (cfg->center.endSize - cfg->center.startSize) / cfg->center.plife;
#endif
#if !IN_JUL19
            GenerateParticle(pos, vel, cfg->center.startSize, deltaSize, cfg->center.plife, cfg->center.pfadetime, 255.0f);
#endif

            cfg->center.genTime += cfg->center.genTimeInit;
        }
        cfg->center.time -= dt;
    }
}

void zIncrediSlam::RenderWave()
{
    BeginRender();

    texScroll = 0.0f;

    RwIm3DVertex vert[INCREDISLAM_LAYER_POINTS * 2];
    xColor color1 = { 0xFF, 0xFF, 0xFF, 0xFF };
    xColor color2 = { 0xFF, 0xFF, 0xFF, 0xFF };
    F32 alphaTable[] = { 0.0f, 128.0f, 255.0f, 200.0f, 160.0f, 120.0f, 80.0f, 40.0f, 0.0f };
    if (cfg->textureRaster) {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)cfg->textureRaster);
    }

    texScroll -= cfg->waveParams.scrollSpeed;
    if (texScroll < 0.0f) {
        texScroll += 1.0f;
    }

    for (S32 w = 0; w < cfg->num_waves; w++) {
        if (wave[w].enabled) {
            F32 t = 0.0f;

            for (S32 strip = 0; strip < INCREDISLAM_WAVE_LAYERS - 1; strip++) {
                xASSERT_L(746, (strip + 1) < (sizeof(alphaTable) / sizeof(alphaTable[0])));
                color1.a = wave[w].alpha * alphaTable[strip];
                color2.a = wave[w].alpha * alphaTable[strip + 1];

                t += 0.125f;
                if (t >= 1.0f) {
                    t = 0.0f;
                }
                F32 s = 0.0f;

                for (S32 p = 0; p < INCREDISLAM_LAYER_POINTS; p++) {
                    SetVert(vert[p * 2], wave[w].layer[strip].point[p].pos, s, t + texScroll, color1);
                    SetVert(vert[p * 2 + 1], wave[w].layer[strip + 1].point[p].pos, s, 0.125f + t + texScroll, color2);

                    s = (s == 0.0f) ? 1.0f : 0.0f;
                }

#if IN_JUL19
                RwIm3DTransform(vert, INCREDISLAM_LAYER_POINTS * 2, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
                RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
                RwIm3DEnd();
#else
                xIMRenderLegacy(vert, INCREDISLAM_LAYER_POINTS * 2, NULL, rwPRIMTYPETRISTRIP);
#endif
            }
        }
    }

    EndRender();
}

inline void zIncrediSlam::SetVert(RwIm3DVertex& vert, const xVec3& loc, F32 u, F32 v, xColor color)
{
    RwIm3DVertexSetPos(&vert, loc.x, loc.y, loc.z);
    RwIm3DVertexSetU(&vert, u);
    RwIm3DVertexSetV(&vert, v);
    RwIm3DVertexSetRGBA(&vert, color.r, color.g, color.b, color.a);
}

void zIncrediSlam::SendDamage()
{
    if (hitPoints != 0) {
#if RAT || ROTU
        sphere_damage(owner, startMat.pos, hitRadius, 0, hitPoints, 6.0f, 10.0f, hitSource, zHT_GENERAL);
#else
        sphere_damage(owner, startMat.pos, hitRadius, 0, hitPoints, 6.0f, 10.0f);
#endif
    }
}

#if !RAT && !ROTU
struct
{
    RwRaster* raster;
    RwBool zwriteenable;
    RwBool ztestenable;
    RwBool fogenable;
    RwBool vertexalphaenable;
    RwShadeMode shademode;
    RwCullMode cullmode;
    RwBlendFunction srcblend;
    RwBlendFunction destblend;
    RwTextureAddressMode textureaddress;
} old_rsB;
#endif

void zIncrediSlam::BeginRender()
{
#if !RAT && !ROTU
    RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &old_rsB.zwriteenable);
    RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &old_rsB.ztestenable);
    RwRenderStateGet(rwRENDERSTATEFOGENABLE, &old_rsB.fogenable);
    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &old_rsB.vertexalphaenable);
    RwRenderStateGet(rwRENDERSTATESHADEMODE, &old_rsB.shademode);
    RwRenderStateGet(rwRENDERSTATECULLMODE, &old_rsB.cullmode);
    RwRenderStateGet(rwRENDERSTATESRCBLEND, &old_rsB.srcblend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &old_rsB.destblend);
    RwRenderStateGet(rwRENDERSTATETEXTUREADDRESS, &old_rsB.textureaddress);

    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSWRAP);
#endif
}

void zIncrediSlam::EndRender()
{
#if !RAT && !ROTU
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)old_rsB.zwriteenable);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)old_rsB.ztestenable);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)old_rsB.fogenable);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)old_rsB.vertexalphaenable);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)old_rsB.shademode);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)old_rsB.cullmode);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)old_rsB.srcblend);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)old_rsB.destblend);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)old_rsB.textureaddress);
#endif
}

zIncrediSlamMgr* zIncrediSlamMgr::incrediSlamMgr;

inline zIncrediSlamMgr* zIncrediSlamMgr::Get()
{
    if (incrediSlamMgr == NULL) {
#if RAT || ROTU
        incrediSlamMgr = xMEMNEW(eMemMgrTag_IncrediSlam) zIncrediSlamMgr;
#else
        incrediSlamMgr = new zIncrediSlamMgr;
#endif
    }
    return incrediSlamMgr;
}

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE(
    "incrediSlamMgr == NULL",
    "Attempted to create the incredislam manager when it has already been created")
#endif

void zIncrediSlamMgr::Remove()
{
    if (incrediSlamMgr) {
#if RAT || ROTU
        incrediSlamMgr = NULL;
#else
        delete incrediSlamMgr;
#endif
    }
}

#if !IN_JUL19
void zIncrediSlamMgr::Reset()
{
    if (incrediSlamMgr) {
        zIncrediSlam* incrediSlam = incrediSlamMgr->usedList;

        while (incrediSlam) {
            incrediSlam->SetInactive();
            incrediSlam = incrediSlam->next;
        }
    }
}
#endif

#if !RAT && !ROTU
void* zIncrediSlamMgr::operator new(size_t size)
{
    return xMEMALLOC(size, 0, 0, 0);
}

void zIncrediSlamMgr::operator delete(void*)
{
}
#endif

zIncrediSlamMgr::zIncrediSlamMgr()
{
#if !RAT && !ROTU
    rumble = (xRumble::effect*)zSceneFindObject(HASH_INCREDISLAM_ATTACK);
#endif
    isFirstGet = true;
}

zIncrediSlamMgr::~zIncrediSlamMgr()
{
    incrediSlamMgr = NULL;
}

zIncrediSlam* zIncrediSlamMgr::GetMem(size_t size)
{
    if (isFirstGet) {
        zIncrediSlam* mem = (zIncrediSlam*)xMEMALLOC_L(size * INCREDISLAM_MAX_ACTIVE, 0, eMemMgrTag_IncrediSlam, 0, 904);
        xASSERT_FMT_L(905, mem != NULL, "Out of memory for incredislam");
        if (mem == NULL) {
            return NULL;
        }

        isFirstGet = false;

        freeList = mem;
        usedList = NULL;

        zIncrediSlam* prev = NULL;

        for (U32 i = 0; i < INCREDISLAM_MAX_ACTIVE - 1; i++) {
            mem->prev = prev;
            prev = mem;
            prev->next = ++mem;
        }
        mem->prev = prev;
        mem->next = NULL;
    }

    xASSERT_FMT_L(937, freeList != NULL, "Too many incredislams active at the same time");

#if !IN_JUL19
    if (freeList == NULL) {
        freeList = (zIncrediSlam*)xMEMALLOC_L(size, 0, eMemMgrTag_IncrediSlam, 0, 942);
        freeList->prev = NULL;
        freeList->next = NULL;
    }
#endif

    zIncrediSlam* mem = freeList;
    if (freeList->next) {
        freeList->next->prev = NULL;
    }
    freeList = freeList->next;

    if (usedList) {
        usedList->prev = mem;
    }
    mem->prev = NULL;
    mem->next = usedList;
    usedList = mem;

    return mem;
}

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE(
    "usedList != 0L",
    "usedList != NULL")
#endif

void zIncrediSlamMgr::Update(F32 dt)
{
#if RAT || ROTU
    if (zIncrediSlam::isStartOnKey) {
#if RAT
        zPlayer* player = CURPLAYERS[0];
#else
        zPlayer* player = CURPLAYERS.GetMrI();
#endif
        S32 port = player->GetPad()->GetPadPort();
        xASSERT_L(1006, port != -1);
        if (mPad[port].pressed & k_XPAD_LEFT) {
            StartSlam(player->frame->mat, 4.0f, 200, &zIncrediSlam::default_config, CURPLAYERS[0], true, zHS_INCREDISLAM_LEVEL1);
        }
    }
#else
    xPad* pad = globals.pad[globals.currentActivePad];
    xPad* pad1 = globals.pad1;

    if (zIncrediSlam::isStartOnKey) {
        if ((pad->pressed & k_XPAD_LEFT) || (pad1 && (pad1->pressed & k_XPAD_L2))) {
            StartSlam(ZPLAYER->frame->mat, 4.0f, 200, &zIncrediSlam::default_config, ZPLAYER, true);
        }
    }
#endif

    if (incrediSlamMgr) {
        incrediSlamMgr->_Update(dt);
    }
}

void zIncrediSlamMgr::_Update(F32 dt)
{
    zIncrediSlam* incrediSlam = usedList;
    while (incrediSlam) {
        incrediSlam->Update(dt);
        incrediSlam = incrediSlam->next;
    }
}

void zIncrediSlamMgr::Render()
{
    if (incrediSlamMgr) {
        incrediSlamMgr->_Render();
    }
}

void zIncrediSlamMgr::_Render()
{
    zIncrediSlam* incrediSlam = usedList;

    while (incrediSlam) {
        incrediSlam->Render();
        incrediSlam = incrediSlam->next;
    }
}

#if RAT || ROTU
bool zIncrediSlamMgr::StartSlam(const xMat4x3& startMat, F32 hitRadius, S16 hitPoints, zIncrediSlam::config* cfg, xEnt* owner, bool drawDecal, zHitSource hitSource)
#else
bool zIncrediSlamMgr::StartSlam(const xMat4x3& startMat, F32 hitRadius, S16 hitPoints, zIncrediSlam::config* cfg, xEnt* owner, bool drawDecal)
#endif
{
    if (incrediSlamMgr) {
#if RAT || ROTU
        return incrediSlamMgr->_StartSlam(startMat, hitRadius, hitPoints, cfg, owner, drawDecal, hitSource);
#else
        return incrediSlamMgr->_StartSlam(startMat, hitRadius, hitPoints, cfg, owner, drawDecal);
#endif
    }
    return false;
}

#if RAT || ROTU
bool zIncrediSlamMgr::_StartSlam(const xMat4x3& startMat, F32 hitRadius, S16 hitPoints, zIncrediSlam::config* cfg, xEnt* owner, bool drawDecal, zHitSource hitSource)
#else
bool zIncrediSlamMgr::_StartSlam(const xMat4x3& startMat, F32 hitRadius, S16 hitPoints, zIncrediSlam::config* cfg, xEnt* owner, bool drawDecal)
#endif
{
    zIncrediSlam* incrediSlam = usedList;

#if !RAT && !ROTU
    xRumble::Manager::Get().Add(globals.pad0, rumble);
#endif

    while (incrediSlam) {
        if (!incrediSlam->IsActive()) {
#if RAT || ROTU
            incrediSlam->Start(startMat, hitRadius, hitPoints, cfg, owner, drawDecal, hitSource);
#else
            incrediSlam->Start(startMat, hitRadius, hitPoints, cfg, owner, drawDecal);
#endif
            return true;
        }
        incrediSlam = incrediSlam->next;
    }
    return false;
}
