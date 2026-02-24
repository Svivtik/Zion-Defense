#pragma once
#include "raylib.h"
#include "raymath.h"
#include <stdbool.h>

#define MAX_ENEMIES 500
#define MAX_BULLETS 1000
#define MAX_GEMS 1000

typedef enum GameState { PLAYING, UPGRADE, GAME_OVER } GameState;
typedef enum UpgradeType { UPG_FIRE_RATE, UPG_DAMAGE, UPG_HEAL, UPG_SHOTGUN, UPG_ORBITAL } UpgradeType;

typedef struct Player {
    Vector2 pos;
    float radius;
    float shootTimer;
    float shootCooldown;
    int baseDamage;
    bool hasShotgun;
    float shotgunTimer;
    float shotgunCooldown;
    bool hasOrbital;
    float orbitalAngle;
    float orbitalRadius;
    int orbitalDamage;
    int health;
    int maxHealth;
    int exp;
    int expToNextLevel;
    int level;
    Texture2D texture;
    float angle;
    float autoRotationSpeed;
} Player;

typedef struct Enemy { Vector2 pos; float radius; float speed; int health; int damage; bool active; } Enemy;
typedef struct Bullet { Vector2 pos; Vector2 dir; float speed; float radius; int damage; Color color; bool active; } Bullet;
typedef struct Gem { Vector2 pos; int value; float radius; bool active; } Gem;

// Экстерны (глобальные массивы). Сама память будет выделена в main.c
extern Enemy enemies[MAX_ENEMIES];
extern Bullet bullets[MAX_BULLETS];
extern Gem gems[MAX_GEMS];
extern GameState currentState;
