#include "bullets.h"
#include "enemies.h"
#include "game.h"
#include "gems.h"
#include "player.h"
#include "raylib.h"
#include "upgrades.h"
#include <stdio.h>

// Аллокация памяти под глобальные переменные из game.h
Enemy enemies[MAX_ENEMIES] = {0};
Bullet bullets[MAX_BULLETS] = {0};
Gem gems[MAX_GEMS] = {0};
GameState currentState = PLAYING;
bool debug_mode = false;

int main(void) {
  const int screenWidth = 1280;
  const int screenHeight = 720;

  InitWindow(screenWidth, screenHeight, "Zion Defense");
  SetTargetFPS(60);

  Player player;
  InitPlayer(&player, screenWidth, screenHeight);
  InitEnemies();
  InitBullets();
  InitGems();

  float spawnTimer = 0.0f;
  float spawnRate = 1.0f;
  float gameTime = 0.0f;

  // Баланс монет
  int totalCoins = 0;
  FILE *dbFile = fopen("resource/totalCoins.db", "r");
  if (dbFile) {
    fscanf(dbFile, "%d", &totalCoins);
    fclose(dbFile);
    TraceLog(LOG_INFO, "Coins database loaded. Current balance: %d",
             totalCoins);
  } else {
    TraceLog(LOG_WARNING, "Database resource/totalCoins.db not found.");
  }

  bool coinsAwarded = false;

  while (!WindowShouldClose()) {
    float dt = GetFrameTime();

    // ОБНОВЛЕНИЕ
    if (currentState == PLAYING) {
      // Сбрасываем флаг выдачи монет, когда начинается новая игра
      coinsAwarded = false;
      gameTime += dt;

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

        SpawnEnemy(spawnPos, 20 + (player.level * 5),
                   80.0f + (player.level * 2), 10);
        spawnTimer = 0.0f;
        if (spawnRate > 0.15f)
          spawnRate -= 0.01f;
      }

      UpdatePlayer(&player, dt);
      UpdateBulletsAndCollisions(screenWidth, screenHeight, dt);
      UpdateEnemies(&player, dt);
      UpdateGems(&player, dt);
    } else if (currentState == UPGRADE) {
      UpdateUpgradesMenu(&player, (int *)&currentState);
    } else if (currentState == GAME_OVER) {
      // Система начисления монет после смерти
      if (!coinsAwarded) {
        int earnedCoins = (int)gameTime * 2;
        totalCoins += earnedCoins;
        coinsAwarded = true;

        FILE *checkDb = fopen("resource/totalCoins.db", "r");
        if (checkDb) {
          fclose(checkDb);
          FILE *dbSave = fopen("resource/totalCoins.db", "w");
          if (dbSave) {
            fprintf(dbSave, "%d", totalCoins);
            fclose(dbSave);
            TraceLog(LOG_INFO, "Coins saved to database successfully.");
          }
        } else {
          TraceLog(LOG_WARNING, "Database for saving coin balance not found.");
        }

        TraceLog(LOG_INFO, "COINS EARNED: %d. TOTAL COINS: %d", earnedCoins,
                 totalCoins);
      }
    }

    // ОТРИСОВКА
    BeginDrawing();
    ClearBackground((Color){15, 15, 20, 255});

    if (currentState == PLAYING || currentState == UPGRADE ||
        currentState == GAME_OVER) {
      DrawGems();
      DrawEnemies();
      DrawBullets();
      DrawPlayer(&player);
      DrawPlayerUI(&player);

      if (currentState != GAME_OVER) {
        // Таймер
        int minutes = (int)gameTime / 60;
        int seconds = (int)gameTime % 60;
        const char *timeText = TextFormat("%02d:%02d", minutes, seconds);
        int textWidth = MeasureText(timeText, 24);
        int rectWidth = textWidth + 24;
        int rectHeight = 32;
        int rectX = screenWidth - rectWidth - 20;
        int rectY = 20;
        DrawRectangle(rectX, rectY, rectWidth, rectHeight, Fade(BLACK, 0.6f));
        DrawRectangleLines(rectX, rectY, rectWidth, rectHeight, WHITE);
        DrawText(timeText, rectX + 12, rectY + 4, 24, WHITE);
      }
    }

    if (currentState == UPGRADE)
      DrawUpgradesMenu(screenWidth, screenHeight);

    if (currentState == GAME_OVER) {
      DrawRectangle(0, 0, screenWidth, screenHeight, Fade(MAROON, 0.7f));
      DrawText("GAME OVER", screenWidth / 2 - MeasureText("GAME OVER", 60) / 2,
               screenHeight / 2 - 30, 60, WHITE);

      // Подсчет времени
      int minutes = (int)gameTime / 60;
      int seconds = (int)gameTime % 60;
      const char *timeText =
          TextFormat("Time Survived: %02d:%02d", minutes, seconds);
      DrawText(timeText, screenWidth / 2 - MeasureText(timeText, 30) / 2,
               screenHeight / 2 + 50, 30, WHITE);
    }

    EndDrawing();
  }

  UnloadTexture(player.texture);

  CloseWindow();
  return 0;
}
