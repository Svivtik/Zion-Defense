#pragma once
#include "game.h"

void InitGems(void);
void SpawnGem(Vector2 pos, int value);
void UpdateGems(Player *player, float dt);
void DrawGems(void);
