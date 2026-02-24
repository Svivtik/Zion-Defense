#include "player.h"
#include "bullets.h"
#include <math.h>

void InitPlayer(Player *player, int screenWidth, int screenHeight) {
    player->pos = (Vector2){ screenWidth / 2.0f, screenHeight / 2.0f };
    player->radius = 20.0f;
    player->shootCooldown = 0.4f;
    player->shootTimer = 0.0f;
    player->baseDamage = 10;
    player->hasShotgun = false;
    player->shotgunCooldown = 1.5f;
    player->shotgunTimer = 0.0f;
    player->hasOrbital = false;
    player->orbitalAngle = 0.0f;
    player->orbitalRadius = 110.0f;
    player->orbitalDamage = 5;
    player->maxHealth = 100;
    player->health = 100;
    player->exp = 0;
    player->expToNextLevel = 30;
    player->level = 1;
    player->texture = LoadTexture("resource/img/gun1.png");
    player->angle = -90.0f;
    player->autoRotationSpeed = 7.5f;
}

void UpdatePlayer(Player *player, float dt) {

    // 1. Поиск ближайшей цели (Авто-прицеливание)
    float minDistance = 99999.0f;
    int targetIndex = -1;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].active) {
            float dist = Vector2Distance(player->pos, enemies[i].pos);
            if (dist < minDistance) { minDistance = dist; targetIndex = i; }
        }
    }

    // 1.1. Rotation of the turret (to the target)
    Vector2 target;
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        target = GetMousePosition();
    } else if (targetIndex != -1) {
        target = enemies[targetIndex].pos;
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

    

    // 2. Направление стрельбы (Мышь или Авто)
    Vector2 aimDir = {0};
    bool shouldShoot = false;

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        aimDir = Vector2Normalize(Vector2Subtract(GetMousePosition(), player->pos));
        shouldShoot = true;
    } else if (targetIndex != -1) {
        aimDir = Vector2Normalize(Vector2Subtract(enemies[targetIndex].pos, player->pos));
        shouldShoot = true;
    }

    // 3. Базовая стрельба
    player->shootTimer += dt;
    if (shouldShoot && player->shootTimer >= player->shootCooldown) {
        ShootBullet(player->pos, aimDir, player->baseDamage, YELLOW);
        player->shootTimer = 0.0f;
    }

    // 4. Дробовик
    if (player->hasShotgun) {
        player->shotgunTimer += dt;
        if (shouldShoot && player->shotgunTimer >= player->shotgunCooldown) {
            ShootBullet(player->pos, aimDir, player->baseDamage * 2, ORANGE);
            ShootBullet(player->pos, Vector2Rotate(aimDir, -0.3f), player->baseDamage * 2, ORANGE);
            ShootBullet(player->pos, Vector2Rotate(aimDir, 0.3f), player->baseDamage * 2, ORANGE);
            player->shotgunTimer = 0.0f;
        }
    }

    // 5. Обновление орбитального клинка
    if (player->hasOrbital) {
        player->orbitalAngle += 5.0f * dt;
    }
}

void DrawPlayer(Player *player) {
    // Башня (default)
    // DrawCircleV(player->pos, player->radius, WHITE);
    // DrawCircleV(player->pos, player->radius * 0.8f, DARKGRAY);

    // Turret
    DrawTexturePro(
        player->texture,
        (Rectangle){0, 0, player->texture.width, player->texture.height},
        (Rectangle){player->pos.x, player->pos.y, 64, 112},
        (Vector2){32, 32},
        (player->angle - 90.0f),
        WHITE
    );
    
    // Лазерный прицел
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        DrawLineEx(player->pos, GetMousePosition(), 2.0f, Fade(RED, 0.5f));
    }

    // Орбитальный клинок
    if (player->hasOrbital) {
        Vector2 orbitalPos = {
            player->pos.x + cosf(player->orbitalAngle) * player->orbitalRadius,
            player->pos.y + sinf(player->orbitalAngle) * player->orbitalRadius
        };
        DrawCircleV(orbitalPos, 15.0f, SKYBLUE);
        DrawCircleLines(player->pos.x, player->pos.y, player->orbitalRadius, Fade(SKYBLUE, 0.3f));
    }
}

void DrawPlayerUI(Player *player) {
    // Здоровье
    DrawRectangle(20, 20, 200, 20, RED);
    DrawRectangle(20, 20, (int)((player->health / (float)player->maxHealth) * 200), 20, LIME);
    DrawText(TextFormat("HP: %d/%d", player->health, player->maxHealth), 25, 22, 16, WHITE);

    // Опыт
    DrawRectangle(20, 50, 200, 10, DARKGRAY);
    DrawRectangle(20, 50, (int)((player->exp / (float)player->expToNextLevel) * 200), 10, SKYBLUE);
    DrawText(TextFormat("LVL: %d", player->level), 230, 46, 20, SKYBLUE);
}
