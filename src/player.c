#include <math.h>
#include "bullets.h"
#include "player.h"
#include "shells.h"
#include "upgrades.h"
#include "database.h"
static float AngleDifference(float a, float b) {
    float diff = fmodf(b - a + 180.0f, 360.0f) - 180.0f;
    return diff;
}

void SpawnMuzzleFlash(Game *game, Vector2 gunPos, Vector2 aimDir) {
    for (int i = 0; i < MAX_MUZZLE_FLASHES; i++) {
        if (!game->muzzleFlashes[i].active) {
            if (Vector2Length(aimDir) < 0.01f) return;
            aimDir = Vector2Normalize(aimDir);

            // Смещение к дулу
            float muzzleOffset = 72.0f;

            Vector2 muzzlePos = Vector2Add(gunPos, Vector2Scale(aimDir, muzzleOffset));

            game->muzzleFlashes[i].pos = muzzlePos;
            game->muzzleFlashes[i].rotation = atan2f(aimDir.y, aimDir.x) * RAD2DEG;
            game->muzzleFlashes[i].life = 0.06f;
            game->muzzleFlashes[i].maxLife = 0.06f;
            game->muzzleFlashes[i].scale = 0.7f;
            game->muzzleFlashes[i].active = true;
            break;
        }
    }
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
    player->autoRotationSpeed = 12.5f;  // Speed of automatic turret rotation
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

void UpdatePlayer(Game *game, float dt, Boss *boss) {
    Player *player = &game->player;
    Enemy *enemies = game->enemies;
    float minDistance = game->player.autoRange;
    int targetIndex = -1;
    player->isAimed = false;
    bool targetIsBoss = false;

    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (game->enemies[i].active) {
            float dist = Vector2Distance(game->player.pos, game->enemies[i].pos);
            if (dist < minDistance) {
                minDistance = dist;
                targetIndex = i;
            }
        }
    }

    if (targetIndex == -1 && boss->active && boss->pathState != BOSS_SPAWNING) {
        float distToBoss = Vector2Distance(player->pos, boss->pos);
        if ((distToBoss - boss->radius) < minDistance) {
            minDistance = distToBoss - player->autoRange;
            targetIsBoss = true;
        }
    }

    Vector2 target;
    Vector2 direction;
    float targetAngle;

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        target = GetVirtualMousePos();
    } else if (targetIndex != -1) {
        target = enemies[targetIndex].pos;
    } else if (targetIsBoss) {
        target = boss->pos;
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
        aimDir = Vector2Normalize(Vector2Subtract(GetVirtualMousePos(), player->pos));
        shouldShoot = true;
        currentRange = player->manualRange;
    } else if (targetIndex != -1) {
        aimDir = Vector2Normalize(Vector2Subtract(enemies[targetIndex].pos, player->pos));
        shouldShoot = true;
        currentRange = player->manualRange;
    } else if (targetIsBoss) {
        aimDir = Vector2Normalize(Vector2Subtract(boss->pos, player->pos));
        shouldShoot = true;
        currentRange = player->manualRange;
    }

    // Базовая стрельба
    player->shootTimer += dt;
    if (player->isAimed && shouldShoot &&
        player->shootTimer >= player->shootCooldown) {
        if (player->hasTripleShot) {
            ShootBullet(game, player->pos, aimDir, currentRange, player->baseDamage, YELLOW);
            ShootBullet(game, player->pos, Vector2Rotate(aimDir, -0.15f),
                        currentRange, player->baseDamage, YELLOW);
            ShootBullet(game, player->pos, Vector2Rotate(aimDir, 0.15f),
                        currentRange, player->baseDamage, YELLOW);
            SpawnMuzzleFlash(game, player->pos, aimDir);
            SpawnShell(game, player->pos, aimDir);
            SpawnShell(game, player->pos, aimDir);
            SpawnShell(game, player->pos, aimDir);
        } else if (player->hasDoubleShot) {
            ShootBullet(game, player->pos, Vector2Rotate(aimDir, -0.075f),
                        currentRange, player->baseDamage, YELLOW);
            ShootBullet(game, player->pos, Vector2Rotate(aimDir, 0.075f),
                        currentRange, player->baseDamage, YELLOW);
            SpawnMuzzleFlash(game, player->pos, aimDir);
            SpawnShell(game, player->pos, aimDir);
            SpawnShell(game, player->pos, aimDir);
        } else {
            ShootBullet(game, player->pos, aimDir, currentRange,
                        player->baseDamage, YELLOW);
            SpawnMuzzleFlash(game, player->pos, aimDir);
            SpawnShell(game, player->pos, aimDir);
        }

        // Play shoot sound once per shot (not per bullet)
        if (!player->shootSoundPlayed) {
            PlaySound(game->sfxTapConga);
            player->shootSoundPlayed = true;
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
            if (player->health > player->maxHealth) {
                player->health = player->maxHealth;
			}
            player->regenTimer -= 1.0f;
        }
    }

    // Таймер опыта
    if (player->xpBoostTimer > 0) {
        player->xpBoostTimer -= dt;
        if (player->xpBoostTimer <= 0) {
            player->xpBoostTimer = 0.0f;
            player->xpMultiplier = 1.0f;  // Возвращение базового множителя опыта
        }
    }
}

