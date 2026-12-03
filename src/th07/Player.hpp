#pragma once

#include "AnmManager.hpp"
#include "EffectManager.hpp"
#include "GameManager.hpp"
#include "Global.hpp"
#include "ZunMath.hpp"
#include "inttypes.hpp"

extern const char *g_ShooterTable[6];
extern const char *g_ShooterTableFocus[6];

typedef void (*BombCallback)(struct Player *);

enum PlayerState
{
    PLAYER_STATE_ALIVE,
    PLAYER_STATE_SPAWNING,
    PLAYER_STATE_DEAD,
    PLAYER_STATE_INVULNERABLE,
    PLAYER_STATE_BORDER,
};

enum PlayerDirection
{
    MOVEMENT_NONE,
    MOVEMENT_UP,
    MOVEMENT_DOWN,
    MOVEMENT_LEFT,
    MOVEMENT_RIGHT,
    MOVEMENT_UP_LEFT,
    MOVEMENT_UP_RIGHT,
    MOVEMENT_DOWN_LEFT,
    MOVEMENT_DOWN_RIGHT
};

enum PlayerCollisionResult
{
    PLAYER_COLLISION_NONE,
    PLAYER_COLLISION_HIT,
    PLAYER_COLLISION_BOMB,
};

enum OptionState
{
    OPTION_HIDDEN,
    OPTION_UNFOCUSED,
    OPTION_FOCUSING,
    OPTION_FOCUSED,
    OPTION_UNFOCUSING,
};

enum BorderState
{
    BORDER_NONE,
    BORDER_ACTIVE,
    BORDER_READY,
};

struct BombDamageRegion
{
    D3DXVECTOR3 pos;
    D3DXVECTOR3 size;
    i32 lifetime;
    i32 damage;
};
C_ASSERT(sizeof(BombDamageRegion) == 0x20);

struct BombCancelRegion
{
    Float2 pos;
    Float2 size;
    f32 radius;
    f32 radiusGrowth;
    i32 lifetime;
    i32 itemType;
};
C_ASSERT(sizeof(BombCancelRegion) == 0x20);

struct PlayerBombProjectile
{
    i32 state;
    i32 counter;
    f32 custom;
    f32 speed;
    f32 angle;
    D3DXVECTOR3 pos;
    D3DXVECTOR3 posHistory[32];
    D3DXVECTOR3 velocity;
    D3DXVECTOR3 accel;
    AnmVm vms[8];
    Effect *effect;
    ZunTimer timer;
};

struct PlayerBombInfo
{
    static void SubtractCherryDrain(i32 cherryDrain)
    {
        if (g_GameManager.cherry - g_GameManager.globals->cherryStart >= cherryDrain)
        {
            g_GameManager.cherry -= cherryDrain;
        }
        else
        {
            g_GameManager.cherry = g_GameManager.globals->cherryStart;
        }
    }

    ZunBool isInUse;
    ZunBool isFocus;
    i32 bombDuration;
    i32 cherryDrain;
    ZunTimer bombTimer;
    BombCallback bombCalc;
    BombCallback draw;
    BombCallback bombFocusCalc;
    BombCallback drawFocus;
    PlayerBombProjectile projectiles[128];
    D3DXVECTOR3 startPos;
};

struct PlayerBullet
{
    AnmVm vm;
    D3DXVECTOR3 pos;
    D3DXVECTOR3 posHistory[16];
    D3DXVECTOR3 hitboxSize;
    Float2 velocity;
    Float2 offset;
    f32 speed;
    f32 angle;
    ZunTimer timer;
    i16 damage;
    i16 bulletState;
    i16 bulletState2;
    i16 timerIdx;
    i16 optionId;
    i16 trailLength;
    i32 (*updateCallback)(struct Player *, struct PlayerBullet *);
    i32 (*drawCallback)(struct Player *, struct PlayerBullet *);
    i32 (*hitCallback)(struct Player *, struct PlayerBullet *, D3DXVECTOR3 *);
    struct ShtEntry *shtEntry;
};
C_ASSERT(sizeof(PlayerBullet) == 0x364);

struct PlayerBulletTimer
{
    ZunTimer timer;
    PlayerBullet *bullet;
};

struct Player
{
    static ZunResult RegisterChain(u32 param);
    static void CutChain();

    static ZunResult AddedCallback(Player *arg);
    static ZunResult DeletedCallback(Player *arg);
    static u32 OnUpdate(Player *arg);
    static u32 OnDrawHighPrio(Player *arg);
    static u32 OnDrawLowPrio(Player *arg);

