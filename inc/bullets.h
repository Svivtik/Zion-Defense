#pragma once
#include "game.h"

void InitBullets(Game *game);
void ShootBullet(Game *game, Vector2 pos, Vector2 dir, float maxDist, int damage,
                 Color color);
void UpdateBulletsAndCollisions(int screenW, int screenH, float dt, Game *game);
void DrawBullets(Game *game);
