#include "enemies.h"
#include "gems.h"
#include <math.h>

void InitEnemies(Game *game) {
  Enemy *enemies = game->enemies;
    for (int i = 0; i < MAX_ENEMIES; i++) enemies[i].active = false;
}

void SpawnEnemy(Vector2 pos, EnemyType type, Game *game) {
  Enemy *enemies = game->enemies;

  for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].active) {

            enemies[i].pos = pos;
            enemies[i].type = type;
            enemies[i].active = true;
            enemies[i].radius = 12.0f;

            switch (type) {

                case ENEMY_Circle_1class:
                    enemies[i].health = 23;
                    enemies[i].speed  = 50.0f;
                    enemies[i].damage = 10;
                    enemies[i].isSpawning = false;
                    enemies[i].xpDrop = 15;
                    break;

                case ENEMY_Square_1class:
                    enemies[i].health = 43;
                    enemies[i].speed  = 45.0f;
                    enemies[i].damage = 15;
                    enemies[i].isSpawning = false;
                    enemies[i].xpDrop = 15;
                    break;

                case ENEMY_Circle_2class:
                    enemies[i].health = 50;
                    enemies[i].speed  = 70.0f;
                    enemies[i].damage = 18;
                    enemies[i].isSpawning = false;
                    enemies[i].xpDrop = 30;
                    break;

                case ENEMY_Square_2class:
                    enemies[i].health = 80;
                    enemies[i].speed  = 45.0f;
                    enemies[i].damage = 22;
                    enemies[i].radius = 16.0f;
                    enemies[i].isSpawning = false;
                    enemies[i].xpDrop = 30;
                    break;

                case ENEMY_Triangle:
                    enemies[i].health = 13;
                    enemies[i].speed  = 95.0f;
                    enemies[i].damage = 20;
                    enemies[i].isSpawning = true;
                    enemies[i].xpDrop = 20;
                    break;
            }

            enemies[i].baseSpeed = enemies[i].speed;
            enemies[i].slowTimer = 0.0f;
            enemies[i].spawnTimer = 0.0f;

            break;
        }
    }
}

void SpawnDeathEffect(Game *game, Vector2 pos, float radius, EnemyType type) {
    for (int i = 0; i < MAX_DEATH_EFFECTS; i++) {
        if (!game->deathEffects[i].active) {
            game->deathEffects[i].pos = pos;
            game->deathEffects[i].radius = radius;
            game->deathEffects[i].maxRadius = radius * 2.5f;
            game->deathEffects[i].life = 0.5f;
            game->deathEffects[i].type = type;
            game->deathEffects[i].active = true;
            break;
        }
    }
}

void UpdateEnemies(Game *game, float dt) {
  Enemy *enemies = game->enemies;
  Player *player = &game->player;    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].active) {

            // Обработка замедления
            if (enemies[i].slowTimer > 0.0f) {
                enemies[i].slowTimer -= dt;
                if (enemies[i].slowTimer <= 0.0f) {
                    enemies[i].speed = enemies[i].baseSpeed;
                }
            }

            // Движение к игроку
            if (enemies[i].type == ENEMY_Triangle) {

                if (enemies[i].isSpawning) {
                    enemies[i].spawnTimer += dt;

                    if (enemies[i].spawnTimer >= 1.0f) {
                        enemies[i].isSpawning = false;
                        enemies[i].speed = enemies[i].baseSpeed * 2.0f;
                    }
                }
                else {
                    Vector2 dir = Vector2Normalize(Vector2Subtract(player->pos, enemies[i].pos));
                    enemies[i].pos = Vector2Add(enemies[i].pos, Vector2Scale(dir, enemies[i].speed * dt));
                }
            } 
            else {
                Vector2 dir = Vector2Normalize(Vector2Subtract(player->pos, enemies[i].pos));
                enemies[i].pos = Vector2Add(enemies[i].pos, Vector2Scale(dir, enemies[i].speed * dt));
            }

            // Отталкивание между врагами
            for (int j = i + 1; j < MAX_ENEMIES; j++) {
                if (!enemies[j].active) continue;

                Vector2 diff = Vector2Subtract(enemies[i].pos, enemies[j].pos);
                float dist = Vector2Length(diff);
                float minDist = enemies[i].radius + enemies[j].radius;

                if (dist > 0 && dist < minDist) {

                    Vector2 pushDir = Vector2Normalize(diff);
                    float overlap = (minDist - dist) * 0.5f;

                    enemies[i].pos = Vector2Add(enemies[i].pos, Vector2Scale(pushDir, overlap));
                    enemies[j].pos = Vector2Subtract(enemies[j].pos, Vector2Scale(pushDir, overlap));
                }
            }

      // Урон по башне
      if (CheckCollisionCircles(enemies[i].pos, enemies[i].radius, player->pos,
                                player->radius)) {
        player->health -= enemies[i].damage;
        PlaySound(game->sfxTennisHit);  // Play tennis hit sound when taking damage
        enemies[i].active = false;
        if (player->health <= 0)
          game->currentState = GAME_OVER;
      }
    }
  }
}

