#pragma once

#include "AnmManager.hpp"
#include "ZunResult.hpp"

typedef i32 (*EffectCallback)(struct Effect *);

struct Effect
{
    AnmVm vm;
    D3DXVECTOR3 pos;
    D3DXVECTOR3 custom;
    D3DXVECTOR3 velocity;
    D3DXVECTOR3 accel;
    D3DXVECTOR3 basePos;
    D3DXVECTOR3 emitterPos;
    D3DXVECTOR3 direction;
    D3DXQUATERNION rotationQuat;
    f32 radius;
    f32 angleVel;
    ZunTimer timer;
    i32 unused_2c4;
    EffectCallback callback;
    i8 inUseFlag;
    i8 effectId;
    u8 isFadingOut;
    i8 fadeOutTime;
    i8 drawType;
    // pad 3
    Effect *next;
};
C_ASSERT(sizeof(Effect) == 0x2d8);

struct EffectTypeInfo
{
    i32 anmId;
    EffectCallback updateCallback;
    EffectCallback initCallback;
};

#define MAX_NORMAL_EFFECTS 400
#define MAX_SPECIAL_EFFECTS 8
#define MAX_EFFECTS (MAX_NORMAL_EFFECTS + MAX_SPECIAL_EFFECTS)

struct EffectManager
{
    EffectManager();
    void Reset();

    static ZunResult RegisterChain();
    static void CutChain();

    static ZunResult AddedCallback(EffectManager *arg);
    static ZunResult DeletedCallback(EffectManager *arg);
    static u32 OnUpdate(EffectManager *arg);
    static u32 OnDraw(EffectManager *arg);

    static i32 UpdatePhysics(Effect *effect);
    static i32 UpdateOrbitEffect(Effect *effect);
    static i32 UpdateGather60Frames(Effect *effect);
    static i32 UpdateGather240Frames(Effect *effect);
    static i32 UpdateBurstEaseOut30Frames(Effect *effect);
    static i32 UpdateAttachToCamera(Effect *effect);
    static i32 UpdateAttachToPlayer(Effect *effect);
    static i32 UpdateWeatherPhysics(Effect *effect);
    static i32 UpdateBurst30Frames(Effect *effect);

    static i32 InitDeceleratingBurst(Effect *effect);
    static i32 InitDeceleratingBurstFast(Effect *effect);
    static i32 Init2dEffect(Effect *effect);
    static i32 InitRandomDir(Effect *effect);
    static i32 InitRandomDirWithSpeed(Effect *effect);
    static i32 InitWeatherForward(Effect *effect);
    static i32 InitWeatherVortex(Effect *effect);
    static i32 InitWeatherBackward(Effect *effect);
    static i32 InitWeatherSlow(Effect *effect);
    static i32 InitWeatherFalling(Effect *effect);

    static void ShiftEffectsAfterCameraTeleport(D3DXVECTOR3 *shift);
    static void ModifyEffect1eAcceleration();
    static i32 UpdateNoOp(Effect *effect);

    Effect *SpawnEffect(i32 effectId, D3DXVECTOR3 *pos, i32 numParticles,
                        D3DCOLOR color);
    Effect *SpawnSpecialEffect(i32 effectId, D3DXVECTOR3 *pos, i32 effectIdx, i32 unused,
                               D3DCOLOR color);
    Effect *SpawnEffectEx(i32 effectId, D3DXVECTOR3 *pos,
                          D3DXVECTOR3 *velocity, i32 numParticles,
                          D3DCOLOR color);
    i32 DrawLayer1Effects();

    i32 nextIndex;
    i32 unused;
    i32 activeEffects;
    f32 globalColorMultiplierR;
    f32 globalColorMultiplierG;
    f32 globalColorMultiplierB;
    f32 globalColorMultiplierA;
    Effect effects[MAX_EFFECTS + 1];
    Effect layer0;
    Effect layer1;
    Effect layer2;
    Effect layer3;
    Effect *layerPtrs[4];
    i32 frameCounter;
};
C_ASSERT(sizeof(EffectManager) == 0x496a8);
extern EffectManager g_EffectManager;
