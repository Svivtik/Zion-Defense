#pragma once
#include "game.h"
#include "raylib.h"
#include <stdbool.h>

// СИСТЕМА КАРТОЧЕК УЛУЧШЕНИЙ

#define UPGRADE_POOL 13
#define UPGRADE_SLOTS 3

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

// API
int GetAvailableUpgradesCount(Player *p);
void RollUpgrades(Player *p);
void ApplyUpgrade(Player *p, UpgradeID id);
void UpdateUpgradesMenu(Player *p, int *gameState);
void DrawUpgradesMenu(int screenW, int screenH);
