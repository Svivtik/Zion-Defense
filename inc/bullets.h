#pragma once
#include "game.h"

void InitBullets(void);
void ShootBullet(Vector2 pos, Vector2 dir, int damage, Color color);
void UpdateBulletsAndCollisions(int screenW, int screenH, float dt);
void DrawBullets(void);
