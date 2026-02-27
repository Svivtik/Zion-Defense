#pragma once
#include "game.h"
#include "boss.h"

void InitPlayer(Player *player, int screenWidth, int screenHeight);
void UpdatePlayer(Player *player, float dt, Boss *boss);
void DrawPlayer(Player *player);
void DrawPlayerUI(Player *player);
