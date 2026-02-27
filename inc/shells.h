#pragma once
#include "game.h"
#include "raylib.h"

void SpawnShell(Game *game, Vector2 gunPos, Vector2 aimDir);
void UpdateShells(Game *game, float dt);
void DrawShells(Game *game);