    void UpdateBombProjectiles();
    void UpdateBorderAndBombState();
    i32 UpdateDeath();
    void UpdateState();
    void UpdateShots();
    i32 UpdateFireBulletTimer();
    void UpdateUI();

    void DrawBullets();
    void DrawBulletExplosions();

    void ActivateBorder();
    f32 AngleToPlayer(D3DXVECTOR3 *pos);
    void BreakBorder(u32 unused);
    void BreakBorderNaturally();

    i32 CalcItemBoxCollision(D3DXVECTOR3 *center, D3DXVECTOR3 *size);
    i32 CalcKillboxCollision(D3DXVECTOR3 *center, D3DXVECTOR3 *size);
    i32 CalcLaserHitbox(D3DXVECTOR3 *center, D3DXVECTOR3 *size,
                        D3DXVECTOR3 *origin, f32 rotation, ZunBool canGraze);
    i32 CalcBombCollision(D3DXVECTOR3 *center, D3DXVECTOR3 *size);
    i32 CalcDamageToEnemy(D3DXVECTOR3 *center, D3DXVECTOR3 *size,
                          i32 *enemyHitByBomb);
    i32 CheckGraze(D3DXVECTOR3 *center, D3DXVECTOR3 *size);

    void Die();
    i32 HandlePlayerInputs();
    void Respawn();
    void ScoreGraze(D3DXVECTOR3 *pos);
    BombCancelRegion *SpawnCancelRegionCircle(D3DXVECTOR3 *pos, f32 radius, f32 radiusGrowth,
                                              i32 lifetime, i32 itemType);
    BombCancelRegion *SpawnCancelRegionRect(D3DXVECTOR3 *centerPosition, f32 sizeX,
                                            f32 sizeY, i32 itemType);
    static void SpawnBullets(Player *player, u32 timer);
    void StartFireBulletTimer();

    void SetToTopLeftPos(AnmVm *vm)
    {
        vm->pos[0] += g_GameManager.arcadeRegionTopLeftPos.x;
        vm->pos[1] += g_GameManager.arcadeRegionTopLeftPos.y;
        vm->pos[2] = 0.0f;
    }

    ZunTimer *GetBombTimer()
    {
        ZunTimer *timer = &this->bombInfo.bombTimer;
        return timer;
    }

    static void SetVecCorners(D3DXVECTOR3 *topLeft, D3DXVECTOR3 *bottomRight, D3DXVECTOR3 *center, D3DXVECTOR3 *size)
    {
        topLeft->x = center->x - size->x * 0.5f;
        topLeft->y = center->y - size->y * 0.5f;
        bottomRight->x = center->x + size->x * 0.5f;
        bottomRight->y = center->y + size->y * 0.5f;
    }

    void SetFocusEffect(Effect *effect)
    {
        this->focusEffect = effect;
    }

    AnmVm playerSprite;
    AnmVm optionsSprite[3];
    D3DXVECTOR3 pos;
    D3DXVECTOR3 unused_93c;
    D3DXVECTOR3 hitboxTopLeft;
    D3DXVECTOR3 hitboxBottomRight;
    D3DXVECTOR3 grazeTopLeft;
    D3DXVECTOR3 grazeBottomRight;
    D3DXVECTOR3 grabItemTopLeft;
    D3DXVECTOR3 grabItemBottomRight;
    D3DXVECTOR3 hitboxSize;
    D3DXVECTOR3 grazeSize;
    D3DXVECTOR3 grabItemSize;
    D3DXVECTOR3 optionsPosition[2];
    Float2 velocity;
    i32 unused_9d4;
    Effect *focusEffect;
    BombDamageRegion bombDamageRegions[112];
    BombCancelRegion bombCancelRegions[96];
    ZunBool isBombing;
    ShtEntry *shtEntries[4];
    f32 horizontalMovementSpeedMultiplierDuringBomb;
    f32 verticalMovementSpeedMultiplierDuringBomb;
    i32 respawnTimer;
    i32 borderInvulnerabilityTime;
    i32 bulletGracePeriod;
    i32 itemType;
    i8 playerState;
    u8 initParam;
    i8 optionState;
    i8 isFocus;
    u8 bombParticleTime;
    i8 borderState;
    // pad 2
    ZunTimer focusMovementTimer;
    PlayerDirection playerDirection;
    f32 previousHorizontalSpeed;
    f32 previousVerticalSpeed;
    D3DXVECTOR3 positionOfLastEnemyHit;
    D3DXVECTOR3 sakuyaTargetPosition;
    ZunBool targetingEnemy;
    PlayerBullet bullets[96];
    PlayerBulletTimer timers[3];
    ZunTimer fireBulletTimer;
    ZunTimer invulnerabilityTimer;
    ZunTimer borderTimer;
    i32 unused_16a18;
    i32 unused_16a1c;
    PlayerBombInfo bombInfo;
    f32 optionAngle;
    ChainElem *calcChain;
    ChainElem *drawChain1;
    ChainElem *drawChain2;
    Effect *effect;
    Effect *borderEffect;
    struct ShtData *shooterData;
    struct ShtData *shooterDataFocus;
};
C_ASSERT(sizeof(Player) == 0xb7e78);
extern Player g_Player;

