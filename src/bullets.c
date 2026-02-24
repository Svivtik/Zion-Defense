#include "bullets.h"
#include "gems.h"

void InitBullets(void) {
    for (int i = 0; i < MAX_BULLETS; i++) bullets[i].active = false;
}

void ShootBullet(Vector2 pos, Vector2 dir, int damage, Color color) {
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (!bullets[i].active) {
            bullets[i] = (Bullet){pos, dir, 600.0f, 5.0f, damage, color, true};
            break;
        }
    }
}

void UpdateBulletsAndCollisions(int screenW, int screenH, float dt) {
    for (int b = 0; b < MAX_BULLETS; b++) {
        if (!bullets[b].active) continue;

        // Полет
        bullets[b].pos = Vector2Add(bullets[b].pos, Vector2Scale(bullets[b].dir, bullets[b].speed * dt));
        if (bullets[b].pos.x < 0 || bullets[b].pos.x > screenW ||
            bullets[b].pos.y < 0 || bullets[b].pos.y > screenH) {
            bullets[b].active = false;
            continue;
        }

        // Коллизии с врагами
        for (int e = 0; e < MAX_ENEMIES; e++) {
            if (!enemies[e].active) continue;

            if (CheckCollisionCircles(bullets[b].pos, bullets[b].radius, enemies[e].pos, enemies[e].radius)) {
                enemies[e].health -= bullets[b].damage;
                bullets[b].active = false; 
                
                if (enemies[e].health <= 0) {
                    enemies[e].active = false;
                    SpawnGem(enemies[e].pos, 10);
                }
                break;
            }
        }
    }
}

void DrawBullets(void) {
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (bullets[i].active) DrawCircleV(bullets[i].pos, bullets[i].radius, bullets[i].color);
    }
}
