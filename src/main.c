#include "bullets.h"
#include "enemies.h"
#include "game.h"
#include "gems.h"
#include "player.h"
#include "raylib.h"
#include "upgrades.h"

int main(void) {
    Game game = {0};
	  Player *player = &game.player;
    game.currentState = PLAYING;
    game.debug_mode = true;
    const int screenWidth = 1280;
    const int screenHeight = 720;

    InitWindow(screenWidth, screenHeight, "Zion Defense");
    SetTargetFPS(60);

    InitPlayer(player, screenWidth, screenHeight);
    InitEnemies(&game);
    InitBullets(&game);
    InitGems(&game);
    InitUpgrades(&game);

    float spawnTimer = 0.0f;
    float spawnRate = 1.0f;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // ОБНОВЛЕНИЕ
        if (game.currentState == PLAYING) {
          // Спавнер
          spawnTimer += dt;
          if (spawnTimer >= spawnRate) {
            Vector2 spawnPos;
            if (GetRandomValue(0, 1) == 0) {
              spawnPos.x = GetRandomValue(-100, screenWidth + 100);
              spawnPos.y = GetRandomValue(0, 1) == 0 ? -100 : screenHeight + 100;
            } else {
              spawnPos.x = GetRandomValue(0, 1) == 0 ? -100 : screenWidth + 100;
              spawnPos.y = GetRandomValue(-100, screenHeight + 100);
            }

            SpawnEnemy(spawnPos, 20 + (player->level * 5),
                     80.0f + (player->level * 2), 10, &game);
            spawnTimer = 0.0f;
            if (spawnRate > 0.15f)
              spawnRate -= 0.01f;
          }

          UpdatePlayer(&game, dt);
          UpdateBulletsAndCollisions(screenWidth, screenHeight, dt, &game);
          UpdateEnemies(&game, dt);
          UpdateGems(&game, dt);
        } else if (game.currentState == UPGRADE) {
          UpdateUpgradesMenu(&game);
        }

        // ОТРИСОВКА
        BeginDrawing();
        ClearBackground((Color){15, 15, 20, 255});

        if (game.currentState == PLAYING || game.currentState == UPGRADE ||
            game.currentState == GAME_OVER) {
          DrawGems(&game);
          DrawEnemies(&game);
          DrawBullets(&game);
          DrawPlayer(&game);
          DrawPlayerUI(&game);
        }

        if (game.currentState == UPGRADE)
          DrawUpgradesMenu(&game, screenWidth, screenHeight);

        if (game.currentState == GAME_OVER) {
          DrawRectangle(0, 0, screenWidth, screenHeight, Fade(MAROON, 0.7f));
          DrawText("GAME OVER", screenWidth / 2 - MeasureText("GAME OVER", 60) / 2,
                 screenHeight / 2 - 30, 60, WHITE);
        }

        EndDrawing();
    }

    UnloadTexture(player->texture);

    CloseWindow();
    return 0;
}
