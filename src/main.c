#include "raylib.h"
#include "game.h"
#include "player.h"
#include "enemies.h"
#include "bullets.h"
#include "gems.h"
#include "upgrades.h"

// Аллокация памяти под глобальные переменные из game.h
Enemy enemies[MAX_ENEMIES] = {0};
Bullet bullets[MAX_BULLETS] = {0};
Gem gems[MAX_GEMS] = {0};
GameState currentState = PLAYING;

int main(void) {
    const int screenWidth = 800;
    const int screenHeight = 800;

    InitWindow(screenWidth, screenHeight, "Geometry Tower - Modular");
    SetTargetFPS(60);

    Player player;
    InitPlayer(&player, screenWidth, screenHeight);
    InitEnemies();
    InitBullets();
    InitGems();

    float spawnTimer = 0.0f;
    float spawnRate = 1.0f;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // ОБНОВЛЕНИЕ
        if (currentState == PLAYING) {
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
                
                SpawnEnemy(spawnPos, 20 + (player.level * 5), 80.0f + (player.level * 2), 10);
                spawnTimer = 0.0f;
                if (spawnRate > 0.15f) spawnRate -= 0.01f; 
            }

            UpdatePlayer(&player, dt);
            UpdateBulletsAndCollisions(screenWidth, screenHeight, dt);
            UpdateEnemies(&player, dt);
            UpdateGems(&player, dt);
        }
        else if (currentState == UPGRADE) {
            UpdateUpgradesMenu(&player);
        }

        // ОТРИСОВКА
        BeginDrawing();
        ClearBackground((Color){ 15, 15, 20, 255 });

        if (currentState == PLAYING || currentState == UPGRADE || currentState == GAME_OVER) {
            DrawGems();
            DrawEnemies();
            DrawBullets();
            DrawPlayer(&player);
            DrawPlayerUI(&player);
        }

        if (currentState == UPGRADE) DrawUpgradesMenu(screenWidth, screenHeight);
        
        if (currentState == GAME_OVER) {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(MAROON, 0.7f));
            DrawText("GAME OVER", screenWidth/2 - MeasureText("GAME OVER", 60)/2, screenHeight/2 - 30, 60, WHITE);
        }

        EndDrawing();
    }

    UnloadTexture(player.texture);

    CloseWindow();
    return 0;
}
