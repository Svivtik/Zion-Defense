#include "upgrades.h"
#include <math.h>

UpgradeID currentCards[UPGRADE_SLOTS];

const UpgradeDef UPGRADES[UPGRADE_POOL] = {
    {UP_DMG, "Power Core", "+30% Damage", {255, 100, 60, 255}},
    {UP_FIRERATE, "Rapid Charge", "+30% Fire Rate", {255, 210, 60, 255}},
    {UP_RANGE_25, "Long Reach", "+25% Range", {80, 200, 255, 255}},
    {UP_RANGE_50, "Sniper Scope", "+50% Range", {100, 180, 255, 255}},
    {UP_BULLETSPD, "Velocity Amp", "+35% Bullet Speed", {140, 255, 140, 255}},
    {UP_MAXHP, "Reinforced Hull", "+80 Max HP", {80, 180, 80, 255}},
    {UP_HEAL, "Emergency Repair", "Restore 60 HP", {60, 220, 120, 255}},
    {UP_PIERCE, "Drill Shot", "Bullets pierce", {255, 120, 255, 255}},
    {UP_DOUBLESHOT,
     "Double Barrel",
     "2 bullets (-20% dmg)",
     {200, 100, 255, 255}},
    {UP_SLOW, "Cryo Round", "Slow enemies", {100, 200, 255, 255}},
    {UP_REGEN, "Bio Reactor", "+3 HP/sec", {80, 255, 160, 255}},
    {UP_TRIPLESHOT,
     "Triple Barrel",
     "3 bullets (-30% dmg)",
     {255, 200, 80, 255}},
    {UP_XPBOOST, "Data Absorb", "2x XP (1 min)", {200, 200, 60, 255}},
};

int GetAvailableUpgradesCount(Player *p) {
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

void RollUpgrades(Player *p) {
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

  // Fisher-Yates shuffle
  for (int i = poolSize - 1; i > 0; i--) {
    int j = GetRandomValue(0, i);
    int tmp = pool[i];
    pool[i] = pool[j];
    pool[j] = tmp;
  }

  for (int i = 0; i < UPGRADE_SLOTS; i++) {
    if (i < poolSize)
      currentCards[i] = pool[i];
    else
      currentCards[i] = (UpgradeID)-1;
  }
}

void ApplyUpgrade(Player *p, UpgradeID id) {
  p->hasUpgrade[id] = true;
  p->upgradesCollected++;
  switch (id) {
  case UP_DMG:
    p->baseDamage += (int)((float)p->initialDamage * 0.30f);
    break;
  case UP_FIRERATE:
    p->shootCooldown *= 0.77f; // Зменшення тривалості = прискорення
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
    if (p->health > p->maxHealth)
      p->health = p->maxHealth;
    break;

  case UP_HEAL:
    p->health += 60;
    if (p->health > p->maxHealth)
      p->health = p->maxHealth;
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
    // Since dmg was multiplied by 0.8 for DOUBLESHOT, we divide by 0.8 and
    // multiply by 0.7 to reach -30% of base
    p->baseDamage = (int)((p->baseDamage / 0.8f) * 0.7f);
    break;
  case UP_XPBOOST:
    p->xpMultiplier = 2.0f;
    p->xpBoostTimer = 60.0f;
    break;
  }
}

void UpdateUpgradesMenu(Player *p, int *gameState) {
  int screenW = GetScreenWidth();
  int screenH = GetScreenHeight();

  int cardW = 260;
  int cardH = 320;
  int spacing = 24;

  int validCards = 0;
  for (int i = 0; i < UPGRADE_SLOTS; i++) {
    if ((int)currentCards[i] != -1)
      validCards++;
  }

  int totalW = validCards * cardW + (validCards - 1) * spacing;
  int startX = screenW / 2 - totalW / 2;
  int startY = screenH / 2 - cardH / 2;

  Vector2 mouse = GetMousePosition();

  int drawn = 0;
  for (int i = 0; i < UPGRADE_SLOTS; i++) {
    if ((int)currentCards[i] == -1)
      continue;

    Rectangle cardRec = {startX + drawn * (cardW + spacing), startY, cardW,
                         cardH};

    if (CheckCollisionPointRec(mouse, cardRec) &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      ApplyUpgrade(p, currentCards[i]);
      *gameState = PLAYING;
    }
    drawn++;
  }
}

void DrawUpgradesMenu(int screenW, int screenH) {
  DrawRectangle(0, 0, screenW, screenH, Fade(BLACK, 0.75f));

  DrawText("LEVEL UP!", screenW / 2 - MeasureText("LEVEL UP!", 40) / 2, 150, 40,
           GOLD);

  int cardW = 260;
  int cardH = 320;
  int spacing = 24;

  int validCards = 0;
  for (int i = 0; i < UPGRADE_SLOTS; i++) {
    if ((int)currentCards[i] != -1)
      validCards++;
  }

  int totalW = validCards * cardW + (validCards - 1) * spacing;
  int startX = screenW / 2 - totalW / 2;
  int startY = screenH / 2 - cardH / 2;

  Vector2 mouse = GetMousePosition();

  int drawn = 0;
  for (int i = 0; i < UPGRADE_SLOTS; i++) {
    if ((int)currentCards[i] == -1)
      continue;

    UpgradeID id = currentCards[i];
    const UpgradeDef *u = &UPGRADES[id];

    Rectangle cardRec = {startX + drawn * (cardW + spacing), startY, cardW,
                         cardH};

    bool hovered = CheckCollisionPointRec(mouse, cardRec);

    DrawRectangleRec(cardRec, hovered ? (Color){40, 45, 70, 255}
                                      : (Color){22, 25, 42, 255});

    DrawRectangleLinesEx(cardRec, 3.f, hovered ? u->col : DARKGRAY);

    DrawText(u->name, cardRec.x + cardW / 2 - MeasureText(u->name, 20) / 2,
             cardRec.y + 140, 20, u->col);

    DrawText(u->desc, cardRec.x + cardW / 2 - MeasureText(u->desc, 14) / 2,
             cardRec.y + 180, 14, LIGHTGRAY);
    drawn++;
  }
}
