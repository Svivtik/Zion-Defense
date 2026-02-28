#include "bullets.h"
#include "enemies.h"
#include "gems.h"

void InitBullets(Game *game) {
    Bullet *bullets = game->bullets;
    for (int i = 0; i < MAX_BULLETS; i++) bullets[i].active = false;
}

void ShootBullet(Game *game, Vector2 pos, Vector2 dir, float maxDist,
                 int damage, Color color) {
    (void)color;  // unused, bullets are always white-gray
    Player *p = &game->player;
    Bullet *bullets = game->bullets;
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (!bullets[i].active) {
            // default to white-gray color regardless of passed parameter
            Color bulletColor = (Color){220, 220, 220, 255};
            bullets[i] = (Bullet){pos, dir, 600.0f, 5.0f, damage, bulletColor, true, 
                                p->hasPierce, p->hasSlow, p->hasPierce ? 2 : 1, pos,
                                maxDist, {{0}}, 0};
            break;
        }
    }
}

void UpdateBulletsAndCollisions(int screenW, int screenH, float dt, Game *game,
                                Boss *boss) {
    Bullet *bullets = game->bullets;
    Enemy *enemies = game->enemies;
    for (int b = 0; b < MAX_BULLETS; b++) {
        if (!bullets[b].active)
            continue;

        // Політ кулі гравця
        bullets[b].pos =
            Vector2Add(bullets[b].pos,
                       Vector2Scale(bullets[b].dir, bullets[b].speed * dt));

        // shift trail after moving so it stays synced with bullet
        if (bullets[b].trailLen < 5) bullets[b].trailLen++;
        for (int ti = bullets[b].trailLen - 1; ti > 0; ti--) {
            bullets[b].trail[ti] = bullets[b].trail[ti - 1];
        }
        bullets[b].trail[0] = bullets[b].pos;

        if (bullets[b].pos.x < 0 || bullets[b].pos.x > screenW ||
            bullets[b].pos.y < 0 || bullets[b].pos.y > screenH) {
            bullets[b].active = false;
            continue;
        }

        if (Vector2Distance(bullets[b].startPos, bullets[b].pos) >
            bullets[b].maxDist) {
            bullets[b].active = false;
            continue;
        }

        bool bulletHit = false;

        // КОЛІЗІЯ З БОСОМ
        if (boss->active && boss->pathState != BOSS_SPAWNING) {
            if (CheckCollisionCircles(bullets[b].pos, bullets[b].radius,
                                      boss->pos, boss->radius)) {
                boss->health -= bullets[b].damage;
                bulletHit = true;
            }
        }

        // ЗБИТТЯ КУЛЬ БОСА
        if (!bulletHit && boss->active) {
            for (int i = 0; i < MAX_BOSS_BULLETS; i++) {
                if (boss->bullets[i].active) {
                    if (CheckCollisionCircles(bullets[b].pos, bullets[b].radius,
                                              boss->bullets[i].pos,
                                              boss->bullets[i].radius)) {
                        boss->bullets[i].active = false;  // Знищуємо кулю боса
                        bulletHit = true;  // Знищуємо кулю гравця
                        break;
                    }
                }
            }
        }

        // КОЛІЗІЇ З МІНЬЙОНАМИ
        if (!bulletHit) {
            for (int e = 0; e < MAX_ENEMIES; e++) {
                if (!enemies[e].active) continue;

                if (CheckCollisionCircles(bullets[b].pos, bullets[b].radius,
                                          enemies[e].pos, enemies[e].radius)) {
                    enemies[e].health -= bullets[b].damage;

                    if (bullets[b].slow) {
                        enemies[e].speed = enemies[e].baseSpeed * 0.5f;
                        enemies[e].slowTimer = 2.0f;
                    }

                    bulletHit = true;

                    if (enemies[e].health <= 0) {
                        enemies[e].active = false;
                        PlaySound(game->sfxCrunch);  // Play crunch sound when
                                                     // enemy dies
                        SpawnGem(game, enemies[e].pos, enemies[e].xpDrop);

                        SpawnDeathEffect(game, enemies[e].pos,
                                         enemies[e].radius, enemies[e].type,
                                         enemies[e].rotation);
                        SpawnDeathEffect(game, enemies[e].pos,
                                         (enemies[e].radius - 1.0f),
                                         enemies[e].type, enemies[e].rotation);
                        SpawnDeathEffect(game, enemies[e].pos,
                                         (enemies[e].radius - 2.5f),
                                         enemies[e].type, enemies[e].rotation);
                        SpawnDeathEffect(game, enemies[e].pos,
                                         (enemies[e].radius - 4.5f),
                                         enemies[e].type, enemies[e].rotation);
                    }
                    break;
                }
            }
        }

        // 4. Обробка пробивання
        if (bulletHit) {
            bullets[b].hitCount--;
            if (bullets[b].hitCount <= 0) {
                bullets[b].active = false;
            } else {
                bullets[b].pos = Vector2Add(
                    bullets[b].pos, Vector2Scale(bullets[b].dir, 20.0f));
            }
        }
    }
}

void DrawBullets(Game *game) {
    Bullet *bullets = game->bullets;
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (!bullets[i].active) continue;

        // draw trail ghosting
        for (int t = 0; t < bullets[i].trailLen; t++) {
            float alpha = 255 * (1.0f - (float)t / bullets[i].trailLen);
            Color c = bullets[i].color;
            c.a = (unsigned char)alpha;
            DrawCircleV(bullets[i].trail[t], bullets[i].radius, c);
        }

        // draw elongated bullet
        float angle = atan2f(bullets[i].dir.y, bullets[i].dir.x) * RAD2DEG;
        // shorten bullet body to avoid looking like two overlapping circles
        Vector2 size = {bullets[i].radius * 1.5f, bullets[i].radius};
        DrawRectanglePro(
            (Rectangle){bullets[i].pos.x - size.x / 2,
                        bullets[i].pos.y - size.y / 2, size.x, size.y},
            (Vector2){size.x / 2, size.y / 2}, angle, bullets[i].color);
    }
}
