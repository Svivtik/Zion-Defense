#pragma once
#include "game.h"

void InitPlayer(Player *player, int screenWidth, int screenHeight);
void UpdatePlayer(Game *game, float dt);
void DrawPlayer(Game *game);
void DrawPlayerUI(Game *game);
