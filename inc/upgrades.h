#pragma once
#include "game.h"
#include "raylib.h"
#include <stdbool.h>

// API
void InitUpgrades(Game *game);
int GetAvailableUpgradesCount(Game *game);
void RollUpgrades(Game *game);
void ApplyUpgrade(Game *game, UpgradeID id);
void UpdateUpgradesMenu(Game *game);
void DrawUpgradesMenu(Game *game, int screenW, int screenH);
