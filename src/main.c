#include "bullets.h"
#include "database.h"
#include "enemies.h"
#include "game.h"
#include "gems.h"
#include "player.h"
#include "raylib.h"
#include "upgrades.h"
#include <stdio.h>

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
  float gameTime = 0.0f;

  // Баланс монет
  int totalCoins = get_int("usermoney", 0);
  int allTimeCoins = get_int("alltimeusermoney", 0);
  TraceLog(LOG_INFO, "Coins database loaded. Current balance: %d. All-time: %d",
           totalCoins, allTimeCoins);

  bool coinsAwarded = false;

  while (!WindowShouldClose()) {
    float dt = GetFrameTime();

    if (game.currentState == PLAYING) {
      // Скидаємо прапор видачі монет, коли починається нова гра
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

        // change:new enemy types
        EnemyType type;
        int roll = GetRandomValue(0, 100);

        if (roll < 40)
          type = ENEMY_Circle_1class;
        else if (roll < 65)
          type = ENEMY_Square_1class;
        else if (roll < 80)
          type = ENEMY_Circle_2class;
        else if (roll < 95)
          type = ENEMY_Square_2class;
        else
          type = ENEMY_Triangle;
        SpawnEnemy(spawnPos, type, &game);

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
    } else if (game.currentState == GAME_OVER) {
      // Система нарахування монет після смерті
      if (!coinsAwarded) {
        int earnedCoins = (int)gameTime * 2;
        totalCoins += earnedCoins;
        allTimeCoins += earnedCoins;
        coinsAwarded = true;

        bool success1 = (set_int("usermoney", totalCoins) == 0);
        bool success2 = (set_int("alltimeusermoney", allTimeCoins) == 0);

        if (success1 && success2) {
          TraceLog(LOG_INFO, "Coins saved to database successfully.");
        } else {
          TraceLog(LOG_WARNING, "Failed to save some coins to database.");
        }

        TraceLog(LOG_INFO,
                 "COINS EARNED: %d. TOTAL COINS: %d. ALL-TIME COINS: %d",
                 earnedCoins, totalCoins, allTimeCoins);
      }
    }

    BeginDrawing();
    ClearBackground((Color){15, 15, 20, 255});

    if (game.currentState == PLAYING || game.currentState == UPGRADE ||
        game.currentState == GAME_OVER) {
      DrawGems(&game);
      DrawEnemies(&game);
      DrawBullets(&game);
      DrawPlayer(&game);
      DrawPlayerUI(&game);

      if (game.currentState != GAME_OVER) {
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

    if (game.currentState == UPGRADE)
      DrawUpgradesMenu(&game, screenWidth, screenHeight);

    if (game.currentState == GAME_OVER) {
      DrawRectangle(0, 0, screenWidth, screenHeight, Fade(MAROON, 0.7f));
      DrawText("GAME OVER", screenWidth / 2 - MeasureText("GAME OVER", 60) / 2,
               screenHeight / 2 - 30, 60, WHITE);

      // Підрахунок часу після смерті
      int minutes = (int)gameTime / 60;
      int seconds = (int)gameTime % 60;
      const char *timeText =
          TextFormat("Time Survived: %02d:%02d", minutes, seconds);
      DrawText(timeText, screenWidth / 2 - MeasureText(timeText, 30) / 2,
               screenHeight / 2 + 50, 30, WHITE);
    }

    EndDrawing();
  }

  UnloadTexture(player->texture);

  CloseWindow();
  return 0;
}
