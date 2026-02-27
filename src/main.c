#include "bullets.h"
#include "enemies.h"
#include "game.h"
#include "gems.h"
#include "player.h"
#include "raylib.h"
#include "upgrades.h"
#include "boss.h"

// Аллокация памяти под глобальные переменные из game.h
Enemy enemies[MAX_ENEMIES] = {0};
Bullet bullets[MAX_BULLETS] = {0};
Gem gems[MAX_GEMS] = {0};
GameState currentState = MAIN_MENU;
bool debug_mode = true;
bool isSandbox = false;

void SpawnConfetti(Particle *confetti, Vector2 pos) {
    Color colors[] = { RED, GOLD, LIME, BLUE, MAGENTA, ORANGE, SKYBLUE};
    for (int i = 0; i < MAX_PARTICLES; i++) {
        confetti[i].pos = pos;
        confetti[i].speed = (Vector2){ (float)GetRandomValue(-400, 400), (float)GetRandomValue(-600, 100) };
        confetti[i].color = colors[GetRandomValue(0, 6)];
        confetti[i].life = 1.0f; 
        confetti[i].size = (float)GetRandomValue(4, 12);
        confetti[i].active = true;
    }
}

int main(void) {
  const int screenWidth = 1280;
  const int screenHeight = 720;

  InitWindow(screenWidth, screenHeight, "Zion Defense");
  SetTargetFPS(60);

  Player player;
  InitPlayer(&player, screenWidth, screenHeight);
  Boss boss = {0};
  int bossesDefeated = 0;
  Particle confetti [MAX_PARTICLES] = {0};
  Camera2D camera = {0};
  camera.zoom = 1.0f;
  InitEnemies();
  InitBullets();
  InitGems();

  float globalTimer = 0.0f;
  float spawnTimer = 0.0f;
  float spawnRate = 1.0f;

  while (!WindowShouldClose()) {
    float dt = GetFrameTime();

    // ОБНОВЛЕНИЕ
    if (currentState == PLAYING) {
      globalTimer += dt;

      if (!boss.isBossPhase) {

        // Формула: 1-й бос на 60с, наступні кожні 120с
        float nextBossTime = 60.0f + (bossesDefeated * 120.0f);

        // Якщо вбили 3-го боса і пісочниця ще не увімкнена — викликаємо меню вибору
        if (bossesDefeated == 3 && !isSandbox) {
            currentState = VICTORY_PROMPT;
        } 
        // Інакше продовжуємо спавнити босів по колу
        else if (globalTimer >= nextBossTime) {
            int bossTypeIndex = bossesDefeated % 3; // Дає 0, 1 або 2 по колу
            
            if (bossTypeIndex == 0) InitBoss(&boss, BOSS_OMEGA);
            else if (bossTypeIndex == 1) InitBoss(&boss, BOSS_BETA);
            else if (bossTypeIndex == 2) InitBoss(&boss, BOSS_ALPHA);
        }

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

          EnemyType type;
          int roll = GetRandomValue(0, 100);
          if (roll < 40) {
            type = ENEMY_Circle_1class;
          } else if (roll < 65) {
            type = ENEMY_Square_1class;
          } else if (roll < 80) {
            type = ENEMY_Circle_2class;
          } else if (roll < 95) {
            type = ENEMY_Square_2class;
          } else {
            type = ENEMY_Triangle;
          }
          SpawnEnemy(spawnPos, type);

          spawnTimer = 0.0f;
          if (spawnRate > 0.15f) {
            spawnRate -= 0.01f;
          }
        }
      }
      if (UpdateBoss(&boss, &player, dt)) {
        bossesDefeated++;
        SpawnConfetti(confetti, boss.pos);
        player.screenShakeTimer = 0.5f;
      }
      UpdatePlayer(&player, dt, &boss);
      UpdateBulletsAndCollisions(screenWidth, screenHeight, dt, &boss);
      UpdateEnemies(&player, dt);
      UpdateGems(&player, dt);

      // Фізика Конфеті
      for (int i = 0; i < MAX_PARTICLES; i++) {
          if (confetti[i].active) {
              confetti[i].speed.y += 800.0f * dt; 
              confetti[i].pos.x += confetti[i].speed.x * dt;
              confetti[i].pos.y += confetti[i].speed.y * dt;
              confetti[i].life -= dt * 0.5f;      
              if (confetti[i].life <= 0.0f) confetti[i].active = false;
          }
      }

      // Трясіння камери
      if (player.screenShakeTimer > 0.0f) {
          player.screenShakeTimer -= dt;
          float intensity = (player.screenShakeTimer / 0.5f) * 15.0f; 
          camera.offset.x = GetRandomValue(-intensity, intensity);
          camera.offset.y = GetRandomValue(-intensity, intensity);
      } else {
          camera.offset = (Vector2){0, 0}; 
      }

    } else if (currentState == UPGRADE) {
      UpdateUpgradesMenu(&player, (int *)&currentState);
    } else if (currentState == MAIN_MENU || currentState == GAME_OVER || currentState == VICTORY_PROMPT) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 mouse = GetMousePosition();
            
            Rectangle btnStart   = {screenWidth / 2.0f - 100, screenHeight / 2.0f, 200, 60};
            Rectangle btnSandbox = {screenWidth / 2.0f - 150, screenHeight / 2.0f, 300, 60};
            Rectangle btnRestart = {screenWidth / 2.0f - 150, screenHeight / 2.0f + 50, 300, 60};
            Rectangle btnMenuWin = {screenWidth / 2.0f - 150, screenHeight / 2.0f + 80, 300, 60};
            Rectangle btnMenuDef = {screenWidth / 2.0f - 150, screenHeight / 2.0f + 130, 300, 60};

            bool needsResetAndPlay = false;

            if (currentState == MAIN_MENU && CheckCollisionPointRec(mouse, btnStart)) {
                needsResetAndPlay = true;
            } else if (currentState == VICTORY_PROMPT) {
                if (CheckCollisionPointRec(mouse, btnSandbox)) {
                    isSandbox = true;
                    currentState = PLAYING; // Продовжуємо гру
                } else if (CheckCollisionPointRec(mouse, btnMenuWin)) {
                    currentState = MAIN_MENU;
                }
            } else if (currentState == GAME_OVER) {
                if (CheckCollisionPointRec(mouse, btnRestart)) {
                    needsResetAndPlay = true;
                } else if (CheckCollisionPointRec(mouse, btnMenuDef)) {
                    currentState = MAIN_MENU;
                }
            }

            if (needsResetAndPlay) {
                InitPlayer(&player, screenWidth, screenHeight);
                boss.active = false; boss.isBossPhase = false; bossesDefeated = 0;
                InitEnemies(); InitBullets(); InitGems();
                globalTimer = 0.0f; spawnTimer = 0.0f; spawnRate = 1.0f;
                isSandbox = false;
                currentState = PLAYING;
            }
        }
    }

    // ОТРИСОВКА
    BeginDrawing();
    ClearBackground((Color){15, 15, 20, 255});

    if (currentState == PLAYING || currentState == UPGRADE ||
        currentState == GAME_OVER || currentState == VICTORY_PROMPT) {
      BeginMode2D(camera);
      DrawGems();
      DrawEnemies();
      DrawBullets();
      DrawPlayer(&player);
      DrawBoss(&boss);
      // Малюємо конфеті (pow робить згасання нелінійним і красивим)
      for (int i = 0; i < MAX_PARTICLES; i++) {
          if (confetti[i].active) {
              float alpha = powf(confetti[i].life, 2.0f); 
              DrawRectangle(confetti[i].pos.x, confetti[i].pos.y, confetti[i].size, confetti[i].size, Fade(confetti[i].color, alpha));
          }
      }

      EndMode2D(); // ВИМКНУЛИ КАМЕРУ

      DrawPlayerUI(&player);
      DrawBossUI(&boss, screenWidth);

      int minutes = (int)globalTimer / 60;
      int seconds = (int)globalTimer % 60;
      const char* timeText = TextFormat("%02d:%02d", minutes, seconds);
      int fontSize = 40;
      int textWidth = MeasureText(timeText, fontSize);
      DrawText(timeText, screenWidth - textWidth - 30, 20,fontSize, RAYWHITE);
    }

    if (currentState == UPGRADE) {
      DrawUpgradesMenu(screenWidth, screenHeight);
    }

    // --- ТИМЧАСОВЕ ГОЛОВНЕ МЕНЮ (ДЛЯ ДРУЗІВ: ТУТ ПОЧИНАЄТЬСЯ ВАШ КОД) ---
    if (currentState == MAIN_MENU) {
        DrawText("GEOMETRY TOWER", screenWidth / 2 - MeasureText("GEOMETRY TOWER", 80) / 2, screenHeight / 2 - 150, 80, RAYWHITE);
        
        Rectangle btnStart = {screenWidth / 2.0f - 100, screenHeight / 2.0f, 200, 60};
        bool hover = CheckCollisionPointRec(GetMousePosition(), btnStart);
        DrawRectangleRec(btnStart, hover ? LIGHTGRAY : GRAY);
        DrawRectangleLinesEx(btnStart, 3, hover ? WHITE : DARKGRAY);
        DrawText("START GAME", btnStart.x + 15, btnStart.y + 15, 25, BLACK);
    }
    // =========================================================================

    // --- ЕКРАН "ПРОДОВЖИТИ В ПІСОЧНИЦІ?" ---
    if (currentState == VICTORY_PROMPT) {
        DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.8f));
        DrawText("BOSSES DEFEATED!", screenWidth / 2 - MeasureText("BOSSES DEFEATED!", 60) / 2, screenHeight / 2 - 150, 60, GOLD);
        DrawText("Do you want to continue in Endless Mode?", screenWidth / 2 - MeasureText("Do you want to continue in Endless Mode?", 30) / 2, screenHeight / 2 - 70, 30, LIGHTGRAY);

        Rectangle btnSandbox = {screenWidth / 2.0f - 150, screenHeight / 2.0f, 300, 60};
        Rectangle btnMenu = {screenWidth / 2.0f - 150, screenHeight / 2.0f + 80, 300, 60};

        bool hoverS = CheckCollisionPointRec(GetMousePosition(), btnSandbox);
        DrawRectangleRec(btnSandbox, hoverS ? GREEN : DARKGREEN);
        DrawText("CONTINUE (SANDBOX)", btnSandbox.x + 10, btnSandbox.y + 15, 25, BLACK);

        bool hoverM = CheckCollisionPointRec(GetMousePosition(), btnMenu);
        DrawRectangleRec(btnMenu, hoverM ? LIGHTGRAY : GRAY);
        DrawText("MAIN MENU", btnMenu.x + 80, btnMenu.y + 15, 25, BLACK);
    }

    // --- ЕКРАН "GAME OVER" ---
    if (currentState == GAME_OVER) {
        // 1. Темна віньєтка та напівпрозорий фон
        DrawRectangleGradientV(0, 0, screenWidth, screenHeight, Fade(BLANK, 0.0f), Fade(MAROON, 0.9f));
        DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.6f));
        
        int textX = screenWidth / 2 - MeasureText("GAME OVER", 80) / 2;
        int textY = screenHeight / 2 - 150;

        // 2. Ефект Глітчу (з ймовірністю 20% текст "двоїться" червоним та блакитним)
        if (GetRandomValue(0, 100) > 80) { 
            DrawText("GAME OVER", textX + GetRandomValue(-6, 6), textY + GetRandomValue(-6, 6), 80, RED);
            DrawText("GAME OVER", textX + GetRandomValue(-6, 6), textY + GetRandomValue(-6, 6), 80, SKYBLUE);
        }
        DrawText("GAME OVER", textX, textY, 80, WHITE);
        
        // 3. Час виживання
        int m = (int)globalTimer / 60;
        int s = (int)globalTimer % 60;
        const char* timeText = TextFormat("Time Survived: %02d:%02d", m, s);
        DrawText(timeText, screenWidth / 2 - MeasureText(timeText, 30) / 2, screenHeight / 2 - 50, 30, LIGHTGRAY);

        // 4. Кнопки (Спробувати ще раз / Меню)
        Rectangle btnRestart = {screenWidth / 2.0f - 150, screenHeight / 2.0f + 50, 300, 60};
        Rectangle btnMenu = {screenWidth / 2.0f - 150, screenHeight / 2.0f + 130, 300, 60};

        bool hoverR = CheckCollisionPointRec(GetMousePosition(), btnRestart);
        DrawRectangleRec(btnRestart, hoverR ? LIGHTGRAY : GRAY);
        DrawText("TRY AGAIN", btnRestart.x + 80, btnRestart.y + 15, 25, BLACK);

        bool hoverM = CheckCollisionPointRec(GetMousePosition(), btnMenu);
        DrawRectangleRec(btnMenu, hoverM ? LIGHTGRAY : GRAY);
        DrawText("MAIN MENU", btnMenu.x + 80, btnMenu.y + 15, 25, BLACK);
    }

    EndDrawing();
  }

  UnloadTexture(player.texture);

  CloseWindow();
  return 0;
}
