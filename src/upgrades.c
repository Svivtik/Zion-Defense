#include <math.h>
#include "database.h"
#include "upgrades.h"

void InitUpgrades(Game *game) {
    game->upgrades[0] = (UpgradeDef) {
		UP_DMG, translate("Power_Core_name"), translate("Power_Core_desc"), {255, 100, 60, 255}};
    game->upgrades[1] = (UpgradeDef) {
        UP_FIRERATE, translate("Rapid_Charge_name"), translate("Rapid_Charge_desc"), {255, 210, 60, 255}};
    game->upgrades[2] = (UpgradeDef) {
        UP_RANGE_25, translate("Long_Reach_name"), translate("Long_Reach_desc"), {80, 200, 255, 255}};
    game->upgrades[3] = (UpgradeDef) {
        UP_RANGE_50, translate("Sniper_Scope_name"), translate("Sniper_Scope_desc"), {100, 180, 255, 255}};
    game->upgrades[4] = (UpgradeDef) {
		UP_BULLETSPD, translate("Velocity_Amp_name"), translate("Velocity_Amp_desc"), {140, 255, 140, 255}};
    game->upgrades[5] = (UpgradeDef) {
        UP_MAXHP, translate("Reinforced_Hull_name"), translate("Reinforced_Hull_desc"), {80, 180, 80, 255}};
    game->upgrades[6] = (UpgradeDef) {
        UP_HEAL, translate("Emergency_Repair_name"), translate("Emergency_Repair_desc"), {60, 220, 120, 255}};
    game->upgrades[7] = (UpgradeDef) {
		UP_PIERCE, translate("Drill_Shot_name"), translate("Drill_Shot_desc"), {255, 120, 255, 255}};
    game->upgrades[8] = (UpgradeDef) {
		UP_DOUBLESHOT, translate("Double_Barrel_name"), translate("Double_Barrel_desc"), {200, 100, 255, 255}};
    game->upgrades[9] = (UpgradeDef) {
        UP_SLOW, translate("Cryo_Round_name"), translate("Cryo_Round_desc"), {100, 200, 255, 255}};
    game->upgrades[10] = (UpgradeDef) {
		UP_REGEN, translate("Bio_Reactor_name"), translate("Bio_Reactor_desc"), {80, 255, 160, 255}};
    game->upgrades[11] = (UpgradeDef) {
		UP_TRIPLESHOT, translate("Triple_Barrel_name"), translate("Triple_Barrel_desc"), {255, 200, 80, 255}};
    game->upgrades[12] = (UpgradeDef){
        UP_XPBOOST, translate("Data_Absorb_name"), translate("Data_Absorb_desc"), {200, 200, 60, 255}};
}

int GetAvailableUpgradesCount(Game *game) {
    Player *p = &game->player;
    UpgradeDef *UPGRADES = game->upgrades;
    int count = 0;
    for (int i = 0; i < UPGRADE_POOL; i++) {
        if (p->hasUpgrade[UPGRADES[i].id]) 
			continue;
        if (UPGRADES[i].id == UP_RANGE_25 && p->hasRange25) 
			continue;
        if (UPGRADES[i].id == UP_RANGE_50 && (!p->hasRange25 || p->hasRange50))
            continue;
        if (UPGRADES[i].id == UP_TRIPLESHOT && !p->hasDoubleShot) 
			continue;
        if (UPGRADES[i].id == UP_DOUBLESHOT && p->hasTripleShot) 
			continue;
        count++;
    }
    return count;
}

void RollUpgrades(Game *game) {
    Player *p = &game->player;
    UpgradeDef *UPGRADES = game->upgrades;
    UpgradeID *currentCards = game->currentCards;
    int pool[UPGRADE_POOL];
    int poolSize = 0;

    for (int i = 0; i < UPGRADE_POOL; i++) {
        if (p->hasUpgrade[UPGRADES[i].id])
			continue;
        if (UPGRADES[i].id == UP_RANGE_25 && p->hasRange25)
			continue;
        if (UPGRADES[i].id == UP_RANGE_50 && (!p->hasRange25 || p->hasRange50))
            continue;
        if (UPGRADES[i].id == UP_TRIPLESHOT && !p->hasDoubleShot)
			continue;
        if (UPGRADES[i].id == UP_DOUBLESHOT && p->hasTripleShot)
			continue;
        pool[poolSize++] = i;
    }

    for (int i = poolSize - 1; i > 0; i--) {
        int j = GetRandomValue(0, i);
        int tmp = pool[i];
        pool[i] = pool[j];
        pool[j] = tmp;
    }

    if (poolSize == 0) {
        currentCards[0] = UP_HEAL;
        for (int i = 1; i < UPGRADE_SLOTS; i++) {
            currentCards[i] = (UpgradeID)-1;
        }
    } else {
        for (int i = 0; i < UPGRADE_SLOTS; i++) {
            if (i < poolSize)
                currentCards[i] = pool[i];
            else
                currentCards[i] = (UpgradeID) - 1;
        }
    }
}

