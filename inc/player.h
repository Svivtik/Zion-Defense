#pragma once
#include "game.h"

void InitPlayer(Player *player, int screenWidth, int screenHeight);
void UpdatePlayer(Player *player, float dt);
void DrawPlayer(Player *player);
void DrawPlayerUI(Player *player);
