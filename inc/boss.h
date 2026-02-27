#pragma once
#include "game.h"

#define MAX_BOSS_BULLETS 200

typedef enum {
    BOSS_SPAWNING,
    BOSS_SQUARE,
    BOSS_CIRCLE,
    BOSS_DIAMETER,
    BOSS_DIAGONAL
}   BossPathState;

typedef enum {
    BOSS_OMEGA,
    BOSS_BETA,
    BOSS_ALPHA
}   BossType;

typedef struct {
    Vector2 pos;
    Vector2 dir;
    float speed;
    float radius;
    int damage;
    bool active;
}   BossBullet;

typedef struct {
    Vector2 pos;
    Vector2 targetPos;
    int health;
    int maxHealth;
    float radius;
    float pathRadius;

    float angle;
    Color color;
    Texture2D faceTex;

    bool active;
    bool isBossPhase;
    BossPathState pathState;

    float shootTimer;
    float minionSpawnTimer;
    float timeSinceSpawn;
    float collisionDamageTimer;

    BossType type;
    int sides;
    const char* name;

    BossBullet bullets[MAX_BOSS_BULLETS];
}   Boss;

void InitBoss(Boss *boss, BossType type);
bool UpdateBoss(Game *game, Boss *boss, Player *player, float dt);
void DrawBoss(Boss *boss);
void DrawBossUI(Boss *boss, int screenWidth);
