#pragma once
#include "game.h"
#include "boss.h"

void InitPlayer(Player *player, int screenWidth, int screenHeight);
void UpdatePlayer(Game *game, float dt, Boss *boss);
void DrawPlayer(Game *game);
void DrawPlayerUI(Game *game);
void DrawMuzzleFlashes(Game *game);
void UpdateMuzzleFlashes(Game *game, float dt);
void SpawnMuzzleFlash(Game *game, Vector2 gunPos, Vector2 aimDir);
