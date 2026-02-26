#pragma once
#include "game.h"

void InitEnemies(Game *game);
void SpawnEnemy(Vector2 pos, EnemyType type, Game *game);
void UpdateEnemies(Game *game, float dt);
void DrawEnemies(Game *game);
