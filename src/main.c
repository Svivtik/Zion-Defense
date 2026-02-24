#include "raylib.h"
#include "raymath.h"
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>

#define MAX_ENEMIES 500
#define MAX_BULLETS 1000
#define MAX_GEMS 1000

// --- СОСТОЯНИЯ И ПЕРЕЧИСЛЕНИЯ ---
typedef enum GameState { PLAYING, UPGRADE, GAME_OVER } GameState;

typedef enum UpgradeType {
    UPG_FIRE_RATE,
    UPG_DAMAGE,
    UPG_HEAL,
    UPG_SHOTGUN,
    UPG_ORBITAL
} UpgradeType;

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
    Color color;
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
    
    // Базовое оружие
    float shootTimer;
    float shootCooldown;
    int baseDamage;
    
    // Дробовик (Доп. оружие)
    bool hasShotgun;
    float shotgunTimer;
    float shotgunCooldown;
    
    // Орбитальный клинок (Доп. оружие)
    bool hasOrbital;
    float orbitalAngle;
    float orbitalRadius;
    int orbitalDamage;

    // RPG статы
    int health;
    int maxHealth;
    int exp;
    int expToNextLevel;
    int level;
} Player;

// --- ГЛОБАЛЬНЫЕ ПЕРЕМЕННЫЕ ---
Enemy enemies[MAX_ENEMIES] = {0};
Bullet bullets[MAX_BULLETS] = {0};
Gem gems[MAX_GEMS] = {0};

UpgradeType currentChoices[3]; // Текущие 3 карточки на выбор

// --- ФУНКЦИИ ---
void SpawnEnemy(Vector2 pos, int health, float speed, int damage) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].active) {
            enemies[i] = (Enemy){pos, 12.0f, speed, health, damage, true};
            break;
        }
    }
}

void ShootBullet(Vector2 pos, Vector2 dir, int damage, Color color) {
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (!bullets[i].active) {
            bullets[i] = (Bullet){pos, dir, 600.0f, 5.0f, damage, color, true};
            break;
        }
    }
}

void SpawnGem(Vector2 pos, int value) {
    for (int i = 0; i < MAX_GEMS; i++) {
        if (!gems[i].active) {
            gems[i] = (Gem){pos, value, 4.0f, true};
            break;
        }
    }
}

void RollUpgrades() {
    // Выбираем 3 случайных апгрейда из 5 возможных
    for (int i = 0; i < 3; i++) {
        currentChoices[i] = (UpgradeType)GetRandomValue(0, 4);
    }
}

void ApplyUpgrade(Player *p, UpgradeType type) {
    switch(type) {
        case UPG_FIRE_RATE: p->shootCooldown *= 0.8f; break; // Ускоряем на 20%
        case UPG_DAMAGE:    p->baseDamage += 5; break;       // Добавляем урон
        case UPG_HEAL:      p->health = p->maxHealth; break; // Полное исцеление
        case UPG_SHOTGUN:   p->hasShotgun = true; break;     // Активируем дробовик
        case UPG_ORBITAL:   p->hasOrbital = true; break;     // Активируем орбиталь
    }
}

const char* GetUpgradeName(UpgradeType type) {
    switch(type) {
        case UPG_FIRE_RATE: return "+ Fire Rate";
        case UPG_DAMAGE:    return "+ Damage";
        case UPG_HEAL:      return "Full Heal";
        case UPG_SHOTGUN:   return "Unlock Shotgun";
        case UPG_ORBITAL:   return "Unlock Orbital";
        default:            return "Unknown";
    }
}

