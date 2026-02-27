#include "bullets.h"
#include "gems.h"

void InitBullets(void) {
  for (int i = 0; i < MAX_BULLETS; i++)
    bullets[i].active = false;
}

void ShootBullet(Player *p, Vector2 pos, Vector2 dir, float maxDist, int damage,
                 Color color) {
  for (int i = 0; i < MAX_BULLETS; i++) {
    if (!bullets[i].active) {
      bullets[i] = (Bullet){
          pos,   dir,    600.0f,       5.0f,       damage,
          color, true,   p->hasPierce, p->hasSlow, p->hasPierce ? 3 : 1,
          pos,   maxDist};
      break;
    }
  }
}

void UpdateBulletsAndCollisions(int screenW, int screenH, float dt, Boss *boss) { 
  for (int b = 0; b < MAX_BULLETS; b++) {
    if (!bullets[b].active) continue;

    // Політ кулі гравця
    bullets[b].pos = Vector2Add(bullets[b].pos, Vector2Scale(bullets[b].dir, bullets[b].speed * dt));
    if (bullets[b].pos.x < 0 || bullets[b].pos.x > screenW || bullets[b].pos.y < 0 || bullets[b].pos.y > screenH) {
      bullets[b].active = false;
      continue;
    }

    if (Vector2Distance(bullets[b].startPos, bullets[b].pos) > bullets[b].maxDist) {
      bullets[b].active = false;
      continue;
    }

    bool bulletHit = false;

    // КОЛІЗІЯ З БОСОМ
    if (boss->active && boss->pathState != BOSS_SPAWNING) {
        if (CheckCollisionCircles(bullets[b].pos, bullets[b].radius, boss->pos, boss->radius)) {
            boss->health -= bullets[b].damage;
            bulletHit = true;
        }
    }

    // ЗБИТТЯ КУЛЬ БОСА 
    if (!bulletHit && boss->active) {
        for (int i = 0; i < MAX_BOSS_BULLETS; i++) {
            if (boss->bullets[i].active) {
                if (CheckCollisionCircles(bullets[b].pos, bullets[b].radius, boss->bullets[i].pos, boss->bullets[i].radius)) {
                    boss->bullets[i].active = false; // Знищуємо кулю боса
                    bulletHit = true;                // Знищуємо кулю гравця
                    break;
                }
            }
        }
    }

    // КОЛІЗІЇ З МІНЬЙОНАМИ
    if (!bulletHit) {
        for (int e = 0; e < MAX_ENEMIES; e++) {
          if (!enemies[e].active) continue;

          if (CheckCollisionCircles(bullets[b].pos, bullets[b].radius, enemies[e].pos, enemies[e].radius)) {
            enemies[e].health -= bullets[b].damage;

            if (bullets[b].slow) {
              enemies[e].speed = enemies[e].baseSpeed * 0.5f;
              enemies[e].slowTimer = 2.0f;
            }
            
            bulletHit = true;

            if (enemies[e].health <= 0) {
              enemies[e].active = false;
              SpawnGem(enemies[e].pos, 50);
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
            bullets[b].pos = Vector2Add(bullets[b].pos, Vector2Scale(bullets[b].dir, 20.0f));
        }
    }
  }
}

void DrawBullets(void) {
  for (int i = 0; i < MAX_BULLETS; i++) {
    if (bullets[i].active)
      DrawCircleV(bullets[i].pos, bullets[i].radius, bullets[i].color);
  }
}
