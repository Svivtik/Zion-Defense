#pragma once
#include "game.h"
#include "boss.h"

void InitBullets(Game *game);
void ShootBullet(Game *game, Vector2 pos, Vector2 dir, float maxDist, int damage,
                 Color color);
void UpdateBulletsAndCollisions(int screenW, int screenH, float dt, Game *game, Boss *boss);
void DrawBullets(Game *game);