typedef i32 (*ShtFunc1)(Player *, PlayerBullet *, i32, struct ShtEntry *);
extern ShtFunc1 g_ShtFireFuncs[6];
typedef i32 (*ShtFunc2)(Player *, PlayerBullet *);
extern ShtFunc2 g_ShtUpdateFuncs[6];
typedef i32 (*ShtFunc3)(Player *, PlayerBullet *);
extern ShtFunc3 g_ShtDrawFuncs[2];
typedef i32 (*ShtFunc4)(Player *, PlayerBullet *, D3DXVECTOR3 *);
extern ShtFunc4 g_ShtHitFuncs[4];

struct ShtEntry
{
    i16 fireInterval;
    i16 fireOffset;
    Float2 offset;
    Float2 hitboxSize;
    f32 angle;
    f32 speed;
    i16 damage;
    i8 option;
    i8 bulletState2;
    i16 anmFileIdx;
    i16 soundIdx;
    i32 (*fireCallback)(Player *, PlayerBullet *, i32, struct ShtEntry *);
    i32 (*updateCallback)(Player *, PlayerBullet *);
    i32 (*drawCallback)(Player *, PlayerBullet *);
    i32 (*hitCallback)(Player *, PlayerBullet *, D3DXVECTOR3 *);
};

struct ShtLevel
{
    ShtEntry *entry;
    i32 requiredPower;
};

struct ShtData
{
    static ZunResult LoadShtData(ShtData **data, const char *shtPath);
    static i32 FireBulletDefault(Player *player, PlayerBullet *bullet,
                                 i32 fireTime, ShtEntry *shtEntry);
    static i32 FireOrbBulletUnfocused(Player *player, PlayerBullet *bullet,
                                      i32 fireTime, ShtEntry *shtEntry);
    static i32 FireOrbBulletFocused(Player *player, PlayerBullet *bullet,
                                    i32 fireTime, ShtEntry *shtEntry);
    static i32 FireHomingBullet(Player *player, PlayerBullet *bullet,
                                i32 fireTime, ShtEntry *shtEntry);
    static i32 FireRotatingOrbBullet(Player *player, PlayerBullet *bullet,
                                     i32 fireTime, ShtEntry *shtEntry);

    static i32 UpdateHomingBullet(Player *player, PlayerBullet *bullet);
    static i32 UpdateHomingBulletFocused(Player *player, PlayerBullet *bullet);
    static i32 UpdateUpwardAcceleratingBullet(Player *player,
                                              PlayerBullet *bullet);
    static i32 UpdateOrbLaser(Player *player, PlayerBullet *bullet);
    static i32 UpdatePlayerLaser(Player *player, PlayerBullet *bullet);

    static i32 DrawBulletWithTrail(Player *player, PlayerBullet *bullet);

    static i32 OnMissileHit(Player *player, PlayerBullet *bullet,
                            D3DXVECTOR3 *pos);
    static i32 SpawnHitParticles(Player *player, PlayerBullet *bullet,
                                 D3DXVECTOR3 *pos);

    i16 unused;
    u16 numLevels;
    f32 initialBombs;
    i32 initialRespawnTimer;
    f32 hitboxRadius;
    f32 grabItemRadius;
    f32 itemCollectSpeed;
    f32 itemCollectRadius;
    f32 cherryPenaltyMultiplier;
    f32 pocY;
    f32 speed;
    f32 speedFocus;
    f32 speedDiagonal;
    f32 speedDiagonalFocus;
    ShtLevel levels[1];
};
C_ASSERT(sizeof(ShtData) == 0x3c);
