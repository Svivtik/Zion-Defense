#include "enemies.h"
#include "gems.h"
#include <math.h>

void InitEnemies(void) {
    for (int i = 0; i < MAX_ENEMIES; i++) enemies[i].active = false;
}

void SpawnEnemy(Vector2 pos, int health, float speed, int damage) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].active) {
            enemies[i] = (Enemy){pos, 12.0f, speed, health, damage, true};
            break;
        }
    }
}

void UpdateEnemies(Player *player, float dt) {
    Vector2 orbitalPos = {0};
    if (player->hasOrbital) {
        orbitalPos.x = player->pos.x + cosf(player->orbitalAngle) * player->orbitalRadius;
        orbitalPos.y = player->pos.y + sinf(player->orbitalAngle) * player->orbitalRadius;
    }

    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].active) {
            // Движение к игроку
            Vector2 dir = Vector2Normalize(Vector2Subtract(player->pos, enemies[i].pos));
            enemies[i].pos = Vector2Add(enemies[i].pos, Vector2Scale(dir, enemies[i].speed * dt));

            // Урон по башне
            if (CheckCollisionCircles(enemies[i].pos, enemies[i].radius, player->pos, player->radius)) {
                player->health -= enemies[i].damage;
                enemies[i].active = false; 
                if (player->health <= 0) currentState = GAME_OVER;
            }

            // Урон от Орбитального клинка
            if (player->hasOrbital && enemies[i].active) {
                if (CheckCollisionCircles(enemies[i].pos, enemies[i].radius, orbitalPos, 15.0f)) {
                    enemies[i].health -= player->orbitalDamage;
                    if (enemies[i].health <= 0) {
                        enemies[i].active = false;
                        SpawnGem(enemies[i].pos, 15);
                    }
                }
            }
        }
    }
}

void DrawEnemies(void) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].active) {
            DrawRectangleV((Vector2){enemies[i].pos.x - 10, enemies[i].pos.y - 10}, (Vector2){20, 20}, PURPLE);
            DrawRectangleLines(enemies[i].pos.x - 10, enemies[i].pos.y - 10, 20, 20, PINK);
        }
    }
}