void UpdateMuzzleFlashes(Game *game, float dt) {
    for (int i = 0; i < MAX_MUZZLE_FLASHES; i++) {
        MuzzleFlash *m = &game->muzzleFlashes[i];
        if (!m->active) 
			continue;

        m->life -= dt;
        // лёгкое увеличение для эффекта взрыва
        m->scale += 4.0f * dt;

        if (m->life <= 0.0f)
            m->active = false;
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
    DrawCircleLines(player->pos.x, player->pos.y, player->autoRange, Fade(GREEN, 0.15f));

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        DrawCircleLines(player->pos.x, player->pos.y, player->manualRange,
                        Fade(GREEN, 0.3f));
    } 
	else {
        DrawCircleLines(player->pos.x, player->pos.y, player->manualRange,
                        DARKGRAY);
    }

    // Лазерный прицел
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        DrawLineEx(player->pos, GetVirtualMousePos(), 2.0f, Fade(RED, 0.5f));
    }
}

void DrawMuzzleFlashes(Game *game) {
    for (int i = 0; i < MAX_MUZZLE_FLASHES; i++) {
        MuzzleFlash *m = &game->muzzleFlashes[i];
        if (!m->active) 
			continue;

        // Нормализованное время жизни (0-1)
        float t = m->life / m->maxLife;

        // Быстрое затухание
        Color color = Fade(WHITE, t);

        // Используем небольшой размер, а не размер текстуры
        float size = 64.0f * m->scale;  // базовый размер вспышки

        Rectangle source = {0, 0, (float)game->muzzleFlashTex.width,
                            (float)game->muzzleFlashTex.height};

        Rectangle dest = {m->pos.x, m->pos.y, size, size};

        // центр текстуры
        Vector2 origin = {size / 2.0f, size / 2.0f};

        DrawTexturePro(game->muzzleFlashTex, source, dest, origin, m->rotation, color);
    }
}

void DrawPlayerUI(Game *game) {
    Player *player = &game->player;

    // Здоровье
    DrawRectangle(20, 20, 200, 20, RED);
    DrawRectangle(20, 20,
                  (int)((player->health / (float)player->maxHealth) * 200), 20,
                  LIME);
    DrawTextEx(game->font, TextFormat(translate("HP"), player->health, player->maxHealth), (Vector2) {25, 20},
           20, 1, WHITE);

    // Опыт
    DrawRectangle(20, 50, 200, 20, DARKGRAY);
    DrawRectangle(20, 50,
                  (int)((player->exp / (float)player->expToNextLevel) * 200),
                  20, SKYBLUE);
    DrawTextEx(game->font, TextFormat(translate("XP"), player->exp, player->expToNextLevel), (Vector2) {25, 50},
           20, 1, WHITE);
    DrawTextEx(game->font, TextFormat(translate("LVL"), player->level), (Vector2) {230, 50}, 25, 1, SKYBLUE);

    // Статистика (для дебаг режима)
    if (game->debug_mode) {
        int startX = 350;
        int startY = 20;

        DrawText(TextFormat("DMG: %d", player->baseDamage), startX, startY, 18,
                 RAYWHITE);
        DrawText(TextFormat("SPD: %.2f/s", 1.0f / player->shootCooldown),
                 startX + 110, startY, 18, RAYWHITE);
        DrawText(TextFormat("RNG: %.0f", player->autoRange), startX + 260,
                 startY, 18, RAYWHITE);
        DrawText(TextFormat("REG: %.1f/s", player->hpRegen), startX + 390,
                 startY, 18, RAYWHITE);

        if (player->xpBoostTimer > 0) {
            DrawText(TextFormat("XP: %.1fx (%.0fs)", player->xpMultiplier,
                                player->xpBoostTimer),
                     startX + 540, startY, 18, GOLD);
        } else {
            DrawText(TextFormat("XP: %.1fx", player->xpMultiplier),
                     startX + 540, startY, 18, RAYWHITE);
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
