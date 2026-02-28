#include "gems.h"
#include "boss.h"
#include "enemies.h"
#include "raymath.h"
#include <math.h>

static const Vector2 CENTER = {1280 / 2.0f, 720 / 2.0f};

void InitBoss(Boss *boss, BossType type) {
    boss->active = true;
    boss->isBossPhase = true;
    boss->type = type;

    if (boss->faceTex.id != 0) {
        UnloadTexture(boss->faceTex);
    }

    boss->angle = 0.0f;
    boss->shootTimer = 0.0f;
    boss->minionSpawnTimer = 0.0f;
    boss->timeSinceSpawn = 0.0f;
    boss->collisionDamageTimer = 0.0f;
    boss->pos = (Vector2){-100.f, -100.0f};
    boss->pathState = BOSS_SPAWNING;

    if (type == BOSS_OMEGA) {
        boss->name = "OMEGA";
        boss->maxHealth = 3000;
        boss->radius = 60.0f;
        boss->pathRadius = 250.0f;
        boss->color = (Color){200, 40, 40, 255};
        boss->faceTex = LoadTexture("resource/img/face1.png");
        boss->sides = 6;
    } else if (type == BOSS_BETA) {
        boss->name = "BETA";
        boss->maxHealth = 4500;
        boss->radius = 65.0f;
        boss->pathRadius = 250.0f;
        boss->color = (Color){40, 200, 40, 255};
        boss->faceTex = LoadTexture("resource/img/face2.png");
        boss->sides = 8;
    } else if (type == BOSS_ALPHA) {
        boss->name = "ALPHA";
        boss->maxHealth = 6000;
        boss->radius = 70.0f;
        boss->pathRadius = 150.0f;
        boss->color = (Color){255, 230, 40, 255};
        boss->faceTex = LoadTexture("resource/img/face3.png");
        boss->sides = 20;
    }

    boss->health = boss->maxHealth;
    boss->targetPos = (Vector2){CENTER.x - boss->pathRadius, CENTER.y - boss->pathRadius};

    for (int i = 0; i < MAX_BOSS_BULLETS; i++) {
        boss->bullets[i].active = false;
    }
}

static void ChooseNextTarget(Boss *boss) {
    int nextPath = GetRandomValue(1, 10);
    float randAngle = (float)GetRandomValue(0, 360) * DEG2RAD;

    if (nextPath <= 4) {
        boss->targetPos = (Vector2){CENTER.x + cosf(randAngle) * boss->pathRadius, CENTER.y + sinf(randAngle) * boss->pathRadius};
        boss->pathState = BOSS_CIRCLE;
    } else if (nextPath <= 8) {
        float singX = GetRandomValue(0, 1) ? 1.0f : -1.0f;
        float singY = GetRandomValue(0, 1) ? 1.0f : -1.0f;
        boss->targetPos = (Vector2){CENTER.x + singX * boss->pathRadius, CENTER.y + singY * boss->pathRadius};
        boss->pathState = BOSS_SQUARE;
    } else if (nextPath == 9){
        boss->targetPos = (Vector2){CENTER.x - cosf(randAngle) * boss->pathRadius, CENTER.y - sinf(randAngle) * boss->pathRadius};
        boss->pathState = BOSS_DIAMETER;
    } else {
        float singX = (boss->pos.x > CENTER.x) ? -1.0f : 1.0f;
        float singY = (boss->pos.y > CENTER.y) ? -1.0f : 1.0f;
        boss->targetPos = (Vector2){CENTER.x + singX * boss->pathRadius, CENTER.y + singY * boss->pathRadius};
        boss->pathState = BOSS_DIAGONAL;
    }
}

