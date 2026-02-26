#include "bullets.h"
#include "enemies.h"
#include "game.h"
#include "gems.h"
#include "player.h"
#include "raylib.h"
#include "upgrades.h"
#include <stdio.h>

int main(void) {
    Game game = {0};
	  Player *player = &game.player;
    game.currentState = PLAYING;
    game.debug_mode = true;
    const int screenWidth = 1280;
    const int screenHeight = 720;

    InitWindow(screenWidth, screenHeight, "Zion Defense");
    SetTargetFPS(60);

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
  int totalCoins = 0;
  FILE *dbFile = fopen("resource/totalCoins.db", "r");
  if (dbFile) {
    fscanf(dbFile, "%d", &totalCoins);
    fclose(dbFile);
    TraceLog(LOG_INFO, "Coins database loaded. Current balance: %d",
             totalCoins);
  } else {
    TraceLog(LOG_WARNING, "Database resource/totalCoins.db not found.");
  }

  bool coinsAwarded = false;

  //for wave animation
  float waveAnimTimer = 0.0f;
  float waveAnimDuration = 1.8f;
  bool waveAnimActive = true;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

    // ОБНОВЛЕНИЕ
    if (game.currentState == PLAYING) {
      // Сбрасываем флаг выдачи монет, когда начинается новая игра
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
      // Система начисления монет после смерти
      if (!coinsAwarded) {
        int earnedCoins = (int)gameTime * 2;
        totalCoins += earnedCoins;
        coinsAwarded = true;

        FILE *checkDb = fopen("resource/totalCoins.db", "r");
        if (checkDb) {
          fclose(checkDb);
          FILE *dbSave = fopen("resource/totalCoins.db", "w");
          if (dbSave) {
            fprintf(dbSave, "%d", totalCoins);
            fclose(dbSave);
            TraceLog(LOG_INFO, "Coins saved to database successfully.");
          }
        } else {
          TraceLog(LOG_WARNING, "Database for saving coin balance not found.");
        }

        TraceLog(LOG_INFO, "COINS EARNED: %d. TOTAL COINS: %d", earnedCoins,
                 totalCoins);
      }
    }

        // ОТРИСОВКА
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
        const char *waveText = TextFormat("WAVE %d", currentWave);
        DrawText(waveText, 30, 95, 28,
                 (waveActive ? SKYBLUE : GRAY));

        // большая анимация waves
        if (waveAnimActive)
        {
            float t = waveAnimTimer / waveAnimDuration;
            if (t > 1.0f) t = 1.0f;
            float ease = t * t * (3 - 2 * t);

            int fontSize = (int)(28 + (120 - 28) * ease);
            int centerX = screenWidth / 2 - MeasureText(waveText, fontSize) / 2;
            int centerY = screenHeight / 2 - fontSize / 2;

            Color col = SKYBLUE;
            col.a = (unsigned char)(255 * (1.0f - t));
            DrawText(waveText, centerX, centerY, fontSize, col);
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
          DrawRectangle(0, 0, screenWidth, screenHeight, Fade(MAROON, 0.7f));
          DrawText("GAME OVER", screenWidth / 2 - MeasureText("GAME OVER", 60) / 2,
                 screenHeight / 2 - 30, 60, WHITE);
    
      // Подсчет времени
      int minutes = (int)gameTime / 60;
      int seconds = (int)gameTime % 60;
      const char *timeText =
          TextFormat("Time Survived: %02d:%02d", minutes, seconds);
      DrawText(timeText, screenWidth / 2 - MeasureText(timeText, 30) / 2,
               screenHeight / 2 + 50, 30, WHITE);
    }

        EndDrawing();
    }

    UnloadTexture(player->texture);

    CloseWindow();
    return 0;
}
