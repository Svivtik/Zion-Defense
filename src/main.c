#include "bullets.h"
#include "database.h"
#include "enemies.h"
#include "game.h"
#include "gems.h"
#include "player.h"
#include "raylib.h"
#include "upgrades.h"
#include <stdio.h>

static int utf8_next(const unsigned char **s) {
  unsigned char c = **s;
  int cp;
  if (c < 0x80) { cp = c; (*s) += 1; }
  else if (c < 0xE0) { cp = (c & 0x1F) << 6  | ((*s)[1] & 0x3F); (*s) += 2; }
  else if (c < 0xF0) { cp = (c & 0x0F) << 12 | ((*s)[1] & 0x3F) << 6 | ((*s)[2] & 0x3F); (*s) += 3; }
  else { cp = (c & 0x07) << 18 | ((*s)[1] & 0x3F) << 12 | ((*s)[2] & 0x3F) << 6 | ((*s)[3] & 0x3F); (*s) += 4; }
    return cp;
}


int main(void) {
  //імпортувати шрифт
  int chars[1000];
  int n = 0;
  for (int i = 32; i <= 126; i++) chars[n++] = i;
  const unsigned char *ukr = (const unsigned char *)
        "АБВГҐДЕЄЖЗИІЇЙКЛМНОПРСТУФХЦЧШЩЬЮЯабвгґдеєжзиіїйклмнопрстуфхцчшщьюя";
  while (*ukr) {
    chars[n++] = utf8_next(&ukr);
  }
  if (strcmp(get_string("lang", "ua"),"en") == 0)
    load_translations("resource/lang/en_US.lang");
  else 
    load_translations("resource/lang/uk_UA.lang");
  
  const int screenWidth = 1280;
  const int screenHeight = 720;

  InitWindow(screenWidth, screenHeight, "Zion Defense");
  SetTargetFPS(60);


  Game game = {0};
  Player *player = &game.player;
  game.currentState = PLAYING;
  game.debug_mode = true;
  game.font = LoadFontEx("resource/fonts/NotoSans_Condensed-Bold.ttf", 120, chars, n);

  InitPlayer(player, screenWidth, screenHeight);
  InitEnemies(&game);
  InitBullets(&game);
  InitGems(&game);
  InitUpgrades(&game);

  //переменные для системы волн
  float spawnTimer = 0.0f;
  int currentWave = 1;
  int enemiesSpawned = 0;
  int enemiesPerWave = 10;
  bool waveActive = true;
  float wavePauseTimer = 0.0f;
  float timeBetweenSpawns = 0.6f;
  float timeBetweenWaves = 1.5f;

  float gameTime = 0.0f;

  // Баланс монет
  int totalCoins = get_int("usermoney", 0);
  int allTimeCoins = get_int("alltimeusermoney", 0);
  TraceLog(LOG_INFO, "Coins database loaded. Current balance: %d. All-time: %d",
           totalCoins, allTimeCoins);

  bool coinsAwarded = false;

  //for wave animation
  float waveAnimTimer = 0.0f;
  float waveAnimDuration = 1.8f;
  bool waveAnimActive = true;

  while (!WindowShouldClose()) {
    float dt = GetFrameTime();

    if (game.currentState == PLAYING) {
      // Скидаємо прапор видачі монет, коли починається нова гра
      coinsAwarded = false;
      gameTime += dt;

      if (waveAnimActive)
      {
        waveAnimTimer += dt;
        if (waveAnimTimer >= waveAnimDuration)
        {
          waveAnimTimer = waveAnimDuration;
          waveAnimActive = false;
        }
      }

      // НОВЫЙ СПАВНЕР ПО ВОЛНАМ
    	spawnTimer += dt;
    	if (waveActive)
    	{
	    	if (spawnTimer >= timeBetweenSpawns && enemiesSpawned < enemiesPerWave)
	    	{
		    	Vector2 spawnPos;
        
		    	if (GetRandomValue(0, 1) == 0) {
			    	spawnPos.x = GetRandomValue(-100, screenWidth + 100);
			    	spawnPos.y = GetRandomValue(0, 1) == 0 ? -100 : screenHeight + 100;
		    	} 
          		else{
			    	spawnPos.x = GetRandomValue(0, 1) == 0 ? -100 : screenWidth + 100;
			    	spawnPos.y = GetRandomValue(-100, screenHeight + 100);
		    	}

        // change:new enemy types
        EnemyType type;
        int roll = GetRandomValue(0, 100);

		  //НАСТРОЙКА ПО ВОЛНАМ

		    	if (currentWave == 1)
		    	{
					type = ENEMY_Circle_1class;
		    	}
		    	else if (currentWave == 2)
				{	
					type = ENEMY_Square_1class;
		    	}
		    	else if (currentWave == 3)
		    	{
					if(roll < 50){
						type = ENEMY_Circle_1class;
					}
					else{
						type = ENEMY_Square_1class;
					}
		    	}
				else if (currentWave == 4)
				{
					if(roll < 40){
						type = ENEMY_Circle_1class;
					}
					else if(roll < 70){
						type = ENEMY_Square_1class;
					}
					else{
						type = ENEMY_Triangle;
					}
				}
				else if (currentWave == 5)
				{
					if(roll < 70){
						type = ENEMY_Circle_2class;
					}
					else{
						type = ENEMY_Triangle;
					}
				}
				else if (currentWave == 6)
				{
					if(roll < 50){
						type = ENEMY_Circle_2class;
					}
					else{
						type = ENEMY_Square_2class;
					}
				}
				else if (currentWave == 7)
				{
					type = ENEMY_Triangle;
				}
				else
				{
					if(roll < 20){
						type = ENEMY_Circle_1class;	
					}
					else if (roll < 40){
						type = ENEMY_Square_1class;
					}
					else if (roll < 60){
						type = ENEMY_Circle_2class;
					}
					else if (roll < 80){
						type = ENEMY_Square_2class;
					}
					else{
						type = ENEMY_Triangle;
					}
				}

		    	SpawnEnemy(spawnPos, type, &game);
		    	enemiesSpawned++;
		    	spawnTimer = 0.0f;
	    	}
	    	if (enemiesSpawned >= enemiesPerWave)
	    	{
		    waveActive = false;
	    	}
    	}
      	else
      	{
	    	bool enemiesAlive = false;

	    	for (int i = 0; i < MAX_ENEMIES; i++)
	    	{
		    	if (game.enemies[i].active)
		    	{
			    	enemiesAlive = true;
			    	break;
		    	}
			}
	      	if (!enemiesAlive)
	      	{
		    	wavePauseTimer += dt;

		    if (wavePauseTimer >= timeBetweenWaves)
		    {
			    currentWave++;
			    enemiesPerWave += 10;
			    enemiesSpawned = 0;
			    wavePauseTimer = 0.0f;
			    waveActive = true;

          waveAnimActive = true;//animation
          waveAnimTimer = 0.0f;//animation
		    }
	    }
    }

      UpdatePlayer(&game, dt);
      UpdateBulletsAndCollisions(screenWidth, screenHeight, dt, &game);
      UpdateEnemies(&game, dt);
      UpdateGems(&game, dt);
    } else if (game.currentState == UPGRADE) {
      UpdateUpgradesMenu(&game);
    } else if (game.currentState == GAME_OVER) {
      // Система нарахування монет після смерті
      if (!coinsAwarded) {
        int earnedCoins = (int)gameTime * 2;
        totalCoins += earnedCoins;
        allTimeCoins += earnedCoins;
        coinsAwarded = true;

        bool success1 = (set_int("usermoney", totalCoins) == 0);
        bool success2 = (set_int("alltimeusermoney", allTimeCoins) == 0);

        if (success1 && success2) {
          TraceLog(LOG_INFO, "Coins saved to database successfully.");
        } else {
          TraceLog(LOG_WARNING, "Failed to save some coins to database.");
        }

        TraceLog(LOG_INFO,
                 "COINS EARNED: %d. TOTAL COINS: %d. ALL-TIME COINS: %d",
                 earnedCoins, totalCoins, allTimeCoins);
      }
    }

    BeginDrawing();
    ClearBackground((Color){15, 15, 20, 255});

        if (game.currentState == PLAYING || game.currentState == UPGRADE ||
            game.currentState == GAME_OVER) {
          DrawGems(&game);
          DrawEnemies(&game);
          DrawBullets(&game);
          DrawPlayer(&game);
          DrawPlayerUI(&game);


        //анимация waves
        const char *waveText = TextFormat(translate("wave"), currentWave);
        DrawTextEx(game.font, waveText, (Vector2) {30, 95}, 28, 2,
                 (waveActive ? SKYBLUE : GRAY));

        // большая анимация waves
        if (waveAnimActive)
        {
            float t = waveAnimTimer / waveAnimDuration;
            if (t > 1.0f) t = 1.0f;
            float ease = t * t * (3 - 2 * t);

            int fontSize = (int)(28 + (120 - 28) * ease);
            Vector2 textSize = MeasureTextEx(game.font, waveText, fontSize, 2);
            int centerX = screenWidth / 2 - textSize.x / 2;
            int centerY = screenHeight / 2 - textSize.y / 2;

            Color col = SKYBLUE;
            col.a = (unsigned char)(255 * (1.0f - t));
            DrawTextEx(game.font, waveText, (Vector2) {centerX, centerY}, fontSize, 2, col);
        }
    
      if (game.currentState != GAME_OVER) {
        // Таймер
        int minutes = (int)gameTime / 60;
        int seconds = (int)gameTime % 60;
        const char *timeText = TextFormat("%02d:%02d", minutes, seconds);
        int textWidth = MeasureText(timeText, 24);
        int rectWidth = textWidth + 24;
        int rectHeight = 32;
        int rectX = screenWidth - rectWidth - 20;
        int rectY = 20;
        DrawRectangle(rectX, rectY, rectWidth, rectHeight, Fade(BLACK, 0.6f));
        DrawRectangleLines(rectX, rectY, rectWidth, rectHeight, WHITE);
        DrawText(timeText, rectX + 12, rectY + 4, 24, WHITE);
      }
    }

    if (game.currentState == UPGRADE)
      DrawUpgradesMenu(&game, screenWidth, screenHeight);

    if (game.currentState == GAME_OVER) {
      Vector2 goSize = MeasureTextEx(game.font, translate("Game_Over"),80, 1); 
      DrawRectangle(0, 0, screenWidth, screenHeight, Fade(MAROON, 0.7f));
      DrawTextEx(game.font, translate("Game_Over"), 
          (Vector2) {screenWidth / 2 - goSize.x / 2,
               screenHeight / 2 - 30}, 80, 1, WHITE);

      // Підрахунок часу після смерті
      int minutes = (int)gameTime / 60;
      int seconds = (int)gameTime % 60;
      const char *timeText =
          TextFormat(translate("Time_survived"), minutes, seconds);
      Vector2 timeSize = MeasureTextEx(game.font, timeText, 40, 1);
      DrawTextEx(game.font, timeText, 
              (Vector2) {screenWidth / 2 - timeSize.x / 2,
              screenHeight / 2 + 50}, 40, 1, WHITE);
    }

    EndDrawing();
  }

  UnloadTexture(player->texture);
  UnloadFont(game.font);
  CloseWindow();
  return 0;
}