bool UpdateBoss(Game *game, Boss *boss, Player *player, float dt) {
    if (!boss->active) {
        return false;
    }

    boss->timeSinceSpawn += dt;
    //Angry
    bool isEnraged = (boss->health < boss->maxHealth / 2);
    float rotationSpeed = 90.0f;

    if (boss->type == BOSS_OMEGA) {
        boss->color = isEnraged ? (Color){150, 0, 200, 255} : (Color){200, 40, 40, 255};
        rotationSpeed = isEnraged ? 180.0f : 90.0f;
    } 
    else if (boss->type == BOSS_BETA) {
        // Зелений -> Неоновий блакитний
        boss->color = isEnraged ? (Color){0, 255, 255, 255} : (Color){40, 200, 40, 255};
        rotationSpeed = isEnraged ? -200.0f : 120.0f; 
    } 
    else if (boss->type == BOSS_ALPHA) {
        // Жовтий -> Світло-синій
        boss->color = isEnraged ? (Color){100, 200, 255, 255} : (Color){255, 230, 40, 255};
        rotationSpeed = isEnraged ? 400.0f : 200.0f; 
    }

    boss->angle += rotationSpeed * dt;

    float speed = (boss->pathState == BOSS_SPAWNING) ? 200.0f : 120.0f;
    Vector2 dir = Vector2Normalize(Vector2Subtract(boss->targetPos, boss->pos));
    boss->pos = Vector2Add(boss->pos, Vector2Scale(dir, speed *dt));

    if (Vector2Distance(boss->pos, boss->targetPos) < 5.0f) {
        ChooseNextTarget(boss);
    }

    if (boss->collisionDamageTimer > 0.0f) {
        boss->collisionDamageTimer -= dt;
    }
    if (CheckCollisionCircles(boss->pos, boss->radius, player->pos, player->radius)) {
        if (boss->collisionDamageTimer <= 0.0f) {
            player->health -= 15;
            boss->collisionDamageTimer = 4.0f;
            player->screenShakeTimer = 0.3f; // Коротке трясіння при ударі
            if (player->health <= 0) {
                game->currentState = GAME_OVER;
            }
        }
    }

    float distToPlayer = Vector2Distance(boss->pos, player->pos);
    if (boss->pathState != BOSS_SPAWNING && distToPlayer <= player->manualRange) {
        boss->shootTimer += dt;
        if (boss->shootTimer >= 1.5f) {
            boss->shootTimer = 0.0f;

            for (int i = 0; i < MAX_BOSS_BULLETS; i++) {
                if (!boss->bullets[i].active) {
                    boss->bullets[i].pos = boss->pos;
                    boss->bullets[i].dir = Vector2Normalize(Vector2Subtract(player->pos, boss->pos));
                    boss->bullets[i].speed = 250.0f;
                    boss->bullets[i].radius = 6.0f;
                    boss->bullets[i].damage = 15;
                    boss->bullets[i].active = true;
                    break;
                }
            }
        }
    }

    if (boss->pathState != BOSS_SPAWNING) {
        boss->minionSpawnTimer += dt;
        if (boss->minionSpawnTimer >= 3.0f) {
            boss->minionSpawnTimer = 0.0f;
            SpawnEnemy((Vector2){boss->pos.x + 80, boss->pos.y}, ENEMY_Square_2class, game);
            SpawnEnemy((Vector2){boss->pos.x - 80, boss->pos.y}, ENEMY_Circle_2class, game);
        }
    }

    for (int i = 0; i < MAX_BOSS_BULLETS; i++) {
        if (!boss->bullets[i].active) {
            continue;
        }

        boss->bullets[i].pos = Vector2Add(boss->bullets[i].pos, Vector2Scale(boss->bullets[i].dir, boss->bullets[i].speed * dt));

        if (boss->bullets[i].pos.x < -50 || boss->bullets[i].pos.x > 1330 || boss->bullets[i].pos.y < -50 || boss->bullets[i].pos.y > 770) {
            boss->bullets[i].active = false;
            continue;
        }

        if (CheckCollisionCircles(boss->bullets[i].pos, boss->bullets[i].radius, player->pos, player->radius)) {
            player->health -= boss->bullets[i].damage;
            boss->bullets[i].active = false;
            if (player->health <= 0) {
                game->currentState = GAME_OVER;
            }
        }
    }

    if (boss->health <= 0) {
        boss->active = false;
        boss->isBossPhase = false;

        for (int i = 0; i < 40; i++) {
            Vector2 gemPos = {
                boss->pos.x + GetRandomValue(-60, 60),
                boss->pos.y + GetRandomValue(-60, 60)
            };
            SpawnGem(game, gemPos, 20);
        }
        return true;
    }
    return false;
}