void UpdateDeathEffects(Game *game, float dt) {
    for (int i = 0; i < MAX_DEATH_EFFECTS; i++) {
        if (!game->deathEffects[i].active) continue;

        game->deathEffects[i].life -= dt;
        if (game->deathEffects[i].type == ENEMY_Triangle) {
            game->deathEffects[i].radius += 30.0f * dt;    
        }
        
        if (game->deathEffects[i].life <= 0) {
            game->deathEffects[i].active = false;
        }
    }
}

void DrawEnemies(Game *game) {
  Enemy *enemies = game->enemies;

    float t = GetTime();

    for (int i = 0; i < MAX_ENEMIES; i++) {

        if (!enemies[i].active) continue;

        switch (enemies[i].type) {

            case ENEMY_Circle_1class:
                DrawCircleV(enemies[i].pos, enemies[i].radius, (Color){80, 160, 255, 255});
                break;

            case ENEMY_Square_1class:
                DrawRectangleV(
                    (Vector2){
                        enemies[i].pos.x - enemies[i].radius,
                        enemies[i].pos.y - enemies[i].radius
                    },
                    (Vector2){
                        enemies[i].radius * 2,
                        enemies[i].radius * 2
                    },
                    (Color){255, 150, 70, 255}
                );
                break;

            case ENEMY_Circle_2class: {
                float pulse = 3.0f + sinf(t * 4.0f) * 2.0f;

                DrawCircleLines(enemies[i].pos.x,
                                enemies[i].pos.y,
                                enemies[i].radius + pulse,
                                (Color){200, 0, 255, 120});

                DrawCircleLines(enemies[i].pos.x,
                                enemies[i].pos.y,
                                enemies[i].radius,
                                (Color){255, 0, 255, 255});
                break;
            }

            case ENEMY_Square_2class: {
                float pulse = 3.0f + sinf(t * 4.5f) * 2.0f;

                DrawRectangleLines(
                    enemies[i].pos.x - enemies[i].radius - pulse/2,
                    enemies[i].pos.y - enemies[i].radius - pulse/2,
                    enemies[i].radius * 2 + pulse,
                    enemies[i].radius * 2 + pulse,
                    (Color){255, 0, 200, 120}
                );

                DrawRectangleLines(
                    enemies[i].pos.x - enemies[i].radius,
                    enemies[i].pos.y - enemies[i].radius,
                    enemies[i].radius * 2,
                    enemies[i].radius * 2,
                    (Color){255, 0, 255, 255}
                );
                break;
            }

            case ENEMY_Triangle: {
                float blink = fabs(sinf(t * 6.0f));

                Color triColor = (Color){
                    255,
                    (unsigned char)(30 + blink * 60),
                    (unsigned char)(30 + blink * 60),
                    255
                };

                DrawTriangle(
                    (Vector2){ enemies[i].pos.x,
                               enemies[i].pos.y - enemies[i].radius * 1.6f },

                    (Vector2){ enemies[i].pos.x - enemies[i].radius,
                               enemies[i].pos.y + enemies[i].radius },

                    (Vector2){ enemies[i].pos.x + enemies[i].radius,
                               enemies[i].pos.y + enemies[i].radius },

                    triColor
                );

                break;
            }
        }
    }
}

void DrawDeathEffects(Game *game) {
    for (int i = 0; i < MAX_DEATH_EFFECTS; i++) {
        if (!game->deathEffects[i].active) continue;

        float t = 1.0f - (game->deathEffects[i].life / 0.8f);
        float r = Lerp(game->deathEffects[i].radius,
                       game->deathEffects[i].maxRadius, t);
        float alpha = 1.0f - t;

        Color c = Fade(WHITE, alpha * 0.7f);

        switch (game->deathEffects[i].type) {
            case ENEMY_Circle_1class:
            case ENEMY_Circle_2class:
                DrawCircleLines(
                    game->deathEffects[i].pos.x,
                    game->deathEffects[i].pos.y,
                    r, c
                );
                break;

            case ENEMY_Square_1class:
            case ENEMY_Square_2class:
                DrawRectangleLines(
                    game->deathEffects[i].pos.x - r,
                    game->deathEffects[i].pos.y - r,
                    r * 2, r * 2, c
                );
                break;

            case ENEMY_Triangle: {
                float r = game->deathEffects[i].radius;
                Vector2 p = game->deathEffects[i].pos;

                Vector2 v1 = { p.x,       p.y - r * 1.6f };
                Vector2 v2 = { p.x - r,   p.y + r };
                Vector2 v3 = { p.x + r,   p.y + r };

                DrawLineV(v1, v2, c);
                DrawLineV(v2, v3, c);
                DrawLineV(v3, v1, c);
                break;
            }
        }
    }
}

