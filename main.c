#include "raylib.h"
#include "raymath.h"
#include <stdbool.h>
#include <stdio.h>

#define MAX_ENEMIES 500
#define MAX_BULLETS 1000
#define MAX_GEMS 1000

// --- СОСТОЯНИЯ ИГРЫ ---
typedef enum GameState {
    PLAYING,
    UPGRADE,
    GAME_OVER
} GameState;

// --- СТРУКТУРЫ ---
typedef struct Enemy {
    Vector2 pos;
    float radius;
    float speed;
    int health;
    int damage;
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

typedef struct Gem {
    Vector2 pos;
    int value;
    float radius;
    bool active;
} Gem;

typedef struct Player {
    Vector2 pos;
    float radius;
    float shootTimer;
    float shootCooldown;
    
    // Новые статы для RPG-элемента
    int health;
    int maxHealth;
    int exp;
    int expToNextLevel;
    int level;
    float magnetRadius;
} Player;

// --- ГЛОБАЛЬНЫЕ ПУЛЫ ---
Enemy enemies[MAX_ENEMIES] = {0};
Bullet bullets[MAX_BULLETS] = {0};
Gem gems[MAX_GEMS] = {0};

// --- ФУНКЦИИ ---
void SpawnEnemy(Vector2 pos, int health, float speed, int damage) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].active) {
            enemies[i].pos = pos;
            enemies[i].radius = 12.0f;
            enemies[i].speed = speed;
            enemies[i].health = health;
            enemies[i].damage = damage;
            enemies[i].active = true;
            break;
        }
    }
}

void ShootBullet(Vector2 pos, Vector2 target, int damage) {
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (!bullets[i].active) {
            bullets[i].pos = pos;
            bullets[i].dir = Vector2Normalize(Vector2Subtract(target, pos));
            bullets[i].speed = 600.0f;
            bullets[i].radius = 4.0f;
            bullets[i].damage = damage;
            bullets[i].active = true;
            break;
        }
    }
}

void SpawnGem(Vector2 pos, int value) {
    for (int i = 0; i < MAX_GEMS; i++) {
        if (!gems[i].active) {
            gems[i].pos = pos;
            gems[i].value = value;
            gems[i].radius = 4.0f;
            gems[i].active = true;
            break;
        }
    }
}

