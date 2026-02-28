#include "gems.h"
#include "upgrades.h"

void InitGems(Game *game) {
    Gem *gems = game->gems;
    for (int i = 0; i < MAX_GEMS; i++) 
		gems[i].active = false;
}

void SpawnGem(Game *game, Vector2 pos, int value) {
    Gem *gems = game->gems;
    for (int i = 0; i < MAX_GEMS; i++) {
        if (!gems[i].active) {
            gems[i] = (Gem){pos, value, 4.0f, true};
            break;
        }
    }
}

void UpdateGems(Game *game, float dt) {
    Gem *gems = game->gems;
    Player *player = &game->player;
    for (int i = 0; i < MAX_GEMS; i++) {
        if (gems[i].active) {
            // Глобальный магнит
            Vector2 dir = Vector2Normalize(Vector2Subtract(player->pos, gems[i].pos));
            gems[i].pos = Vector2Add(gems[i].pos, Vector2Scale(dir, 350.0f * dt));

            // Сбор
            if (Vector2Distance(player->pos, gems[i].pos) <
                player->radius + 10.0f) {
                gems[i].active = false;

                player->exp += (int)(gems[i].value * player->xpMultiplier);

                // Play coin sound when collecting XP
                PlaySound(game->sfxCoin);

                // Проверка на Level Up
                if (player->exp >= player->expToNextLevel) {
                    player->level++;
                    player->exp -= player->expToNextLevel;
                    player->expToNextLevel = (int)(player->expToNextLevel * 1.5f);

                    // Play magic spell sound when leveling up
                    PlaySound(game->sfxMagicSpell);

                    RollUpgrades(game);
                    game->currentState = UPGRADE;
                }
            }
        }
    }
}

void DrawGems(Game *game) {
    Gem *gems = game->gems;
    for (int i = 0; i < MAX_GEMS; i++) {
        if (gems[i].active)
            DrawPoly(gems[i].pos, 4, gems[i].radius * 2.0f, 0, GREEN);
    }
}
