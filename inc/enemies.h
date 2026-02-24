#pragma once
#include "game.h"

void InitEnemies(void);
void SpawnEnemy(Vector2 pos, int health, float speed, int damage);
void UpdateEnemies(Player *player, float dt);
void DrawEnemies(void);
