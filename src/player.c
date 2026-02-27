#include "player.h"
#include "bullets.h"
#include "upgrades.h"
#include <math.h>

static float AngleDifference(float a, float b) {
    float diff = fmodf(b - a + 180.0f, 360.0f) - 180.0f;
    return diff;
}

void InitPlayer(Player *player, int screenWidth, int screenHeight) {
  player->pos = (Vector2){screenWidth / 2.0f, screenHeight / 2.0f};
  player->radius = 30.0f;
  player->shootCooldown = 0.1f;
  player->shootTimer = 0.0f;
  player->baseDamage = 10;
  player->initialDamage = 10;
  player->isAimed = false;
  player->maxHealth = 100;
  player->health = 100;
  player->exp = 0;
  player->expToNextLevel = 100;
  player->level = 1;
  player->texture = LoadTexture("resource/img/gun1.png");
  player->angle = -90.0f;
  player->autoRotationSpeed = 12.5f; // Speed of automatic turret rotation
  player->hasPierce = false;
  player->hasDoubleShot = false;
  player->hasSlow = false;
  player->hpRegen = 0.0f;
  player->regenTimer = 0.0f;
  player->hasTripleShot = false;
  player->xpMultiplier = 1.0f;
  player->xpBoostTimer = 0.0f;
  player->autoRange = 200.0f;
  player->manualRange = 300.0f;
  player->baseAutoRange = 200.0f;
  player->baseManualRange = 300.0f;
  player->hasRange25 = false;
  player->hasRange50 = false;
  player->upgradesCollected = 0;
  player->shootSoundPlayed = false;
  for (int i = 0; i < 32; i++) {
    player->hasUpgrade[i] = false;
  }
}

void UpdatePlayer(Game *game, float dt) {
  Player *player = &game->player;
  Enemy *enemies = game->enemies;
  float minDistance = game->player.autoRange;
  int targetIndex = -1;
  player->isAimed = false;
  for (int i = 0; i < MAX_ENEMIES; i++) {
    if (game->enemies[i].active) {
      float dist = Vector2Distance(game->player.pos, game->enemies[i].pos);
      if (dist < minDistance) {
        minDistance = dist;
        targetIndex = i;
      }
    }
  }

  // Вращение башни (на цель)
  Vector2 target;
  Vector2 direction;
  float targetAngle;

  if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
    target = GetMousePosition();
  } else if (targetIndex != -1) {
    target = enemies[targetIndex].pos;
  }

  if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) || targetIndex != -1) {

    direction.x = target.x - player->pos.x;
    direction.y = target.y - player->pos.y;
    targetAngle = atan2f(direction.y, direction.x) * RAD2DEG;

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        player->angle = targetAngle;
        player->isAimed = true;
    } else {
        float angleDiff = AngleDifference(player->angle, targetAngle);
        player->angle += angleDiff * player->autoRotationSpeed * dt;

        if (fabsf(angleDiff) < 1.0f) {
            player->isAimed = true;
        }
    }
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
    aimDir = Vector2Normalize(
        Vector2Subtract(enemies[targetIndex].pos, player->pos));
    shouldShoot = true;
    currentRange = player->manualRange;
  }

  // Базовая стрельба
  player->shootTimer += dt;
  if (player->isAimed && shouldShoot && player->shootTimer >= player->shootCooldown) {
    if (player->hasTripleShot) {
      ShootBullet(game, player->pos, aimDir, currentRange, player->baseDamage,
                  YELLOW);
      ShootBullet(game, player->pos, Vector2Rotate(aimDir, -0.15f), currentRange,
                  player->baseDamage, YELLOW);
      ShootBullet(game, player->pos, Vector2Rotate(aimDir, 0.15f), currentRange,
                  player->baseDamage, YELLOW);
    } else if (player->hasDoubleShot) {
      ShootBullet(game, player->pos, Vector2Rotate(aimDir, -0.075f), currentRange,
                  player->baseDamage, YELLOW);
      ShootBullet(game, player->pos, Vector2Rotate(aimDir, 0.075f), currentRange,
                  player->baseDamage, YELLOW);
    } else {
      ShootBullet(game, player->pos, aimDir, currentRange, player->baseDamage,
                  YELLOW);
    }
    // Play shoot sound once per shot (not per bullet)
    if (!player->shootSoundPlayed) {
      PlaySound(game->sfxTapConga);
      player->shootSoundPlayed = true;
    }
    player->shootTimer = 0.0f;
  } else if (player->shootTimer < player->shootCooldown) {
    // Reset the flag when cooldown period is active
    player->shootSoundPlayed = false;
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

void DrawPlayer(Game *game) {
  Player *player = &game->player;
  DrawCircleV(player->pos, player->radius, DARKGRAY);
  DrawCircleV(player->pos, player->radius * 0.95f, BLACK);
  // Башня
  DrawTexturePro(
      player->texture,
      (Rectangle){0, 0, player->texture.width, player->texture.height},
      (Rectangle){player->pos.x, player->pos.y, 64, 112}, (Vector2){32, 28},
      (player->angle - 90.0f), WHITE);

  // Дальность колец (авто-аим и ЛКМ)
  DrawCircleLines(player->pos.x, player->pos.y, player->autoRange,
                  Fade(GREEN, 0.15f));

  if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
    DrawCircleLines(player->pos.x, player->pos.y, player->manualRange,
                    Fade(GREEN, 0.3f));
  } else {
    DrawCircleLines(player->pos.x, player->pos.y, player->manualRange,
                    DARKGRAY);
  }

  // Лазерный прицел
  if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
    DrawLineEx(player->pos, GetMousePosition(), 2.0f, Fade(RED, 0.5f));
  }
}

void DrawPlayerUI(Game *game) {
  Player *player = &game->player;

  // Здоровье
  DrawRectangle(20, 20, 200, 20, RED);
  DrawRectangle(20, 20,
                (int)((player->health / (float)player->maxHealth) * 200), 20,
                LIME);
  DrawText(TextFormat("HP: %d/%d", player->health, player->maxHealth), 25, 22,
           16, WHITE);

  // Опыт
  DrawRectangle(20, 50, 200, 20, DARKGRAY);
  DrawRectangle(20, 50,
                (int)((player->exp / (float)player->expToNextLevel) * 200), 20,
                SKYBLUE);
  DrawText(TextFormat("XP: %d/%d", player->exp, player->expToNextLevel), 25, 52,
           16, WHITE);
  DrawText(TextFormat("LVL: %d", player->level), 230, 50, 20, SKYBLUE);

  // Статистика (для дебаг режима)
  if (game->debug_mode) {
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
