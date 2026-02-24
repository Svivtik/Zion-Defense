#include "upgrades.h"
#include <stdlib.h>

UpgradeType currentChoices[3];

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

void RollUpgrades(void) {
    for (int i = 0; i < 3; i++) {
        currentChoices[i] = (UpgradeType)GetRandomValue(0, 4);
    }
}

void ApplyUpgrade(Player *p, UpgradeType type) {
    switch(type) {
        case UPG_FIRE_RATE: p->shootCooldown *= 0.8f; break;
        case UPG_DAMAGE:    p->baseDamage += 5; break;
        case UPG_HEAL:      p->health = p->maxHealth; break;
        case UPG_SHOTGUN:   p->hasShotgun = true; break;
        case UPG_ORBITAL:   p->hasOrbital = true; break;
    }
}

void UpdateUpgradesMenu(Player *player) {
    int screenW = GetScreenWidth();
    int cardWidth = 200, cardHeight = 300, spacing = 30;
    int startX = (screenW - (3 * cardWidth + 2 * spacing)) / 2;
    int startY = 250;

    for (int i = 0; i < 3; i++) {
        Rectangle cardRec = { startX + i * (cardWidth + spacing), startY, cardWidth, cardHeight };
        
        if (CheckCollisionPointRec(GetMousePosition(), cardRec) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            ApplyUpgrade(player, currentChoices[i]);
            currentState = PLAYING;
        }
    }
}

void DrawUpgradesMenu(int screenWidth, int screenHeight) {
    DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.8f));
    DrawText("LEVEL UP!", screenWidth/2 - MeasureText("LEVEL UP!", 40)/2, 150, 40, GOLD);
    
    int cardWidth = 200, cardHeight = 300, spacing = 30;
    int startX = (screenWidth - (3 * cardWidth + 2 * spacing)) / 2;
    int startY = 250;

    for (int i = 0; i < 3; i++) {
        Rectangle cardRec = { startX + i * (cardWidth + spacing), startY, cardWidth, cardHeight };
        bool isHovered = CheckCollisionPointRec(GetMousePosition(), cardRec);
        
        DrawRectangleRec(cardRec, isHovered ? LIGHTGRAY : GRAY);
        DrawRectangleLinesEx(cardRec, 4, isHovered ? WHITE : DARKGRAY);
        
        const char* upgName = GetUpgradeName(currentChoices[i]);
        DrawText(upgName, cardRec.x + cardWidth/2 - MeasureText(upgName, 20)/2, cardRec.y + cardHeight/2, 20, BLACK);
    }
    DrawText("Choose your upgrade!", screenWidth/2 - MeasureText("Choose your upgrade!", 20)/2, 600, 20, LIGHTGRAY);
}
