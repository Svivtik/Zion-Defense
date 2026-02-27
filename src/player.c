#include "player.h"
#include "bullets.h"
#include "upgrades.h"
#include <math.h>

void InitPlayer(Player *player, int screenWidth, int screenHeight) {
  player->pos = (Vector2){screenWidth / 2.0f, screenHeight / 2.0f};
  player->radius = 30.0f;
  player->shootCooldown = 0.1f;
  player->shootTimer = 0.0f;
  player->baseDamage = 10;
  player->initialDamage = 10;

  player->maxHealth = 100;
  player->health = 100;
  player->exp = 0;
  player->expToNextLevel = 30;
  player->level = 1;
  player->texture = LoadTexture("resource/img/gun1.png");
  player->angle = -90.0f;
  player->autoRotationSpeed = 7.5f;
  player->hasPierce = false;
  player->hasDoubleShot = false;
  player->hasSlow = false;
  player->hpRegen = 0.0f;
  player->regenTimer = 0.0f;
  player->hasTripleShot = false;
  player->xpMultiplier = 1.0f;
  player->xpBoostTimer = 0.0f;
  player->autoRange = 150.0f;
  player->manualRange = 300.0f;
  player->baseAutoRange = 150.0f;
  player->baseManualRange = 300.0f;
  player->hasRange25 = false;
  player->hasRange50 = false;
  player->upgradesCollected = 0;
  for (int i = 0; i < 32; i++) {
    player->hasUpgrade[i] = false;
  }
}

void UpdatePlayer(Player *player, float dt, Boss *boss) {

  // Поиск ближайшей цели (авто-аим)
  float minDistance = player->autoRange;
  int targetIndex = -1;
  bool targetIsBoss = false;

  for (int i = 0; i < MAX_ENEMIES; i++) {
    if (enemies[i].active) {
      float dist = Vector2Distance(player->pos, enemies[i].pos);
      if (dist < minDistance) {
        minDistance = dist;
        targetIndex = i;
      }
    }
  }

  if(targetIndex == -1 && boss->active && boss->pathState != BOSS_SPAWNING) {
    float distToBoss =Vector2Distance(player->pos, boss->pos);
    if ((distToBoss - boss->radius) < minDistance) {
      minDistance = distToBoss - player->autoRange;
      targetIsBoss = true;
    }
  }

  Vector2 target;
  if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
    target = GetMousePosition();
  } else if (targetIndex != -1) {
    target = enemies[targetIndex].pos;
  } else if (targetIsBoss) {
    target = boss->pos;
  }

  Vector2 direction;
  direction.x = target.x - player->pos.x;
  direction.y = target.y - player->pos.y;
  float targetAngle = atan2f(direction.y, direction.x) * RAD2DEG;
  if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
    player->angle = targetAngle;
  } else {
    player->angle += (targetAngle - player->angle) * player->autoRotationSpeed * GetFrameTime();
  }

  // Направление стрельбы
  Vector2 aimDir = {0};
  bool shouldShoot = false;
  float currentRange = 0.0f;

  if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
    aimDir = Vector2Normalize(Vector2Subtract(GetMousePosition(), player->pos));
    shouldShoot = true;
    currentRange = player->manualRange;
  } else if (targetIndex != -1) {
    aimDir = Vector2Normalize(Vector2Subtract(enemies[targetIndex].pos, player->pos));
    shouldShoot = true;
    currentRange = player->autoRange;
  } else if (targetIsBoss) {
    aimDir = Vector2Normalize(Vector2Subtract(boss->pos, player->pos));
    shouldShoot = true;
    currentRange = player->autoRange;
  }

  // Базовая стрельба
  player->shootTimer += dt;
  if (shouldShoot && player->shootTimer >= player->shootCooldown) {
    if (player->hasTripleShot) {
      ShootBullet(player, player->pos, aimDir, currentRange, player->baseDamage,
                  YELLOW);
      ShootBullet(player, player->pos, Vector2Rotate(aimDir, -0.2f),
                  currentRange, player->baseDamage, YELLOW);
      ShootBullet(player, player->pos, Vector2Rotate(aimDir, 0.2f),
                  currentRange, player->baseDamage, YELLOW);
    } else if (player->hasDoubleShot) {
      ShootBullet(player, player->pos, Vector2Rotate(aimDir, -0.1f),
                  currentRange, player->baseDamage, YELLOW);
      ShootBullet(player, player->pos, Vector2Rotate(aimDir, 0.1f),
                  currentRange, player->baseDamage, YELLOW);
    } else {
      ShootBullet(player, player->pos, aimDir, currentRange, player->baseDamage,
                  YELLOW);
    }
    player->shootTimer = 0.0f;
  }

  // Автореген хп
  if (player->hpRegen > 0) {
    player->regenTimer += dt;
    if (player->regenTimer >= 1.0f) {
      player->health += (int)player->hpRegen;
      if (player->health > player->maxHealth)
        player->health = player->maxHealth;
      player->regenTimer -= 1.0f;
    }
  }

  // Таймер опыта
  if (player->xpBoostTimer > 0) {
    player->xpBoostTimer -= dt;
    if (player->xpBoostTimer <= 0) {
      player->xpBoostTimer = 0.0f;
      player->xpMultiplier = 1.0f; // Возвращение базового множителя опыта
    }
  }
}

