#include "gems.h"
#include "upgrades.h"

void InitGems(void) {
    for (int i = 0; i < MAX_GEMS; i++) gems[i].active = false;
}

void SpawnGem(Vector2 pos, int value) {
    for (int i = 0; i < MAX_GEMS; i++) {
        if (!gems[i].active) {
            gems[i] = (Gem){pos, value, 4.0f, true};
            break;
        }
    }
}

void UpdateGems(Player *player, float dt) {
    for (int i = 0; i < MAX_GEMS; i++) {
        if (gems[i].active) {
            // Глобальный магнит
            Vector2 dir = Vector2Normalize(Vector2Subtract(player->pos, gems[i].pos));
            gems[i].pos = Vector2Add(gems[i].pos, Vector2Scale(dir, 350.0f * dt));
            
            // Сбор
            if (Vector2Distance(player->pos, gems[i].pos) < player->radius + 10.0f) {
                player->exp += gems[i].value;
                gems[i].active = false;
                
                // Проверка на Level Up
                if (player->exp >= player->expToNextLevel) {
                    player->level++;
                    player->exp -= player->expToNextLevel;
                    player->expToNextLevel = (int)(player->expToNextLevel * 1.5f);
                    RollUpgrades();
                    currentState = UPGRADE;
                }
            }
        }
    }
}

void DrawGems(void) {
    for (int i = 0; i < MAX_GEMS; i++) {
        if (gems[i].active) DrawPoly(gems[i].pos, 4, gems[i].radius * 2.0f, 0, GREEN);
    }
}
