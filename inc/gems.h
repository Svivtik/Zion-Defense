#pragma once
#include "game.h"

void InitGems(Game *game);
void SpawnGem(Game *game, Vector2 pos, int value);
void UpdateGems(Game *game, float dt);
void DrawGems(Game *game);