void DrawPlayer(Player *player) {
  DrawCircleV(player->pos, player->radius, DARKGRAY);
  DrawCircleV(player->pos, player->radius * 0.95f, BLACK);
  // Башня
  DrawTexturePro(
      player->texture,
      (Rectangle){0, 0, player->texture.width, player->texture.height},
      (Rectangle){player->pos.x, player->pos.y, 64, 112}, (Vector2){32, 28},
      (player->angle - 90.0f), WHITE);

  // Дальность колец (авто-аим и ЛКМ)
  if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
    DrawCircleLines(player->pos.x, player->pos.y, player->manualRange,
                    Fade(GREEN, 0.3f));
  } else {
    DrawCircleLines(player->pos.x, player->pos.y, player->autoRange,
                    Fade(GREEN, 0.15f));
  }

  // Лазерный прицел
  if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
    DrawLineEx(player->pos, GetMousePosition(), 2.0f, Fade(RED, 0.5f));
  }
}

void DrawPlayerUI(Player *player) {
  // Здоровье
  DrawRectangle(20, 20, 200, 20, RED);
  DrawRectangle(20, 20,
                (int)((player->health / (float)player->maxHealth) * 200), 20,
                LIME);
  DrawText(TextFormat("HP: %d/%d", player->health, player->maxHealth), 25, 22,
           16, WHITE);

  // Опыт
  if (GetAvailableUpgradesCount(player) == 0) {
    DrawRectangle(20, 50, 200, 20, SKYBLUE);
    DrawText("MAX", 25, 52, 16, WHITE);
    DrawText("LVL: MAX", 230, 50, 20, SKYBLUE);
  } else {
    DrawRectangle(20, 50, 200, 20, DARKGRAY);
    DrawRectangle(20, 50,
                  (int)((player->exp / (float)player->expToNextLevel) * 200),
                  20, SKYBLUE);
    DrawText(TextFormat("XP: %d/%d", player->exp, player->expToNextLevel), 25,
             52, 16, WHITE);
    DrawText(TextFormat("LVL: %d", player->level), 230, 50, 20, SKYBLUE);
  }

  // Статистика (для дебаг режима)
  if (debug_mode) {
    int startX = 350;
    int startY = 20;

    DrawText(TextFormat("DMG: %d", player->baseDamage), startX, startY, 18,
             RAYWHITE);
    DrawText(TextFormat("SPD: %.2f/s", 1.0f / player->shootCooldown),
             startX + 110, startY, 18, RAYWHITE);
    DrawText(TextFormat("RNG: %.0f", player->autoRange), startX + 260, startY,
             18, RAYWHITE);
    DrawText(TextFormat("REG: %.1f/s", player->hpRegen), startX + 390, startY,
             18, RAYWHITE);

    if (player->xpBoostTimer > 0) {
      DrawText(TextFormat("XP: %.1fx (%.0fs)", player->xpMultiplier,
                          player->xpBoostTimer),
               startX + 540, startY, 18, GOLD);
    } else {
      DrawText(TextFormat("XP: %.1fx", player->xpMultiplier), startX + 540,
               startY, 18, RAYWHITE);
    }

    // Активные бонусы (для дебаг режима)
    int row2Y = startY + 25;
    int curX = startX;
    if (player->hasPierce) {
      DrawText("Pierce", curX, row2Y, 16, GOLD);
      curX += 70;
    }
    if (player->hasSlow) {
      DrawText("Slow", curX, row2Y, 16, SKYBLUE);
      curX += 60;
    }
    if (player->hasDoubleShot) {
      DrawText("DoubleShot", curX, row2Y, 16, MAGENTA);
      curX += 95;
    }
    if (player->hasTripleShot) {
      DrawText("TripleShot", curX, row2Y, 16, MAGENTA);
      curX += 95;
    }
  }
}