void ApplyUpgrade(Game *game, UpgradeID id) {
    Player *p = &game->player;
    p->hasUpgrade[id] = true;
    p->upgradesCollected++;
    switch (id) {
        case UP_DMG:
            p->baseDamage += (int)((float)p->initialDamage * 0.30f);
            break;
        case UP_FIRERATE:
            p->shootCooldown *= 0.77f;  // Зменшення тривалості = прискорення
            break;
        case UP_RANGE_25:
            p->autoRange = p->baseAutoRange * 1.25f;
            p->manualRange = p->baseManualRange * 1.25f;
            p->hasRange25 = true;
            break;
        case UP_RANGE_50:
            p->autoRange = p->baseAutoRange * 1.50f;
            p->manualRange = p->baseManualRange * 1.50f;
            p->hasRange50 = true;
            break;
        case UP_BULLETSPD:
            // Це параметр системи куль, впливу на player напряму не має
            break;

        case UP_MAXHP:
            p->maxHealth += 80;
            p->health += 40;
            if (p->health > p->maxHealth) p->health = p->maxHealth;
            break;

        case UP_HEAL:
            p->health += 60;
            if (p->health > p->maxHealth) p->health = p->maxHealth;
            break;

        case UP_PIERCE:
            p->hasPierce = true;
            break;
        case UP_DOUBLESHOT:
            p->hasDoubleShot = true;
            p->baseDamage = (int)(p->baseDamage * 0.8f);
            break;
        case UP_SLOW:
            p->hasSlow = true;
            break;
        case UP_REGEN:
            p->hpRegen += 3.0f;
            break;
        case UP_TRIPLESHOT:
            p->hasTripleShot = true;
            p->hasDoubleShot = false;
            p->hasUpgrade[UP_DOUBLESHOT] = false;
            p->upgradesCollected--;
            // Оскільки dmg було помножено на 0.8 для DOUBLESHOT, ми ділимо на
            // 0.8 та множимо на 0.7, щоб отримати -30% від базового значення
            p->baseDamage = (int)((p->baseDamage / 0.8f) * 0.7f);
            break;
        case UP_XPBOOST:
            p->xpMultiplier = 2.0f;
            p->xpBoostTimer = 60.0f;
            break;
    }
}

void UpdateUpgradesMenu(Game *game) {
    UpgradeID *currentCards = game->currentCards;

    // use virtual resolution for UI placement
    int screenW = VIRTUAL_WIDTH;
    int screenH = VIRTUAL_HEIGHT;

    int cardW = 260;
    int cardH = 320;
    int spacing = 24;

    int validCards = 0;
    for (int i = 0; i < UPGRADE_SLOTS; i++) {
        if ((int)currentCards[i] != -1) validCards++;
    }

    int totalW = validCards * cardW + (validCards - 1) * spacing;
    int startX = screenW / 2 - totalW / 2;
    int startY = screenH / 2 - cardH / 2;

    Vector2 mouse = GetVirtualMousePos();

    int drawn = 0;
    for (int i = 0; i < UPGRADE_SLOTS; i++) {
        if ((int)currentCards[i] == -1)
			continue;

        Rectangle cardRec = {startX + drawn * (cardW + spacing), startY, cardW,
                             cardH};

        if (CheckCollisionPointRec(mouse, cardRec) &&
            IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            ApplyUpgrade(game, currentCards[i]);
            game->currentState = PLAYING;
        }
        drawn++;
    }
}

void DrawUpgradesMenu(Game *game, int screenW, int screenH) {
    UpgradeDef *UPGRADES = game->upgrades;
    UpgradeID *currentCards = game->currentCards;

    DrawRectangle(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, Fade(BLACK, 0.75f));

    Vector2 lvlSize = MeasureTextEx(game->font, translate("Level_UP"), 48, 1);
    DrawTextEx(game->font, translate("Level_UP"), (Vector2) {screenW / 2 - lvlSize.x / 2, 150}, 48,
           1, GOLD);

    int cardW = 260;
    int cardH = 320;
    int spacing = 24;

    int validCards = 0;
    for (int i = 0; i < UPGRADE_SLOTS; i++) {
        if ((int)currentCards[i] != -1) validCards++;
    }

    int totalW = validCards * cardW + (validCards - 1) * spacing;
    int startX = screenW / 2 - totalW / 2;
    int startY = screenH / 2 - cardH / 2;

    Vector2 mouse = GetVirtualMousePos();

    int drawn = 0;
    for (int i = 0; i < UPGRADE_SLOTS; i++) {
        if ((int)currentCards[i] == -1)
			continue;

        UpgradeID id = currentCards[i];
        const UpgradeDef *u = &UPGRADES[id];

        Rectangle cardRec = {startX + drawn * (cardW + spacing), startY, cardW, cardH};
        bool hovered = CheckCollisionPointRec(mouse, cardRec);
        DrawRectangleRec(cardRec, hovered ? (Color){40, 45, 70, 255}
                                          : (Color){22, 25, 42, 255});

        DrawRectangleLinesEx(cardRec, 3.f, hovered ? u->col : DARKGRAY);
        Vector2 nameSize = MeasureTextEx(game->font, u->name, 32, 1);
        DrawTextEx(game->font, u->name, 
                  (Vector2) {cardRec.x + cardW / 2 - nameSize.x / 2, cardRec.y + 140},
                  32, 1, u->col);
    
        Vector2 descSize = MeasureTextEx(game->font, u->desc, 20, 1);
        DrawTextEx(game->font, u->desc, 
                  (Vector2) {cardRec.x + cardW / 2 - descSize.x/ 2, cardRec.y + 180},
                  20, 1, LIGHTGRAY);
        drawn++;
    }
}