int main(void) {
    const int screenWidth = 800;
    const int screenHeight = 800;

    InitWindow(screenWidth, screenHeight, "Geometry Tower - Alpha 0.3");
    SetTargetFPS(60);

    GameState state = PLAYING;

    Player player = {
        .pos = { screenWidth / 2.0f, screenHeight / 2.0f },
        .radius = 20.0f,
        .shootCooldown = 0.4f,
        .shootTimer = 0.0f,
        .baseDamage = 10,
        
        .hasShotgun = false,
        .shotgunCooldown = 1.5f,
        .shotgunTimer = 0.0f,
        
        .hasOrbital = false,
        .orbitalAngle = 0.0f,
        .orbitalRadius = 80.0f,
        .orbitalDamage = 5,

        .maxHealth = 100,
        .health = 100,
        .exp = 0,
        .expToNextLevel = 30, // Снижено для быстрого теста
        .level = 1
    };

    float spawnTimer = 0.0f;
    float spawnRate = 1.0f;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // ==========================================
        // СОСТОЯНИЕ: ИГРА
        // ==========================================
        if (state == PLAYING) {
            
            // --- 1. СПАВНЕР ВРАГОВ ---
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
                
                SpawnEnemy(spawnPos, 20 + (player.level * 5), 80.0f + (player.level * 2), 10);
                spawnTimer = 0.0f;
                if (spawnRate > 0.15f) spawnRate -= 0.01f; 
            }

            // --- 2. ЛОГИКА ИГРОКА (Прицеливание и Стрельба) ---
            
            // Ищем ближайшего врага для авто-прицеливания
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

            // Определяем направление стрельбы (Мышь или Авто)
            Vector2 aimDir = {0};
            bool shouldShoot = false;

            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                // РУЧНОЕ УПРАВЛЕНИЕ
                aimDir = Vector2Normalize(Vector2Subtract(GetMousePosition(), player.pos));
                shouldShoot = true;
            } else if (targetIndex != -1) {
                // АВТО-ПРИЦЕЛИВАНИЕ
                aimDir = Vector2Normalize(Vector2Subtract(enemies[targetIndex].pos, player.pos));
                shouldShoot = true;
            }

            // Стрельба базовым оружием
            player.shootTimer += dt;
            if (shouldShoot && player.shootTimer >= player.shootCooldown) {
                ShootBullet(player.pos, aimDir, player.baseDamage, YELLOW);
                player.shootTimer = 0.0f;
            }

            // Стрельба дробовиком (Если разблокирован)
            if (player.hasShotgun) {
                player.shotgunTimer += dt;
                if (shouldShoot && player.shotgunTimer >= player.shotgunCooldown) {
                    // Создаем 3 пули с разбросом (используем Vector2Rotate из raymath.h)
                    ShootBullet(player.pos, aimDir, player.baseDamage * 2, ORANGE); // Центр
                    ShootBullet(player.pos, Vector2Rotate(aimDir, -0.3f), player.baseDamage * 2, ORANGE); // Влево
                    ShootBullet(player.pos, Vector2Rotate(aimDir, 0.3f), player.baseDamage * 2, ORANGE);  // Вправо
                    player.shotgunTimer = 0.0f;
                }
            }

            // Обновление Орбитального клинка (Если разблокирован)
            Vector2 orbitalPos = {0};
            if (player.hasOrbital) {
                player.orbitalAngle += 3.0f * dt; // Скорость вращения
                orbitalPos.x = player.pos.x + cosf(player.orbitalAngle) * player.orbitalRadius;
                orbitalPos.y = player.pos.y + sinf(player.orbitalAngle) * player.orbitalRadius;
            }

            // --- 3. ДВИЖЕНИЕ ОБЪЕКТОВ ---
            
            // Гемы (ГЛОБАЛЬНЫЙ МАГНИТ)
            for (int i = 0; i < MAX_GEMS; i++) {
                if (gems[i].active) {
                    // Всегда летят к игроку
                    Vector2 dir = Vector2Normalize(Vector2Subtract(player.pos, gems[i].pos));
                    gems[i].pos = Vector2Add(gems[i].pos, Vector2Scale(dir, 350.0f * dt)); // Скорость магнита
                    
                    // Сбор гема
                    if (Vector2Distance(player.pos, gems[i].pos) < player.radius + 10.0f) {
                        player.exp += gems[i].value;
                        gems[i].active = false;
                        
                        // Level Up!
                        if (player.exp >= player.expToNextLevel) {
                            player.level++;
                            player.exp -= player.expToNextLevel;
                            player.expToNextLevel = (int)(player.expToNextLevel * 1.5f);
                            RollUpgrades(); // Генерируем 3 карточки
                            state = UPGRADE; // Ставим на паузу
                        }
                    }
                }
            }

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

            // Враги (Движение и столкновение с игроком/орбиталью)
            for (int i = 0; i < MAX_ENEMIES; i++) {
                if (enemies[i].active) {
                    Vector2 dir = Vector2Normalize(Vector2Subtract(player.pos, enemies[i].pos));
                    enemies[i].pos = Vector2Add(enemies[i].pos, Vector2Scale(dir, enemies[i].speed * dt));

                    // Столкновение с Башней
                    if (CheckCollisionCircles(enemies[i].pos, enemies[i].radius, player.pos, player.radius)) {
                        player.health -= enemies[i].damage;
                        enemies[i].active = false; 
                        if (player.health <= 0) state = GAME_OVER;
                    }

                    // Столкновение с Орбитальным клинком
                    if (player.hasOrbital) {
                        if (CheckCollisionCircles(enemies[i].pos, enemies[i].radius, orbitalPos, 15.0f)) {
                            enemies[i].health -= player.orbitalDamage; // Постепенный урон
                            if (enemies[i].health <= 0) {
                                enemies[i].active = false;
                                SpawnGem(enemies[i].pos, 15);
                            }
                        }
                    }
                }
            }

            // Коллизии Пуль и Врагов
            for (int b = 0; b < MAX_BULLETS; b++) {
                if (!bullets[b].active) continue;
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
        
        // ==========================================
        // ОТРИСОВКА
        // ==========================================
        BeginDrawing();
        ClearBackground((Color){ 15, 15, 20, 255 });

        if (state == PLAYING || state == UPGRADE || state == GAME_OVER) {
            
            // Рисуем Гемы
            for (int i = 0; i < MAX_GEMS; i++) {
                if (gems[i].active) DrawPoly(gems[i].pos, 4, gems[i].radius * 2.0f, 0, GREEN);
            }

            // Рисуем Врагов
            for (int i = 0; i < MAX_ENEMIES; i++) {
                if (enemies[i].active) {
                    DrawRectangleV((Vector2){enemies[i].pos.x - 10, enemies[i].pos.y - 10}, (Vector2){20, 20}, PURPLE);
                    DrawRectangleLines(enemies[i].pos.x - 10, enemies[i].pos.y - 10, 20, 20, PINK);
                }
            }

            // Рисуем Пули
            for (int i = 0; i < MAX_BULLETS; i++) {
                if (bullets[i].active) DrawCircleV(bullets[i].pos, bullets[i].radius, bullets[i].color);
            }

            // Рисуем Орбитальный клинок
            if (player.hasOrbital) {
                Vector2 orbitalPos = {
                    player.pos.x + cosf(player.orbitalAngle) * player.orbitalRadius,
                    player.pos.y + sinf(player.orbitalAngle) * player.orbitalRadius
                };
                DrawCircleV(orbitalPos, 15.0f, SKYBLUE);
                DrawCircleLines(player.pos.x, player.pos.y, player.orbitalRadius, Fade(SKYBLUE, 0.3f)); // Орбита
            }

            // Рисуем Игрока (Башню)
            DrawCircleV(player.pos, player.radius, WHITE);
            DrawCircleV(player.pos, player.radius * 0.8f, DARKGRAY);
            
            // Индикатор ручного прицеливания
            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                DrawLineEx(player.pos, GetMousePosition(), 2.0f, Fade(RED, 0.5f));
            }

            // UI: Полоска здоровья
            DrawRectangle(20, 20, 200, 20, RED);
            DrawRectangle(20, 20, (int)((player.health / (float)player.maxHealth) * 200), 20, LIME);
            DrawText(TextFormat("HP: %d/%d", player.health, player.maxHealth), 25, 22, 16, WHITE);

            // UI: Полоска Опыта
            DrawRectangle(20, 50, 200, 10, DARKGRAY);
            DrawRectangle(20, 50, (int)((player.exp / (float)player.expToNextLevel) * 200), 10, SKYBLUE);
            DrawText(TextFormat("LVL: %d", player.level), 230, 46, 20, SKYBLUE);
        }

        // --- МЕНЮ АПГРЕЙДОВ ---
        if (state == UPGRADE) {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.8f));
            DrawText("LEVEL UP!", screenWidth/2 - MeasureText("LEVEL UP!", 40)/2, 150, 40, GOLD);
            
            // Рисуем 3 карточки
            int cardWidth = 200;
            int cardHeight = 300;
            int spacing = 30;
            int startX = (screenWidth - (3 * cardWidth + 2 * spacing)) / 2;
            int startY = 250;

            for (int i = 0; i < 3; i++) {
                Rectangle cardRec = { startX + i * (cardWidth + spacing), startY, cardWidth, cardHeight };
                
                // Проверка наведения мыши
                bool isHovered = CheckCollisionPointRec(GetMousePosition(), cardRec);
                Color cardColor = isHovered ? LIGHTGRAY : GRAY;
                
                DrawRectangleRec(cardRec, cardColor);
                DrawRectangleLinesEx(cardRec, 4, isHovered ? WHITE : DARKGRAY);
                
                // Текст на карточке
                const char* upgName = GetUpgradeName(currentChoices[i]);
                DrawText(upgName, cardRec.x + cardWidth/2 - MeasureText(upgName, 20)/2, cardRec.y + cardHeight/2, 20, BLACK);

                // Если кликнули по карточке
                if (isHovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    ApplyUpgrade(&player, currentChoices[i]);
                    state = PLAYING; // Возвращаемся в игру
                }
            }
            DrawText("Choose your upgrade!", screenWidth/2 - MeasureText("Choose your upgrade!", 20)/2, 600, 20, LIGHTGRAY);
        }
        else if (state == GAME_OVER) {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(MAROON, 0.7f));
            DrawText("GAME OVER", screenWidth/2 - MeasureText("GAME OVER", 60)/2, screenHeight/2 - 30, 60, WHITE);
            DrawText("Press R to Restart (Not implemented yet)", screenWidth/2 - 180, screenHeight/2 + 50, 20, LIGHTGRAY);
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
