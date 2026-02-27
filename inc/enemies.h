#pragma once
#include "game.h"

void InitEnemies(Game *game);
void SpawnEnemy(Vector2 pos, EnemyType type, Game *game);
void SpawnDeathEffect(Game *game, Vector2 pos, float radius, EnemyType type, float rotation);
void UpdateEnemies(Game *game, float dt);
void UpdateDeathEffects(Game *game, float dt);
void DrawEnemies(Game *game);
void DrawDeathEffects(Game *game);