int main(void) {
    const int screenWidth = 800;
    const int screenHeight = 800;

    InitWindow(screenWidth, screenHeight, "Geometry Tower - Alpha 0.2");
    SetTargetFPS(60);

    GameState state = PLAYING;

    Player player = {
        .pos = { screenWidth / 2.0f, screenHeight / 2.0f },
        .radius = 20.0f,
        .shootCooldown = 0.3f, // Скорострельность
        .shootTimer = 0.0f,
        .maxHealth = 100,
        .health = 100,
        .exp = 0,
        .expToNextLevel = 50, // Опыта до 2 уровня
        .level = 1,
        .magnetRadius = 150.0f // Радиус притяжения кристаллов
    };

    float spawnTimer = 0.0f;
    float spawnRate = 1.0f; // 1 враг в секунду

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // ==========================================
        // СОСТОЯНИЕ: ИГРА
        // ==========================================
        if (state == PLAYING) {
            // --- 1. СПАВНЕР ВРАГОВ ---
            spawnTimer += dt;
            if (spawnTimer >= spawnRate) {
                // Спавним за пределами экрана
                Vector2 spawnPos;
                if (GetRandomValue(0, 1) == 0) {
                    spawnPos.x = GetRandomValue(-100, screenWidth + 100);
                    spawnPos.y = GetRandomValue(0, 1) == 0 ? -100 : screenHeight + 100;
                } else {
                    spawnPos.x = GetRandomValue(0, 1) == 0 ? -100 : screenWidth + 100;
                    spawnPos.y = GetRandomValue(-100, screenHeight + 100);
                }
                
                SpawnEnemy(spawnPos, 10 + (player.level * 2), 80.0f + (player.level * 5), 10);
                spawnTimer = 0.0f;
                
                // Слегка ускоряем спавн со временем
                if (spawnRate > 0.2f) spawnRate -= 0.01f; 
            }

            // --- 2. ЛОГИКА ИГРОКА (Стрельба) ---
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

            player.shootTimer += dt;
            if (player.shootTimer >= player.shootCooldown && targetIndex != -1) {
                ShootBullet(player.pos, enemies[targetIndex].pos, 5 + player.level);
                player.shootTimer = 0.0f;
            }

            // --- 3. ДВИЖЕНИЕ ОБЪЕКТОВ ---
            // Пули
            for (int i = 0; i < MAX_BULLETS; i++) {
                if (bullets[i].active) {
                    bullets[i].pos = Vector2Add(bullets[i].pos, Vector2Scale(bullets[i].dir, bullets[i].speed * dt));
                    if (bullets[i].pos.x < 0 || bullets[i].pos.x > screenWidth ||
                        bullets[i].pos.y < 0 || bullets[i].pos.y > screenHeight) {
                        bullets[i].active = false;
                    }
                }
            }

            // Враги
            for (int i = 0; i < MAX_ENEMIES; i++) {
                if (enemies[i].active) {
                    Vector2 dir = Vector2Normalize(Vector2Subtract(player.pos, enemies[i].pos));
                    enemies[i].pos = Vector2Add(enemies[i].pos, Vector2Scale(dir, enemies[i].speed * dt));

                    // Столкновение врага с башней
                    if (CheckCollisionCircles(enemies[i].pos, enemies[i].radius, player.pos, player.radius)) {
                        player.health -= enemies[i].damage;
                        enemies[i].active = false; // Враг камикадзе
                        if (player.health <= 0) state = GAME_OVER;
                    }
                }
            }

            // Гемы (Магнит)
            for (int i = 0; i < MAX_GEMS; i++) {
                if (gems[i].active) {
                    float dist = Vector2Distance(player.pos, gems[i].pos);
                    // Если гем в радиусе магнита — летит к игроку
                    if (dist < player.magnetRadius) {
                        Vector2 dir = Vector2Normalize(Vector2Subtract(player.pos, gems[i].pos));
                        gems[i].pos = Vector2Add(gems[i].pos, Vector2Scale(dir, 400.0f * dt));
                    }
                    // Если гем коснулся игрока — собираем
                    if (dist < player.radius) {
                        player.exp += gems[i].value;
                        gems[i].active = false;
                        
                        // ПРОВЕРКА LEVEL UP
                        if (player.exp >= player.expToNextLevel) {
                            player.level++;
                            player.exp -= player.expToNextLevel;
                            player.expToNextLevel = (int)(player.expToNextLevel * 1.5f);
                            state = UPGRADE; // СТАВИМ НА ПАУЗУ
                        }
                    }
                }
            }

            // --- 4. КОЛЛИЗИИ (Пули и Враги) ---
            for (int b = 0; b < MAX_BULLETS; b++) {
                if (!bullets[b].active) continue;
                for (int e = 0; e < MAX_ENEMIES; e++) {
                    if (!enemies[e].active) continue;

                    if (CheckCollisionCircles(bullets[b].pos, bullets[b].radius, enemies[e].pos, enemies[e].radius)) {
                        enemies[e].health -= bullets[b].damage;
                        bullets[b].active = false; 
                        
                        if (enemies[e].health <= 0) {
                            enemies[e].active = false;
                            SpawnGem(enemies[e].pos, 10); // Из врага выпадает 10 опыта
                        }
                        break;
                    }
                }
            }
        }
        
        // ==========================================
        // СОСТОЯНИЕ: ВЫБОР УЛУЧШЕНИЯ
        // ==========================================
        else if (state == UPGRADE) {
            // Простейшая заглушка для прокачки (продолжаем по нажатию пробела)
            if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) {
                // Например, улучшаем скорострельность
                if (player.shootCooldown > 0.05f) player.shootCooldown -= 0.02f;
                state = PLAYING;
            }
        }

        // ==========================================
        // ОТРИСОВКА
        // ==========================================
        BeginDrawing();
        ClearBackground((Color){ 20, 20, 25, 255 }); // Темный фон

        if (state == PLAYING || state == UPGRADE || state == GAME_OVER) {
            // Радиус магнита (полупрозрачный)
            DrawCircleLines(player.pos.x, player.pos.y, player.magnetRadius, Fade(SKYBLUE, 0.2f));

            // Гемы
            for (int i = 0; i < MAX_GEMS; i++) {
                if (gems[i].active) {
                    // Используем ромбик (Poly) вместо круга для опыта
                    DrawPoly(gems[i].pos, 4, gems[i].radius * 1.5f, 0, GREEN);
                }
            }

            // Враги
            for (int i = 0; i < MAX_ENEMIES; i++) {
                if (enemies[i].active) {
                    DrawRectangleV((Vector2){enemies[i].pos.x - 10, enemies[i].pos.y - 10}, (Vector2){20, 20}, PURPLE);
                    DrawRectangleLines(enemies[i].pos.x - 10, enemies[i].pos.y - 10, 20, 20, PINK);
                }
            }

            // Пули
            for (int i = 0; i < MAX_BULLETS; i++) {
                if (bullets[i].active) {
                    DrawCircleV(bullets[i].pos, bullets[i].radius, YELLOW);
                }
            }

            // Игрок (Башня)
            DrawCircleV(player.pos, player.radius, WHITE);
            DrawCircleV(player.pos, player.radius * 0.8f, (Color){ 30, 30, 40, 255 });

            // UI: Полоска здоровья
            DrawRectangle(20, 20, 200, 20, RED);
            DrawRectangle(20, 20, (int)((player.health / (float)player.maxHealth) * 200), 20, GREEN);
            DrawRectangleLines(20, 20, 200, 20, WHITE);
            DrawText(TextFormat("HP: %d/%d", player.health, player.maxHealth), 25, 22, 16, WHITE);

            // UI: Полоска Опыта
            DrawRectangle(20, 50, 200, 10, DARKGRAY);
            DrawRectangle(20, 50, (int)((player.exp / (float)player.expToNextLevel) * 200), 10, SKYBLUE);
            DrawText(TextFormat("LVL: %d", player.level), 230, 46, 20, SKYBLUE);
        }

        if (state == UPGRADE) {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.7f));
            DrawText("LEVEL UP!", screenWidth/2 - MeasureText("LEVEL UP!", 40)/2, 200, 40, GOLD);
            
            // Временный UI для выбора
            DrawRectangle(screenWidth/2 - 150, 300, 300, 100, LIGHTGRAY);
            DrawText("Press SPACE to upgrade", screenWidth/2 - MeasureText("Press SPACE to upgrade", 20)/2, 320, 20, BLACK);
            DrawText("Fire Rate UP!", screenWidth/2 - MeasureText("Fire Rate UP!", 20)/2, 350, 20, DARKBLUE);
        }
        else if (state == GAME_OVER) {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(MAROON, 0.5f));
            DrawText("GAME OVER", screenWidth/2 - MeasureText("GAME OVER", 60)/2, screenHeight/2 - 30, 60, WHITE);
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
