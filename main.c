#include "raylib.h"
#include "raymath.h"
#include <stdbool.h>

#define MAX_ENEMIES 500
#define MAX_BULLETS 1000

// --- СТРУКТУРЫ ---
typedef struct Enemy {
    Vector2 pos;
    float radius;
    float speed;
    int health;
    bool active;
} Enemy;

typedef struct Bullet {
    Vector2 pos;
    Vector2 dir;
    float speed;
    float radius;
    int damage;
    bool active;
} Bullet;

typedef struct Player {
    Vector2 pos;
    float radius;
    float shootTimer;
    float shootCooldown;
} Player;

// --- ГЛОБАЛЬНЫЕ ПУЛЫ ---
Enemy enemies[MAX_ENEMIES] = {0};
Bullet bullets[MAX_BULLETS] = {0};

// --- ФУНКЦИИ ---
void SpawnEnemy(Vector2 pos, int health, float speed) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].active) {
            enemies[i].pos = pos;
            enemies[i].radius = 10.0f;
            enemies[i].speed = speed;
            enemies[i].health = health;
            enemies[i].active = true;
            break;
        }
    }
}

void ShootBullet(Vector2 pos, Vector2 target, int damage) {
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (!bullets[i].active) {
            bullets[i].pos = pos;
            // Вычисляем вектор направления
            Vector2 dir = Vector2Subtract(target, pos);
            bullets[i].dir = Vector2Normalize(dir);
            bullets[i].speed = 500.0f;
            bullets[i].radius = 4.0f;
            bullets[i].damage = damage;
            bullets[i].active = true;
            break;
        }
    }
}

int main(void) {
    const int screenWidth = 800;
    const int screenHeight = 800;

    InitWindow(screenWidth, screenHeight, "Geometry Tower - Prototype");
    SetTargetFPS(60);

    Player player = {
        .pos = { screenWidth / 2.0f, screenHeight / 2.0f },
        .radius = 20.0f,
        .shootCooldown = 0.2f, // 5 выстрелов в секунду
        .shootTimer = 0.0f
    };

    // Главный цикл
    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // --- 1. ЛОГИКА (Update) ---
        
        // Спавн врагов по клику (для тестов) или по таймеру
        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
            SpawnEnemy(GetMousePosition(), 10, 100.0f);
        }

        // Поиск ближайшей цели для башни
        float minDistance = 99999.0f;
        int targetIndex = -1;
        for (int i = 0; i < MAX_ENEMIES; i++) {
            if (enemies[i].active) {
                float dist = Vector2Distance(player.pos, enemies[i].pos);
                if (dist < minDistance) {
                    minDistance = dist;
                    targetIndex = i;
                }
            }
        }

        // Стрельба
        player.shootTimer += dt;
        if (player.shootTimer >= player.shootCooldown && targetIndex != -1) {
            ShootBullet(player.pos, enemies[targetIndex].pos, 5);
            player.shootTimer = 0.0f;
        }

        // Движение пуль
        for (int i = 0; i < MAX_BULLETS; i++) {
            if (bullets[i].active) {
                bullets[i].pos = Vector2Add(bullets[i].pos, Vector2Scale(bullets[i].dir, bullets[i].speed * dt));
                
                // Деактивация пули при вылете за экран
                if (bullets[i].pos.x < 0 || bullets[i].pos.x > screenWidth ||
                    bullets[i].pos.y < 0 || bullets[i].pos.y > screenHeight) {
                    bullets[i].active = false;
                }
            }
        }

        // Движение врагов к башне
        for (int i = 0; i < MAX_ENEMIES; i++) {
            if (enemies[i].active) {
                Vector2 dir = Vector2Normalize(Vector2Subtract(player.pos, enemies[i].pos));
                enemies[i].pos = Vector2Add(enemies[i].pos, Vector2Scale(dir, enemies[i].speed * dt));
            }
        }

        // Проверка столкновений (Пуля -> Враг)
        for (int b = 0; b < MAX_BULLETS; b++) {
            if (!bullets[b].active) continue;
            
            for (int e = 0; e < MAX_ENEMIES; e++) {
                if (!enemies[e].active) continue;

                if (CheckCollisionCircles(bullets[b].pos, bullets[b].radius, enemies[e].pos, enemies[e].radius)) {
                    enemies[e].health -= bullets[b].damage;
                    bullets[b].active = false; // Пуля уничтожается
                    
                    if (enemies[e].health <= 0) {
                        enemies[e].active = false; // Враг умирает
                    }
                    break;
                }
            }
        }


        // --- 2. ОТРИСОВКА (Draw) ---
        BeginDrawing();
        ClearBackground(DARKGRAY);

        // Рисуем врагов (квадраты)
        for (int i = 0; i < MAX_ENEMIES; i++) {
            if (enemies[i].active) {
                // Используем фиолетовый цвет, как на вашем референсе
                DrawRectangleV((Vector2){enemies[i].pos.x - 10, enemies[i].pos.y - 10}, (Vector2){20, 20}, PURPLE);
                DrawRectangleLines(enemies[i].pos.x - 10, enemies[i].pos.y - 10, 20, 20, PINK);
            }
        }

        // Рисуем пули
        for (int i = 0; i < MAX_BULLETS; i++) {
            if (bullets[i].active) {
                DrawCircleV(bullets[i].pos, bullets[i].radius, YELLOW);
            }
        }

        // Рисуем игрока (башню)
        DrawCircleV(player.pos, player.radius, WHITE);
        DrawCircleV(player.pos, player.radius * 0.8f, BLACK);

        DrawText("Right click to spawn enemies!", 10, 10, 20, LIGHTGRAY);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