void DrawBoss(Boss *boss) {
    if (!boss->active) {
        return;
    }

    bool isEnraged = (boss->health < boss->maxHealth / 2);
    float pulse = 0.0f;

    if (boss->type == BOSS_OMEGA) {
        // СТАНДАРТНИЙ ОМЕГА
        float pulseSpeed = isEnraged ? 15.0f : 5.0f;
        pulse = 5.0f * sinf(boss->timeSinceSpawn * pulseSpeed);
        Color outlineColor = isEnraged ? MAGENTA : ORANGE;

        DrawPoly(boss->pos, boss->sides, boss->radius + pulse, boss->angle, boss->color);
        DrawPolyLinesEx(boss->pos, boss->sides, boss->radius + pulse + 8.0f, boss->angle, 6.0f, Fade(outlineColor, 0.3f));
        DrawPolyLinesEx(boss->pos, boss->sides, boss->radius + pulse + 3.0f, boss->angle, 3.0f, Fade(outlineColor, 0.7f));
        DrawPolyLinesEx(boss->pos, boss->sides, boss->radius + pulse, boss->angle, 2.0f, WHITE);
        DrawPolyLinesEx(boss->pos, boss->sides, boss->radius * 0.7f, -boss->angle * 1.5f, 2.0f, Fade(WHITE, 0.5f));
    } 
    else if (boss->type == BOSS_BETA) {
        // БЕТА
        float pulseSpeed = isEnraged ? 20.0f : 2.0f;
        pulse = 8.0f * sinf(boss->timeSinceSpawn * pulseSpeed);
        Color outlineColor = isEnraged ? WHITE : LIME;

        DrawPoly(boss->pos, 8, boss->radius + pulse, boss->angle, boss->color);
        DrawPoly(boss->pos, 8, boss->radius + pulse, boss->angle + 22.5f, Fade(BLACK, 0.4f)); 
        DrawPolyLinesEx(boss->pos, 8, boss->radius + pulse + 5.0f, boss->angle, 4.0f, outlineColor);
        DrawPolyLinesEx(boss->pos, 8, boss->radius + pulse + 15.0f, -boss->angle * 1.5f, 3.0f, Fade(outlineColor, 0.6f)); 
    }
    else if (boss->type == BOSS_ALPHA) {
        // АЛЬФА
        float pulseSpeed = isEnraged ? 25.0f : 0.0f;
        pulse = isEnraged ? (10.0f * sinf(boss->timeSinceSpawn * pulseSpeed)) : 0.0f;
        Color outlineColor = isEnraged ? BLUE : GOLD;

        for(int i = 0; i < 5; i++) {
            float rot = boss->angle + (i * 18.0f); // Зсув кожного квадрата на 18 градусів
            DrawPoly(boss->pos, 4, boss->radius + pulse, rot, boss->color);
            DrawPolyLinesEx(boss->pos, 4, boss->radius + pulse, rot, 3.0f, outlineColor);
        }
        
        // Внутрішнє ядро зірки
        DrawCircleV(boss->pos, boss->radius * 0.5f, Fade(WHITE, 0.8f));
    }
    
    if (boss->faceTex.id != 0) {
        Rectangle sourceRec = {0, 0, (float)boss->faceTex.width, (float)boss->faceTex.height};
        Rectangle destRec = {boss->pos.x, boss->pos.y, boss->radius * 1.5f, boss->radius * 1.5f};
        Vector2 origin = {destRec.width / 2.0f, destRec.height / 2.0f};
        DrawTexturePro(boss->faceTex, sourceRec, destRec, origin, 0.0f, WHITE);
    }

    for (int i = 0; i < MAX_BOSS_BULLETS; i++) {
        if (boss->bullets[i].active) {
            DrawCircleV(boss->bullets[i].pos, boss->bullets[i].radius, ORANGE);
        }
    }
}

void DrawBossUI(Boss *boss, int screenWidth) {
    if (!boss->active) {
        return;
    }

    int barWidth = 400;
    int barHeight = 25;
    int posX = (screenWidth - barWidth) / 2;
    int posY = 80;

    DrawRectangle(posX, posY, barWidth, barHeight, DARKGRAY);
    float hpPercent = (float)boss->health / boss->maxHealth;
    DrawRectangle(posX, posY, (int)(barWidth * hpPercent), barHeight, boss->color);
    DrawRectangleLines(posX, posY, barWidth, barHeight, BLACK);

    const char* bossName = boss->name;
    int textWidth = MeasureText(bossName, 20);
    DrawText(bossName, posX + (barWidth - textWidth) / 2, posY + barHeight + 5, 20, boss->color);
}
