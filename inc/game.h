#pragma once
#include "raylib.h"
#include "raymath.h"
#include <stdbool.h>

// virtual resolution used for scaling
#define VIRTUAL_WIDTH 1280
#define VIRTUAL_HEIGHT 720

// convert actual mouse coords into virtual resolution space
Vector2 GetVirtualMousePos(void);

#define MAX_ENEMIES 500
#define MAX_BULLETS 1000
#define MAX_GEMS 1000
#define TOTAL_UPGRADES 13
#define UPGRADE_POOL 13
#define UPGRADE_SLOTS 3
#define MAX_SHELLS 1000
#define MAX_DEATH_EFFECTS 2000
#define MAX_MUZZLE_FLASHES 64
#define MAX_PARTICLES 200

typedef enum GameState { MENU, SETTINGS, MAIN_MENU, PLAYING, PAUSE, UPGRADE, GAME_OVER, VICTORY_PROMPT } GameState;

typedef struct Player {
    Vector2 pos;
    float radius;
    float shootTimer;
    float shootCooldown;
    int baseDamage;
    int initialDamage;
    float isAimed;
    int health;
    int maxHealth;
    int exp;
    int expToNextLevel;
    int level;
    Texture2D texture;
    float angle;
    float screenShakeTimer;
  float autoRotationSpeed;
    bool hasPierce;
    bool hasDoubleShot;
    bool hasSlow;
    float hpRegen;
    float regenTimer;
    bool hasTripleShot;
    float xpMultiplier;
    float xpBoostTimer;
    float autoRange;
    float manualRange;
    float baseAutoRange;
    float baseManualRange;
    bool hasRange25;
    bool hasRange50;
    bool hasUpgrade[32];
    int upgradesCollected;
    bool shootSoundPlayed;  // Flag to play shoot sound only once per shot
} Player;

typedef enum EnemyType {
    ENEMY_Square_1class,
    ENEMY_Circle_1class,
    ENEMY_Square_2class,
    ENEMY_Circle_2class,
    ENEMY_Triangle,
} EnemyType;
typedef struct Enemy { 
      Vector2 pos; 
      float radius; 
      float speed; 
        int health; 
      int damage; 
      bool active;
    float baseSpeed;
      float slowTimer;
    EnemyType type;

    int xpDrop;//для начисления опыта 
    float spawnTimer;
    bool isSpawning;

    float rotation;//что бы енеми был нацелен на плеера при спавне
} Enemy;

typedef struct Bullet {
    Vector2 pos;
    Vector2 dir;
    float speed;
    float radius;
    int damage;
    Color color;
    bool active;
    bool pierce;
    bool slow;
    int hitCount;
    Vector2 startPos;
    float maxDist;
    // trail positions for ghosting effect
    Vector2 trail[5];
    int trailLen;
} Bullet;
typedef struct Gem {
    Vector2 pos;
    int value;
    float radius;
    bool active;
} Gem;

typedef struct Particle {
  Vector2 pos;
  Vector2 speed;
  Color color;
  float life;
  float size;
  bool active;
} Particle;

typedef struct Particle {
  Vector2 pos;
  Vector2 speed;
  Color color;
  float life;
  float size;
  bool active;
} Particle;

// СИСТЕМА КАРТОЧЕК УЛУЧШЕНИЙ

typedef enum {
  UP_DMG = 0,
  UP_FIRERATE,
  UP_RANGE_25,
  UP_RANGE_50,
  UP_BULLETSPD,
  UP_MAXHP,
  UP_HEAL,
  UP_PIERCE,
  UP_DOUBLESHOT,
  UP_SLOW,
  UP_REGEN,
  UP_TRIPLESHOT,
  UP_XPBOOST
} UpgradeID;

typedef struct {
  UpgradeID id;
  const char *name;
  const char *desc;
  Color col;
} UpgradeDef;

typedef struct Shell {
    Vector2 pos;
    Vector2 vel;
    float rotation;
    float rotSpeed;
    float life;
    bool active;
} Shell;

typedef struct DeathEffect {
    Vector2 pos;
    float radius;
    float maxRadius;
    float life;
    EnemyType type;
    bool active;

    float rotation;//что бы енеми был нацелен на плеера при спавне
} DeathEffect;

typedef struct MuzzleFlash {
    Vector2 pos;
    float rotation;
    float life;
    float maxLife;
    float scale;
    bool active;
} MuzzleFlash;

typedef struct Game {
    Player player;
    Enemy enemies[MAX_ENEMIES];
    Bullet bullets[MAX_BULLETS];
    Gem gems[MAX_GEMS];

    GameState currentState;
    bool debug_mode;
    UpgradeDef upgrades[UPGRADE_POOL];
    UpgradeID currentCards[UPGRADE_SLOTS];
    EnemyType type;
    Shell shells[MAX_SHELLS];
    DeathEffect deathEffects[MAX_DEATH_EFFECTS];
    MuzzleFlash muzzleFlashes[MAX_MUZZLE_FLASHES];
    Texture2D muzzleFlashTex;
    Music levelMusic;
    bool levelMusicStarted;
    
    // Sound effects
    Sound sfxCoin;
    Sound sfxCrunch;
    Sound sfxMagicSpell;
    Sound sfxOops;
    Sound sfxTapConga;
    Sound sfxTennisHit;
    bool gameOverSoundPlayed;  // Flag to play game over sound only once

    // audio volumes
    float musicVolume;
    float sfxVolume;

    // menu music
    Music menuMusic;
    bool menuMusicStarted;

    // render scaling
    RenderTexture2D renderTarget;
    int renderMode; // 0 window, 1 fullscreen window, 2 fullscreen
} Game;

// Экстерны (глобальные массивы). Сама память будет выделена в main.c
extern Enemy enemies[MAX_ENEMIES];
extern Bullet bullets[MAX_BULLETS];
extern Gem gems[MAX_GEMS];
extern GameState currentState;
extern bool debug_mode;