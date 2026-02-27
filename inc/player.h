#pragma once
#include "game.h"

void InitPlayer(Player *player, int screenWidth, int screenHeight);
void UpdatePlayer(Game *game, float dt);
void DrawPlayer(Game *game);
void DrawPlayerUI(Game *game);
void DrawMuzzleFlashes(Game *game);
void UpdateMuzzleFlashes(Game *game, float dt);
void SpawnMuzzleFlash(Game *game, Vector2 gunPos, Vector2 aimDir);
