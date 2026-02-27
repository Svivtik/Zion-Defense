#include "bullets.h"
#include "database.h"
#include "enemies.h"
#include "game.h"
#include "gems.h"
#include "player.h"
#include "raylib.h"
#include <dlfcn.h>
#include "upgrades.h"
#include "shells.h"
#include <stdio.h>

// virtual resolution constants
#define VIRTUAL_WIDTH 1280
#define VIRTUAL_HEIGHT 720

// apply a render mode: 0=windowed,1=borderless window,2=exclusive fullscreen
static void ApplyRenderMode(int mode) {
    static bool borderlessActive = false;
    int mw = GetMonitorWidth(0);
    int mh = GetMonitorHeight(0);

    if (mode == 0) {
        // switch back to normal windowed
        if (borderlessActive) {
            ToggleBorderlessWindowed();
            borderlessActive = false;
        }
        if (IsWindowFullscreen()) ToggleFullscreen();
        if (IsWindowMaximized()) RestoreWindow();
        // ensure decorations and resize flag
        ClearWindowState(FLAG_WINDOW_UNDECORATED);
        ClearWindowState(FLAG_WINDOW_MAXIMIZED);
        SetWindowState(FLAG_WINDOW_RESIZABLE);
        // resize and center
        SetWindowSize(VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
        SetWindowPosition((mw - VIRTUAL_WIDTH) / 2, (mh - VIRTUAL_HEIGHT) / 2);
    } else if (mode == 1) {
        // enter/exit borderless. ToggleBorderlessWindowed handles both directions
        if (!borderlessActive) {
            // leaving fullscreen first if needed
            if (IsWindowFullscreen()) ToggleFullscreen();
            ToggleBorderlessWindowed();
            borderlessActive = true;
        } else {
            ToggleBorderlessWindowed();
            borderlessActive = false;
            // after restoring we may want to recenter
            SetWindowSize(VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
            SetWindowPosition((mw - VIRTUAL_WIDTH) / 2, (mh - VIRTUAL_HEIGHT) / 2);
        }
    } else if (mode == 2) {
        // exclusive fullscreen
        if (borderlessActive) {
            ToggleBorderlessWindowed();
            borderlessActive = false;
        }
        if (!IsWindowFullscreen()) ToggleFullscreen();
    }
}

// convert mouse pos from screen coordinates to virtual space (letterbox aware)
Vector2 GetVirtualMousePos(void) {
    Vector2 mp = GetMousePosition();
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    float scale = fminf((float)sw / VIRTUAL_WIDTH, (float)sh / VIRTUAL_HEIGHT);
    int vw = (int)(VIRTUAL_WIDTH * scale);
    int vh = (int)(VIRTUAL_HEIGHT * scale);
    int vx = (sw - vw) / 2;
    int vy = (sh - vh) / 2;
    mp.x = (mp.x - vx) / scale;
    mp.y = (mp.y - vy) / scale;
    return mp;
}

#define VIRTUAL_WIDTH 1280
#define VIRTUAL_HEIGHT 720

int main(void) {
  SetConfigFlags(FLAG_WINDOW_RESIZABLE);
  Game game = {0};
  Player *player = &game.player;
  game.currentState = MENU;
  game.debug_mode = true;
  const int screenWidth = 1280;
  const int screenHeight = 720;

  InitWindow(screenWidth, screenHeight, "Zion Defense");
  SetTargetFPS(60);
  
  // create render target for scaling
  game.renderTarget = LoadRenderTexture(VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
  game.renderMode = 0; // start windowed

  InitAudioDevice();
  // load level music
  game.levelMusic = LoadMusicStream("resource/sounds/Zion-Defense-GT2-Soundtracks/Zion-Defense-GT2-Soundtrack-Levels.mp3");
  game.levelMusic.looping = true;
  game.levelMusicStarted = false;

  // load menu music
  game.menuMusic = LoadMusicStream("resource/sounds/Zion-Defense-GT2-Soundtracks/Zion-Defense-GT2-Soundtrack-Menu.mp3");
  game.menuMusic.looping = true;
  game.menuMusicStarted = false;

  // default volumes
  game.musicVolume = 0.5f;
  game.sfxVolume = 0.5f;
  SetMusicVolume(game.levelMusic, game.musicVolume);
  SetMusicVolume(game.menuMusic, game.musicVolume);

  // Load sound effects
  game.sfxCoin = LoadSound("resource/sounds/Zion-Defense-GT2-sounds/Coin.wav");
  game.sfxCrunch = LoadSound("resource/sounds/Zion-Defense-GT2-sounds/Crunch.wav");
  game.sfxMagicSpell = LoadSound("resource/sounds/Zion-Defense-GT2-sounds/Magic Spell.wav");
  game.sfxOops = LoadSound("resource/sounds/Zion-Defense-GT2-sounds/Oops.wav");
  game.sfxTapConga = LoadSound("resource/sounds/Zion-Defense-GT2-sounds/Tap Conga.wav");
  game.sfxTennisHit = LoadSound("resource/sounds/Zion-Defense-GT2-sounds/Tennis Hit.wav");
  game.gameOverSoundPlayed = false;
  SetSoundVolume(game.sfxCoin, game.sfxVolume);
  SetSoundVolume(game.sfxCrunch, game.sfxVolume);
  SetSoundVolume(game.sfxMagicSpell, game.sfxVolume);
  SetSoundVolume(game.sfxOops, game.sfxVolume);
  SetSoundVolume(game.sfxTapConga, game.sfxVolume);
  SetSoundVolume(game.sfxTennisHit, game.sfxVolume);

    InitPlayer(player, VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
    game.muzzleFlashTex = LoadTexture("resource/img/muzzle_flash.png");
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

    // always update music streams so volume changes apply
    UpdateMusicStream(game.menuMusic);
    UpdateMusicStream(game.levelMusic);

    // pause/resume shortcut (P key)
    if (IsKeyPressed(KEY_P)) {
        if (game.currentState == PLAYING) {
            game.currentState = PAUSE;
        } else if (game.currentState == PAUSE) {
            game.currentState = PLAYING;
        }
    }

    // pause button in corner
    Rectangle pauseBtn = {VIRTUAL_WIDTH - 50, 70, 40, 40};
    Vector2 virtMouse = GetVirtualMousePos();
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
        CheckCollisionPointRec(virtMouse, pauseBtn)) {
        if (game.currentState == PLAYING) game.currentState = PAUSE;
        else if (game.currentState == PAUSE) game.currentState = PLAYING;
    }
    // clicking anywhere outside the pause-settings widgets resumes
    if (game.currentState == PAUSE && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        // compute widget bounds (same as in drawing/input below)
        Rectangle musicSlider = {VIRTUAL_WIDTH/2 - 150, VIRTUAL_HEIGHT/2 - 60, 300, 20};
        Rectangle sfxSlider = {VIRTUAL_WIDTH/2 - 150, VIRTUAL_HEIGHT/2 - 20, 300, 20};
        Rectangle modeBtn = {VIRTUAL_WIDTH/2 - 100, VIRTUAL_HEIGHT/2 + 30, 200, 40};
        Rectangle backBtn = {VIRTUAL_WIDTH/2 - 100, VIRTUAL_HEIGHT/2 + 80, 200, 40};
        if (!CheckCollisionPointRec(virtMouse, musicSlider) &&
            !CheckCollisionPointRec(virtMouse, sfxSlider) &&
            !CheckCollisionPointRec(virtMouse, modeBtn) &&
            !CheckCollisionPointRec(virtMouse, backBtn)) {
            game.currentState = PLAYING;
        }
    }

    // handle menu state
    if (game.currentState == MENU) {
      if (!game.menuMusicStarted) {
        PlayMusicStream(game.menuMusic);
        game.menuMusicStarted = true;
      }
      if (game.levelMusicStarted) {
        StopMusicStream(game.levelMusic);
        game.levelMusicStarted = false;
      }
      Vector2 mp = GetVirtualMousePos();
      Rectangle startBtn = {VIRTUAL_WIDTH / 2 - 100, VIRTUAL_HEIGHT / 2 - 30, 200, 40};
      Rectangle settingsBtn = {VIRTUAL_WIDTH / 2 - 100, VIRTUAL_HEIGHT / 2 + 30, 200, 40};
      if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (CheckCollisionPointRec(mp, startBtn)) {
          // reset game state for new play
          InitPlayer(player, VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
          InitEnemies(&game);
          InitBullets(&game);
          InitGems(&game);
          InitUpgrades(&game);
          currentWave = 1; enemiesSpawned = 0; enemiesPerWave = 10;
          waveActive = true; wavePauseTimer = 0.0f;
          waveAnimActive = true; waveAnimTimer = 0.0f;
          gameTime = 0.0f; coinsAwarded = false;
          game.gameOverSoundPlayed = false;
          // stop menu music
          StopMusicStream(game.menuMusic);
          game.menuMusicStarted = false;
          game.currentState = PLAYING;
        } else if (CheckCollisionPointRec(mp, settingsBtn)) {
          game.currentState = SETTINGS;
        }
      }
    } else if (game.currentState == SETTINGS || game.currentState == PAUSE) {
      // adjust volumes and render mode
      Vector2 mp = GetVirtualMousePos();
      Rectangle musicSlider = {VIRTUAL_WIDTH/2 - 150, VIRTUAL_HEIGHT/2 - 60, 300, 20};
      Rectangle sfxSlider = {VIRTUAL_WIDTH/2 - 150, VIRTUAL_HEIGHT/2 - 20, 300, 20};
      Rectangle modeBtn = {VIRTUAL_WIDTH/2 - 100, VIRTUAL_HEIGHT/2 + 30, 200, 40};
      Rectangle backBtn = {VIRTUAL_WIDTH/2 - 100, VIRTUAL_HEIGHT/2 + 80, 200, 40};
      if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        if (CheckCollisionPointRec(mp, musicSlider)) {
          float rel = (mp.x - musicSlider.x) / musicSlider.width;
          if (rel < 0) rel = 0; if (rel > 1) rel = 1;
          game.musicVolume = rel;
          SetMusicVolume(game.menuMusic, game.musicVolume);
          SetMusicVolume(game.levelMusic, game.musicVolume);
        } else if (CheckCollisionPointRec(mp, sfxSlider)) {
          float rel = (mp.x - sfxSlider.x) / sfxSlider.width;
          if (rel < 0) rel = 0; if (rel > 1) rel = 1;
          game.sfxVolume = rel;
          SetSoundVolume(game.sfxCoin, game.sfxVolume);
          SetSoundVolume(game.sfxCrunch, game.sfxVolume);
          SetSoundVolume(game.sfxMagicSpell, game.sfxVolume);
          SetSoundVolume(game.sfxOops, game.sfxVolume);
          SetSoundVolume(game.sfxTapConga, game.sfxVolume);
          SetSoundVolume(game.sfxTennisHit, game.sfxVolume);
        }
      }
      if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (CheckCollisionPointRec(mp, modeBtn)) {
          game.renderMode = (game.renderMode + 1) % 3;
          ApplyRenderMode(game.renderMode);
        } else if (CheckCollisionPointRec(mp, backBtn)) {
          if (game.currentState == SETTINGS) {
            game.currentState = MENU;
          } else {
            // resume from pause
            game.currentState = PLAYING;
          }
        }
      }
    } else if (game.currentState == PLAYING) {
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
    	    // Включаем музыку уровня при начале первой волны
    	    if (!game.levelMusicStarted)
    	    {
    	        PlayMusicStream(game.levelMusic);
    	        game.levelMusicStarted = true;
    	    }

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
          UpdateBulletsAndCollisions(VIRTUAL_WIDTH, VIRTUAL_HEIGHT, dt, &game);
          UpdateEnemies(&game, dt);
          UpdateDeathEffects(&game, dt);
          UpdateGems(&game, dt);
          UpdateMuzzleFlashes(&game, dt);
          UpdateShells(&game, dt);
        } else if (game.currentState == UPGRADE) {
          UpdateUpgradesMenu(&game);
        } else if (game.currentState == GAME_OVER) {
      // Система начисления монет после смерти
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
        
        // Play game over sound once
        if (!game.gameOverSoundPlayed) {
          PlaySound(game.sfxOops);
          game.gameOverSoundPlayed = true;
        }
      }
    }

    // draw everything to intermediate render texture
    BeginTextureMode(game.renderTarget);
    ClearBackground((Color){15, 15, 20, 255});

    // state-specific rendering
    if (game.currentState == MENU) {
      // simple menu background
      DrawText("ZION DEFENSE", VIRTUAL_WIDTH/2 - MeasureText("ZION DEFENSE", 40)/2,
               VIRTUAL_HEIGHT/2 - 100, 40, SKYBLUE);
      Rectangle startBtn = {VIRTUAL_WIDTH / 2 - 100, VIRTUAL_HEIGHT / 2 - 30, 200, 40};
      Rectangle settingsBtn = {VIRTUAL_WIDTH / 2 - 100, VIRTUAL_HEIGHT / 2 + 30, 200, 40};
      DrawRectangleRec(startBtn, LIGHTGRAY);
      DrawText("START", startBtn.x + 60, startBtn.y + 8, 24, BLACK);
      DrawRectangleRec(settingsBtn, LIGHTGRAY);
      DrawText("SETTINGS", settingsBtn.x + 40, settingsBtn.y + 8, 24, BLACK);
    } else if (game.currentState == SETTINGS || game.currentState == PAUSE) {
      // render overlay background
      DrawRectangle(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, Fade(BLACK, 0.5f));
      if (game.currentState == PAUSE) {
        DrawText("PAUSED", VIRTUAL_WIDTH/2 - MeasureText("PAUSED", 40)/2,
                 VIRTUAL_HEIGHT/2 - 140, 40, SKYBLUE);
      } else {
        DrawText("SETTINGS", VIRTUAL_WIDTH/2 - MeasureText("SETTINGS", 40)/2,
                 VIRTUAL_HEIGHT/2 - 120, 40, SKYBLUE);
      }
      // rest of same UI continues below...
      // sliders
      Rectangle musicSlider = {VIRTUAL_WIDTH/2 - 150, VIRTUAL_HEIGHT/2 - 60, 300, 20};
      Rectangle sfxSlider = {VIRTUAL_WIDTH/2 - 150, VIRTUAL_HEIGHT/2 - 20, 300, 20};
      DrawRectangleRec(musicSlider, DARKGRAY);
      DrawRectangleRec((Rectangle){musicSlider.x, musicSlider.y, musicSlider.width * game.musicVolume, musicSlider.height}, SKYBLUE);
      DrawText("Music", musicSlider.x - 60, musicSlider.y - 2, 20, WHITE);
      DrawRectangleRec(sfxSlider, DARKGRAY);
      DrawRectangleRec((Rectangle){sfxSlider.x, sfxSlider.y, sfxSlider.width * game.sfxVolume, sfxSlider.height}, SKYBLUE);
      DrawText("SFX", sfxSlider.x - 50, sfxSlider.y - 2, 20, WHITE);
      Rectangle modeBtn = {VIRTUAL_WIDTH/2 - 100, VIRTUAL_HEIGHT/2 + 30, 200, 40};
      const char *modeText = game.renderMode==0?"Windowed":(game.renderMode==1?"Borderless":"Fullscreen");
      DrawRectangleRec(modeBtn, LIGHTGRAY);
      DrawText(modeText, modeBtn.x + 20, modeBtn.y + 8, 24, BLACK);
      Rectangle backBtn = {VIRTUAL_WIDTH/2 - 100, VIRTUAL_HEIGHT/2 + 80, 200, 40};
      DrawRectangleRec(backBtn, LIGHTGRAY);
      DrawText(game.currentState==PAUSE?"RESUME":"BACK", backBtn.x + 60, backBtn.y + 8, 24, BLACK);
    } else {
      // existing game rendering (playing/upgrade/game-over)
      // draw pause button
      DrawRectangleRec(pauseBtn, LIGHTGRAY);
      DrawText("P", pauseBtn.x + 12, pauseBtn.y + 6, 24, BLACK);
      if (game.currentState == PLAYING || game.currentState == UPGRADE ||
          game.currentState == GAME_OVER) {
        DrawGems(&game);
        DrawEnemies(&game);
        DrawDeathEffects(&game);
        DrawBullets(&game);
        DrawPlayer(&game);
        DrawShells(&game);
        DrawMuzzleFlashes(&game);
        DrawPlayerUI(&game);

        // wave text
        const char *waveText = TextFormat("WAVE %d", currentWave);
        DrawText(waveText, 30, 95, 28,
                 (waveActive ? SKYBLUE : GRAY));
        if (waveAnimActive) {
            float t = waveAnimTimer / waveAnimDuration;
            if (t > 1.0f) t = 1.0f;
            float ease = t * t * (3 - 2 * t);
            int fontSize = (int)(28 + (120 - 28) * ease);
            int centerX = VIRTUAL_WIDTH / 2 - MeasureText(waveText, fontSize) / 2;
            int centerY = VIRTUAL_HEIGHT / 2 - fontSize / 2;
            Color col = SKYBLUE;
            col.a = (unsigned char)(255 * (1.0f - t));
            DrawText(waveText, centerX, centerY, fontSize, col);
        }
        if (game.currentState != GAME_OVER) {
          int minutes = (int)gameTime / 60;
          int seconds = (int)gameTime % 60;
          const char *timeText = TextFormat("%02d:%02d", minutes, seconds);
          int textWidth = MeasureText(timeText, 24);
          int rectWidth = textWidth + 24;
          int rectHeight = 32;
          int rectX = VIRTUAL_WIDTH - rectWidth - 20;
          int rectY = 20;
          DrawRectangle(rectX, rectY, rectWidth, rectHeight, Fade(BLACK, 0.6f));
          DrawRectangleLines(rectX, rectY, rectWidth, rectHeight, WHITE);
          DrawText(timeText, rectX + 12, rectY + 4, 24, WHITE);
        }
      }
      if (game.currentState == UPGRADE)
        DrawUpgradesMenu(&game, VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
      if (game.currentState == GAME_OVER) {
        DrawRectangle(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, Fade(MAROON, 0.7f));
        DrawText("GAME OVER", VIRTUAL_WIDTH / 2 - MeasureText("GAME OVER", 60) / 2,
                 VIRTUAL_HEIGHT / 2 - 30, 60, WHITE);
        int minutes = (int)gameTime / 60;
        int seconds = (int)gameTime % 60;
        const char *timeText =
            TextFormat("Time Survived: %02d:%02d", minutes, seconds);
        DrawText(timeText, VIRTUAL_WIDTH / 2 - MeasureText(timeText, 30) / 2,
                 VIRTUAL_HEIGHT / 2 + 50, 30, WHITE);
      }
    }

    EndTextureMode();

    // now blit renderTarget to screen with scaling and letterbox
    BeginDrawing();
    ClearBackground(BLACK);
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    float scale = fminf((float)sw / VIRTUAL_WIDTH, (float)sh / VIRTUAL_HEIGHT);
    int vw = (int)(VIRTUAL_WIDTH * scale);
    int vh = (int)(VIRTUAL_HEIGHT * scale);
    int vx = (sw - vw) / 2;
    int vy = (sh - vh) / 2;
    DrawTexturePro(game.renderTarget.texture,
                   (Rectangle){0, 0, game.renderTarget.texture.width,
                               -game.renderTarget.texture.height},
                   (Rectangle){vx, vy, vw, vh}, (Vector2){0, 0}, 0, WHITE);
    EndDrawing();
  }

    UnloadTexture(player->texture);
    UnloadTexture(game.muzzleFlashTex);
    UnloadTexture(game.renderTarget.texture);

  // Unload sounds
  UnloadSound(game.sfxCoin);
  UnloadSound(game.sfxCrunch);
  UnloadSound(game.sfxMagicSpell);
  UnloadSound(game.sfxOops);
  UnloadSound(game.sfxTapConga);
  UnloadSound(game.sfxTennisHit);
  UnloadMusicStream(game.levelMusic);
  UnloadMusicStream(game.menuMusic);
  CloseAudioDevice();

  CloseWindow();
  return 0;
}
