#pragma once
#include "game.h"

void InitEnemies(void);
void SpawnEnemy(Vector2 pos, EnemyType type); //new
void UpdateEnemies(Player *player, float dt);
void DrawEnemies(void);
