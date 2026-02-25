#include "enemies.h"
#include "gems.h"
#include <math.h>

void InitEnemies(Game *game) {
  Enemy *enemies = game->enemies;
  for (int i = 0; i < MAX_ENEMIES; i++)
    enemies[i].active = false;
}

void SpawnEnemy(Vector2 pos, int health, float speed, int damage, Game *game) {
  Enemy *enemies = game->enemies;
  for (int i = 0; i < MAX_ENEMIES; i++) {
    if (!enemies[i].active) {
      enemies[i] =
          (Enemy){pos, 12.0f, speed, speed, health, damage, true, 0.0f};
      break;
    }
  }
}

void UpdateEnemies(Game *game, float dt) {
  Enemy *enemies = game->enemies;
  Player *player = &game->player;
  for (int i = 0; i < MAX_ENEMIES; i++) {
    if (enemies[i].active) {
      // Движение к игроку
      Vector2 dir =
          Vector2Normalize(Vector2Subtract(player->pos, enemies[i].pos));
      enemies[i].pos =
          Vector2Add(enemies[i].pos, Vector2Scale(dir, enemies[i].speed * dt));

      // Урон по башне
      if (CheckCollisionCircles(enemies[i].pos, enemies[i].radius, player->pos,
                                player->radius)) {
        player->health -= enemies[i].damage;
        enemies[i].active = false;
        if (player->health <= 0)
          game->currentState = GAME_OVER;
      }
    }
  }
}

void DrawEnemies(Game *game) {
  Enemy *enemies = game->enemies;
  for (int i = 0; i < MAX_ENEMIES; i++) {
    if (enemies[i].active) {
      DrawRectangleV((Vector2){enemies[i].pos.x - 10, enemies[i].pos.y - 10},
                     (Vector2){20, 20}, PURPLE);
      DrawRectangleLines(enemies[i].pos.x - 10, enemies[i].pos.y - 10, 20, 20,
                         PINK);
    }
  }
}
