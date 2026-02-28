#include <dlfcn.h>
#include <stdio.h>

#include "boss.h"
#include "bullets.h"
#include "database.h"
#include "enemies.h"
#include "game.h"
#include "gems.h"
#include "player.h"
#include "raylib.h"
#include "shells.h"
#include "upgrades.h"
#include "leaderboard_client.h"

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
        // enter/exit borderless. ToggleBorderlessWindowed handles both
        // directions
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
            SetWindowPosition((mw - VIRTUAL_WIDTH) / 2,
                              (mh - VIRTUAL_HEIGHT) / 2);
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

void SpawnConfetti(Particle *confetti, Vector2 pos) {
    Color colors[] = {RED, GOLD, LIME, BLUE, MAGENTA, ORANGE, SKYBLUE};
    for (int i = 0; i < MAX_PARTICLES; i++) {
        confetti[i].pos = pos;
        confetti[i].speed = (Vector2){(float)GetRandomValue(-400, 400),
                                      (float)GetRandomValue(-600, 100)};
        confetti[i].color = colors[GetRandomValue(0, 6)];
        confetti[i].life = 1.0f;
        confetti[i].size = (float)GetRandomValue(4, 12);
        confetti[i].active = true;
    }
}

static EnemyType PickEnemyType(int wave, int roll) {
    if (wave == 1) return ENEMY_Circle_1class;
    if (wave == 2) return ENEMY_Square_1class;
    if (wave == 3) return roll < 50 ? ENEMY_Circle_1class : ENEMY_Square_1class;
    if (wave == 4) {
        if (roll < 40) return ENEMY_Circle_1class;
        if (roll < 70) return ENEMY_Square_1class;
        return ENEMY_Triangle;
    }
    if (wave == 5) return roll < 70 ? ENEMY_Circle_2class : ENEMY_Triangle;
    if (wave == 6) return roll < 50 ? ENEMY_Circle_2class : ENEMY_Square_2class;
    if (wave == 7) return ENEMY_Triangle;
    if (roll < 20) return ENEMY_Circle_1class;
    if (roll < 40) return ENEMY_Square_1class;
    if (roll < 60) return ENEMY_Circle_2class;
    if (roll < 80) return ENEMY_Square_2class;
    return ENEMY_Triangle;
}

static float DrawSlider(Rectangle rect, float value, const char *label)
{
    DrawRectangleRec(rect, DARKGRAY);
    DrawRectangle((int)rect.x, (int)rect.y,
                  (int)(rect.width * value), (int)rect.height, SKYBLUE);
    DrawRectangleLinesEx(rect, 2, LIGHTGRAY);
    DrawText(label, (int)rect.x, (int)rect.y - 20, 18, RAYWHITE);
    return value;
}

static void DrawPauseOverlay(Game *game)
{
    DrawRectangle(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, Fade(BLACK, 0.6f));
    DrawText("PAUSED", VIRTUAL_WIDTH / 2 - MeasureText("PAUSED", 60) / 2,
             VIRTUAL_HEIGHT / 2 - 120, 60, RAYWHITE);

    Rectangle musicSlider = {VIRTUAL_WIDTH / 2.0f - 150, VIRTUAL_HEIGHT / 2.0f - 60, 300, 20 };
    Rectangle sfxSlider = {VIRTUAL_WIDTH / 2.0f - 150, VIRTUAL_HEIGHT / 2.0f - 20, 300, 20 };
    Rectangle modeBtn = { VIRTUAL_WIDTH / 2.0f - 100, VIRTUAL_HEIGHT / 2.0f + 30, 200, 40 };
    Rectangle backBtn = { VIRTUAL_WIDTH / 2.0f - 100, VIRTUAL_HEIGHT / 2.0f + 80, 200, 40 };

    DrawSlider(musicSlider, game->musicVolume, "Music Volume");
    DrawSlider(sfxSlider,   game->sfxVolume,   "SFX Volume");

    const char *modeNames[] = { "Windowed", "Borderless", "Fullscreen" };
    Vector2 vm = GetVirtualMousePos();
    bool hoverMode = CheckCollisionPointRec(vm, modeBtn);
    bool hoverBack = CheckCollisionPointRec(vm, backBtn);

    DrawRectangleRec(modeBtn, hoverMode ? LIGHTGRAY : GRAY);
    DrawText(modeNames[game->renderMode],
             (int)(modeBtn.x + 10), (int)(modeBtn.y + 10), 20, BLACK);

    DrawRectangleRec(backBtn, hoverBack ? LIGHTGRAY : GRAY);
    DrawText("RESUME", (int)(backBtn.x + 55), (int)(backBtn.y + 10), 20, BLACK);
}

static void ResetGame(Game *game, Boss *boss, int *bossesDefeated,
                      int *currentWave, int *enemiesSpawned, int *enemiesPerWave,
                      bool *waveActive, float *wavePauseTimer,
                      bool *waveAnimActive, float *waveAnimTimer,
                      float *globalTimer, float *spawnTimer) {
    
    InitPlayer(&game->player, VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
    InitEnemies(game);
    InitBullets(game);
    InitGems(game);
    InitUpgrades(game);
    boss->active = false;
    boss->isBossPhase = false;
    *bossesDefeated = 0;
    *currentWave = 1;
    *enemiesSpawned = 0;
    *enemiesPerWave = 10;
    *waveActive = true;
    *wavePauseTimer = 0.0f;
    *waveAnimActive = true;
    *waveAnimTimer = 0.0f;
    *globalTimer = 0.0f;
    *spawnTimer = 0.0f;
    game->isSandbox = false;
    game->gameOverSoundPlayed = false;
    game->levelMusicStarted = false;
}

int main(void) {

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);

    Game game = {0};
    Player *player = &game.player;
    game.currentState = MENU;
    game.isSandbox = false;
    game.debug_mode = true;


    Boss boss = {0};
    int bossesDefeated = 0;
    Particle confetti[MAX_PARTICLES] = {0};
    Camera2D camera = {0};
    camera.zoom = 1.0f;

    t_name_with_value records[10] = {0};
    bool recordsLoaded = false;

    InitWindow(VIRTUAL_WIDTH, VIRTUAL_HEIGHT, "Zion Defense");
    SetTargetFPS(60);

    // create render target for scaling
    game.renderTarget = LoadRenderTexture(VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
    game.renderMode = 0;  // start windowed

    InitAudioDevice();
    // load level music
    game.levelMusic = LoadMusicStream(
        "resource/sounds/Zion-Defense-GT2-Soundtracks/"
        "Zion-Defense-GT2-Soundtrack-Levels.mp3");
    game.levelMusic.looping = true;
    game.levelMusicStarted = false;

    // load menu music
    game.menuMusic = LoadMusicStream(
        "resource/sounds/Zion-Defense-GT2-Soundtracks/"
        "Zion-Defense-GT2-Soundtrack-Menu.mp3");
    game.menuMusic.looping = true;
    game.menuMusicStarted = false;

    // default volumes
    game.musicVolume = 0.5f;
    game.sfxVolume = 0.5f;
    SetMusicVolume(game.levelMusic, game.musicVolume);
    SetMusicVolume(game.menuMusic, game.musicVolume);

    // Load sound effects
    game.sfxCoin =
        LoadSound("resource/sounds/Zion-Defense-GT2-sounds/Coin.wav");
    game.sfxCrunch =
        LoadSound("resource/sounds/Zion-Defense-GT2-sounds/Crunch.wav");
    game.sfxMagicSpell =
        LoadSound("resource/sounds/Zion-Defense-GT2-sounds/Magic Spell.wav");
    game.sfxOops =
        LoadSound("resource/sounds/Zion-Defense-GT2-sounds/Oops.wav");
    game.sfxTapConga =
        LoadSound("resource/sounds/Zion-Defense-GT2-sounds/Tap Conga.wav");
    game.sfxTennisHit =
        LoadSound("resource/sounds/Zion-Defense-GT2-sounds/Tennis Hit.wav");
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

    // переменные для системы волн
    float globalTimer = 0.0f;
    float spawnTimer = 0.0f;
    int currentWave = 1;
    int enemiesSpawned = 0;
    int enemiesPerWave = 10;
    bool waveActive = true;
    float wavePauseTimer = 0.0f;
    float timeBetweenSpawns = 0.6f;
    float timeBetweenWaves = 1.5f;

    static int currentLanguage = 0;

    // для авторизації
    static char playerName[32] = {0};
    static bool nameLoaded = false;
    if (!nameLoaded) {
        const char *savedName = get_string("username", "");
        if (savedName) strncpy(playerName, savedName, 15);
        nameLoaded = true;
    }
    static bool showAuthWindow = false;
    static int framesCounter = 0;

    // Баланс монет
    int totalCoins = get_int("usermoney", 0);
    int allTimeCoins = get_int("alltimeusermoney", 0);
    TraceLog(LOG_INFO,
             "Coins database loaded. Current balance: %d. All-time: %d",
             totalCoins, allTimeCoins);

    //bool coinsAwarded = false;

    // for wave animation
    float waveAnimTimer = 0.0f;
    float waveAnimDuration = 1.8f;
    bool waveAnimActive = true;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        Vector2 virtMouse = GetVirtualMousePos();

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
        
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
            CheckCollisionPointRec(virtMouse, pauseBtn)) {
            if (game.currentState == PLAYING)
                game.currentState = PAUSE;
            else if (game.currentState == PAUSE)
                game.currentState = PLAYING;
        }
        // clicking anywhere outside the pause-settings widgets resumes
        if (game.currentState == PAUSE &&
            IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            // compute widget bounds (same as in drawing/input below)
            Rectangle musicSlider = {VIRTUAL_WIDTH / 2 - 150,
                                     VIRTUAL_HEIGHT / 2 - 60, 300, 20};
            Rectangle sfxSlider = {VIRTUAL_WIDTH / 2 - 150,
                                   VIRTUAL_HEIGHT / 2 - 20, 300, 20};
            Rectangle modeBtn = {VIRTUAL_WIDTH / 2 - 100,
                                 VIRTUAL_HEIGHT / 2 + 30, 200, 40};
            Rectangle backBtn = {VIRTUAL_WIDTH / 2 - 100,
                                 VIRTUAL_HEIGHT / 2 + 80, 200, 40};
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
            Rectangle authBtn = {VIRTUAL_WIDTH - 180, 20, 160, 40};
            if (showAuthWindow) {
                framesCounter++;

                int key = GetCharPressed();
                while (key > 0) {
                    if ((key >= 32) && (key <= 125) && (strlen(playerName) < 15)) {
                        int len = strlen(playerName);
                        playerName[len] = (char)key;
                        playerName[len+1] = '\0';
                        set_string("username", playerName);
                    }
                    key = GetCharPressed();
                }
                // Видалення (Backspace)
                if (IsKeyPressed(KEY_BACKSPACE)) {
                    int len = strlen(playerName);
                    if (len > 0) {
                        playerName[len - 1] = '\0';
                        set_string("username", playerName); // АВТОЗБЕРЕЖЕННЯ
                    }
                }
                // Закрити вікно на ENTER, ESCAPE або клік повз
                Rectangle authPanel = { VIRTUAL_WIDTH / 2 - 200, VIRTUAL_HEIGHT / 2 - 100, 400, 200 };
                if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_ESCAPE) || 
                   (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !CheckCollisionPointRec(GetVirtualMousePos(), authPanel))) {
                    showAuthWindow = false;
                }
            }
            else {
                Rectangle startBtn = {VIRTUAL_WIDTH / 2 - 100,
                                  VIRTUAL_HEIGHT / 2 - 60, 200, 40};
                Rectangle boardBtn = {VIRTUAL_WIDTH / 2 - 100,
                                     VIRTUAL_HEIGHT / 2, 200, 40};
                Rectangle settingsBtn = {VIRTUAL_WIDTH / 2 - 100,
                                     VIRTUAL_HEIGHT / 2 + 60, 200, 40};

                Rectangle btnLangEN = {30, VIRTUAL_HEIGHT - 70, 60, 40};
                Rectangle btnLangUA = {100, VIRTUAL_HEIGHT - 70, 60, 40};

                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    if (CheckCollisionPointRec(GetVirtualMousePos(), authBtn)) {
                        showAuthWindow= true;
                    } else if (CheckCollisionPointRec(virtMouse, btnLangEN)) {
                        currentLanguage = 0;
                    } else if (CheckCollisionPointRec(virtMouse, btnLangUA)) {
                        currentLanguage = 1;
                    } else if (CheckCollisionPointRec(virtMouse, startBtn)) {
                        // reset game state for new play
                        ResetGame(&game, &boss, &bossesDefeated,
                                &currentWave, &enemiesSpawned, &enemiesPerWave,
                                &waveActive, &wavePauseTimer,
                                &waveAnimActive, &waveAnimTimer,
                                &globalTimer, &spawnTimer);
                        StopMusicStream(game.menuMusic);
                        game.menuMusicStarted = false;
                        game.currentState = PLAYING;
                    } else if (CheckCollisionPointRec(virtMouse, boardBtn)) {
                        game.currentState = LEADERBOARD;
                    recordsLoaded = false; 
                    } else if (CheckCollisionPointRec(virtMouse, settingsBtn)) {
                        game.currentState = SETTINGS;
                    }
                }
            }
        } else if (game.currentState == LEADERBOARD) {
            if (!recordsLoaded) {
                t_name_with_value *fetched = get_time_records();
                if (fetched) {
                    for (int i = 0; i < 10; i++) {
                        records[i] = fetched[i];
                    }
                }
                recordsLoaded = true;
            }
            Rectangle backBtn = {VIRTUAL_WIDTH / 2 - 100, 
                VIRTUAL_HEIGHT - 100, 200, 40};
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && 
            CheckCollisionPointRec(virtMouse, backBtn)) {
                game.currentState = MENU;
            }
        }else if (game.currentState == SETTINGS ||
                   game.currentState == PAUSE) {
            // adjust volumes and render mode
            Rectangle musicSlider = {VIRTUAL_WIDTH / 2 - 150,
                                     VIRTUAL_HEIGHT / 2 - 60, 300, 20};
            Rectangle sfxSlider = {VIRTUAL_WIDTH / 2 - 150,
                                   VIRTUAL_HEIGHT / 2 - 20, 300, 20};
            Rectangle modeBtn = {VIRTUAL_WIDTH / 2 - 100,
                                 VIRTUAL_HEIGHT / 2 + 30, 200, 40};
            Rectangle backBtn = {VIRTUAL_WIDTH / 2 - 100,
                                 VIRTUAL_HEIGHT / 2 + 80, 200, 40};

            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                if (CheckCollisionPointRec(virtMouse, musicSlider)) {
                    float rel = (virtMouse.x - musicSlider.x) / musicSlider.width;
                    if (rel < 0) rel = 0;
                    if (rel > 1) rel = 1;
                    game.musicVolume = rel;
                    SetMusicVolume(game.menuMusic, game.musicVolume);
                    SetMusicVolume(game.levelMusic, game.musicVolume);
                } else if (CheckCollisionPointRec(virtMouse, sfxSlider)) {
                    float rel = (virtMouse.x - sfxSlider.x) / sfxSlider.width;
                    if (rel < 0) rel = 0;
                    if (rel > 1) rel = 1;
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
                if (CheckCollisionPointRec(virtMouse, modeBtn)) {
                    game.renderMode = (game.renderMode + 1) % 3;
                    ApplyRenderMode(game.renderMode);
                } else if (CheckCollisionPointRec(virtMouse, backBtn)) {
                    if (game.currentState == SETTINGS) {
                        game.currentState = MENU;
                    } else {
                        // resume from pause
                        game.currentState = PLAYING;
                    }
                }
            }
        } else if (game.currentState == UPGRADE) {
            UpdateUpgradesMenu(&game);
        } else if (game.currentState == PLAYING) {
            // Скидаємо прапор видачі монет, коли починається нова гра
            // coinsAwarded = false;
            globalTimer += dt;

            if (!game.levelMusicStarted) {
                PlayMusicStream(game.levelMusic);
                game.levelMusicStarted = true;
            }
            if (!boss.isBossPhase) {
                // Формула: 1-й бос на 60с, наступні кожні 120с
                float nextBossTime = 60.0f + (bossesDefeated * 120.0f);

                // Якщо вбили 3-го боса і пісочниця ще не увімкнена — викликаємо
                // меню вибору
                if (bossesDefeated == 3 && !game.isSandbox) {
                    game.currentState = VICTORY_PROMPT;
                }
                // Інакше продовжуємо спавнити босів по колу
                else if (globalTimer >= nextBossTime) {
                    int bossTypeIndex =
                        bossesDefeated % 3;  // Дає 0, 1 або 2 по колу

                    if (bossTypeIndex == 0)
                        InitBoss(&boss, BOSS_OMEGA);
                    else if (bossTypeIndex == 1)
                        InitBoss(&boss, BOSS_BETA);
                    else if (bossTypeIndex == 2)
                        InitBoss(&boss, BOSS_ALPHA);
                }
            }

            if (waveAnimActive) {
                waveAnimTimer += dt;
                if (waveAnimTimer >= waveAnimDuration) {
                    waveAnimTimer = waveAnimDuration;
                    waveAnimActive = false;
                }
            }

            // НОВЫЙ СПАВНЕР ПО ВОЛНАМ
            spawnTimer += dt;
            if (waveActive) {
                if (spawnTimer >= timeBetweenSpawns &&
                        enemiesSpawned < enemiesPerWave) {
                    Vector2 spawnPos;
                    if (GetRandomValue(0, 1) == 0) {
                        spawnPos.x = GetRandomValue(-100, VIRTUAL_WIDTH + 100);
                        spawnPos.y = GetRandomValue(0, 1) == 0 ? -100: VIRTUAL_HEIGHT + 100;
                    } 
                    else {
                        spawnPos.x = GetRandomValue(0, 1) == 0? -100: VIRTUAL_WIDTH + 100;
                        spawnPos.y = GetRandomValue(-100, VIRTUAL_HEIGHT + 100);
                    }
                    // change:new enemy types
                    EnemyType type = PickEnemyType(currentWave, GetRandomValue(0,100));
                    SpawnEnemy(spawnPos, type, &game);
                    enemiesSpawned++;
                    spawnTimer = 0.0f;
                }
                if (enemiesSpawned >= enemiesPerWave) {
                    waveActive = false;
                }
            }
            else {
                bool enemiesAlive = false;
                for (int i = 0; i < MAX_ENEMIES; i++) {
                    if (game.enemies[i].active) {
                        enemiesAlive = true;
                        break;
                    }
                }
                if (!enemiesAlive) {
                    wavePauseTimer += dt;
                    if (wavePauseTimer >= timeBetweenWaves) {
                        currentWave++;
                        enemiesPerWave += 10;
                        enemiesSpawned = 0;
                        wavePauseTimer = 0.0f;
                        waveActive = true;
                        waveAnimActive = true;  // animation
                        waveAnimTimer = 0.0f;   // animation
                    }
                }
            }
            if (UpdateBoss(&game, &boss, player, dt)) {
                bossesDefeated++;
                SpawnConfetti(confetti, boss.pos);
                player->screenShakeTimer = 0.5f;
            }
            UpdatePlayer(&game, dt, &boss);
            UpdateBulletsAndCollisions(VIRTUAL_WIDTH, VIRTUAL_HEIGHT, dt, &game, &boss);
            UpdateEnemies(&game, dt);
            UpdateDeathEffects(&game, dt);
            UpdateGems(&game, dt);
            UpdateMuzzleFlashes(&game, dt);
            UpdateShells(&game, dt);

            // Фізика Конфеті
            for (int i = 0; i < MAX_PARTICLES; i++) {
                if (!confetti[i].active)
                    continue;
                confetti[i].speed.y += 800.0f * dt;
                confetti[i].pos.x += confetti[i].speed.x * dt;
                confetti[i].pos.y += confetti[i].speed.y * dt;
                confetti[i].life -= dt * 0.5f;
                if (confetti[i].life <= 0.0f)
                    confetti[i].active = false;
            }

            // Трясіння камери
            if (player->screenShakeTimer > 0.0f) {
                player->screenShakeTimer -= dt;
                float intensity = (player->screenShakeTimer / 0.5f) * 15.0f;
                camera.offset.x = GetRandomValue(-intensity, intensity);
                camera.offset.y = GetRandomValue(-intensity, intensity);
            }
            else {
                    camera.offset = (Vector2){0, 0};
            }

        } else if (game.currentState == GAME_OVER) {
            if (!game.gameOverSoundPlayed) {
                PlaySound(game.sfxOops);
                game.gameOverSoundPlayed = true;

                //Відправка рекорду на сервер
                if (strlen(playerName) > 0) {
                    send_new_time_record(playerName, (int)globalTimer);
                }
            }
            Rectangle btnRestart = {VIRTUAL_WIDTH / 2.0f - 150,
                                    VIRTUAL_HEIGHT / 2.0f + 50, 300, 60};
            Rectangle btnMenu = {VIRTUAL_WIDTH / 2.0f - 150,
                                    VIRTUAL_HEIGHT / 2.0f + 130, 300, 60};
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                if (CheckCollisionPointRec(virtMouse, btnRestart)) {
                    ResetGame(&game, &boss, &bossesDefeated,
                              &currentWave, &enemiesSpawned, &enemiesPerWave,
                              &waveActive, &wavePauseTimer,
                              &waveAnimActive, &waveAnimTimer,
                              &globalTimer, &spawnTimer);
                    game.gameOverSoundPlayed = false;
                    game.currentState = PLAYING;
                }
                else if (CheckCollisionPointRec(virtMouse, btnMenu)) {
                    game.currentState = MENU;
                }
            }
        }
        else if (game.currentState == VICTORY_PROMPT) {
            Rectangle btnSandbox = {VIRTUAL_WIDTH / 2.0f - 150,
                                    VIRTUAL_HEIGHT / 2.0f, 300, 60};
            Rectangle btnMenu = {VIRTUAL_WIDTH / 2.0f - 150,
                                 VIRTUAL_HEIGHT / 2.0f + 80, 300, 60};
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                if (CheckCollisionPointRec(virtMouse, btnSandbox)) {
                    game.isSandbox    = true;
                    game.currentState = PLAYING;
                }
                else if (CheckCollisionPointRec(virtMouse, btnMenu)) {
                    game.currentState = MENU;
                }
            }
        }
        BeginTextureMode(game.renderTarget);
        ClearBackground((Color){15, 15, 20, 255});

        if (game.currentState == PLAYING  ||
            game.currentState == UPGRADE  ||
            game.currentState == GAME_OVER||
            game.currentState == VICTORY_PROMPT) {

            BeginMode2D(camera);
            DrawGems(&game);
            DrawEnemies(&game);
            DrawBullets(&game);
            DrawPlayer(&game);
            DrawBoss(&boss);
            DrawDeathEffects(&game);
            DrawShells(&game);
            DrawMuzzleFlashes(&game);


            for (int i = 0; i < MAX_PARTICLES; i++) {
                if (!confetti[i].active) 
                    continue;
                float alpha = powf(confetti[i].life, 2.0f);
                DrawRectangle((int)confetti[i].pos.x, (int)confetti[i].pos.y,
                              (int)confetti[i].size,  (int)confetti[i].size,
                              Fade(confetti[i].color, alpha));
            }
            EndMode2D();
            DrawPlayerUI(&game);
            DrawBossUI(&boss, VIRTUAL_WIDTH);
            
            int minutes = (int)globalTimer / 60;
            int seconds = (int)globalTimer % 60;
            const char *timeText = TextFormat("%02d:%02d", minutes, seconds);
            int fontSize = 24;
            int textWidth = MeasureText(timeText, fontSize);
            DrawText(timeText, VIRTUAL_WIDTH - textWidth - 30, 20, fontSize, RAYWHITE);
            
            bool hoverPause = CheckCollisionPointRec(virtMouse, pauseBtn);
            DrawRectangleRec(pauseBtn, hoverPause ? LIGHTGRAY : GRAY);
            DrawText("II", (int)(pauseBtn.x + 12), (int)(pauseBtn.y + 8), 24, BLACK);
        }
        if (game.currentState == UPGRADE) {
            DrawUpgradesMenu(&game, VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
        }
        if (game.currentState == MENU) {
            // simple menu background
            DrawText("ZION DEFENSE",
                     VIRTUAL_WIDTH / 2 - MeasureText("ZION DEFENSE", 40) / 2,
                     VIRTUAL_HEIGHT / 2 - 140, 40, SKYBLUE);
            Rectangle startBtn = {VIRTUAL_WIDTH / 2 - 100,
                                  VIRTUAL_HEIGHT / 2 - 60, 200, 40};
            Rectangle boardBtn = {VIRTUAL_WIDTH / 2 - 100,
                                  VIRTUAL_HEIGHT / 2, 200, 40};
            Rectangle settingsBtn = {VIRTUAL_WIDTH / 2 - 100,
                                     VIRTUAL_HEIGHT / 2 + 60, 200, 40};

            bool hoverStart = CheckCollisionPointRec(virtMouse, startBtn);
            DrawRectangleRec(startBtn, hoverStart ? LIGHTGRAY : GRAY);
            DrawText("START", startBtn.x + 65, startBtn.y + 10, 20, BLACK);
            bool hoverBoard = CheckCollisionPointRec(virtMouse, boardBtn);
            DrawRectangleRec(boardBtn, hoverBoard ? LIGHTGRAY : GRAY);
            DrawText("LEADERBOARD", boardBtn.x + 25, boardBtn.y + 10, 20, BLACK);
            bool hoverSet = CheckCollisionPointRec(virtMouse, settingsBtn);
            DrawRectangleRec(settingsBtn, hoverSet ? LIGHTGRAY : GRAY);
            DrawText("SETTINGS", settingsBtn.x + 50, settingsBtn.y + 10, 20,
                     BLACK);

            Rectangle btnLangEN = {30, VIRTUAL_HEIGHT - 70, 60, 40};
            Rectangle btnLangUA = {100, VIRTUAL_HEIGHT - 70, 60, 40};

            bool hoverEN = CheckCollisionPointRec(virtMouse, btnLangEN);
            bool hoverUA = CheckCollisionPointRec(virtMouse, btnLangUA);

            // Кнопка EN
            DrawRectangleRec(btnLangEN, (currentLanguage == 0) ? Fade(SKYBLUE, 0.4f) : (hoverEN ? LIGHTGRAY : GRAY));
            DrawRectangleLinesEx(btnLangEN, 2, (currentLanguage == 0) ? SKYBLUE : DARKGRAY);
            DrawText("EN", btnLangEN.x + 15, btnLangEN.y + 10, 20, (currentLanguage == 0) ? WHITE : BLACK);

            // Кнопка UA
            DrawRectangleRec(btnLangUA, (currentLanguage == 1) ? Fade(SKYBLUE, 0.4f) : (hoverUA ? LIGHTGRAY : GRAY));
            DrawRectangleLinesEx(btnLangUA, 2, (currentLanguage == 1) ? SKYBLUE : DARKGRAY);
            DrawText("UA", btnLangUA.x + 15, btnLangUA.y + 10, 20, (currentLanguage == 1) ? WHITE : BLACK);

            // --- КНОПКА ПРОФІЛЮ (АВТОРИЗАЦІЯ) ---
            Rectangle authBtn = { VIRTUAL_WIDTH - 180, 20, 160, 40 };
            bool hoverAuth = CheckCollisionPointRec(GetVirtualMousePos(), authBtn) && !showAuthWindow;
            DrawRectangleRec(authBtn, hoverAuth ? LIGHTGRAY : GRAY);
            
            // Якщо ім'я є - пишемо його, якщо ні - пишемо LOGIN
            const char* btnText = (strlen(playerName) > 0) ? playerName : "LOGIN";
            DrawText(btnText, authBtn.x + authBtn.width/2 - MeasureText(btnText, 20)/2, authBtn.y + 10, 20, BLACK);

            // --- ВІКНО АВТОРИЗАЦІЇ (СУПЕР-ПАНЕЛЬ) ---
            if (showAuthWindow) {
                // Затемнення фону (не дає відволікатись на інші кнопки)
                DrawRectangle(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, Fade(BLACK, 0.7f));
                
                // Сама панель
                Rectangle authPanel = { VIRTUAL_WIDTH / 2 - 200, VIRTUAL_HEIGHT / 2 - 100, 400, 200 };
                DrawRectangleRec(authPanel, Fade(DARKGRAY, 0.9f));
                DrawRectangleLinesEx(authPanel, 2, SKYBLUE);

                DrawText("ENTER YOUR NAME", authPanel.x + 200 - MeasureText("ENTER YOUR NAME", 20)/2, authPanel.y + 30, 20, SKYBLUE);

                // Біле поле для вводу тексту
                Rectangle textBox = { authPanel.x + 50, authPanel.y + 80, 300, 40 };
                DrawRectangleRec(textBox, LIGHTGRAY);
                DrawRectangleLinesEx(textBox, 2, ((framesCounter/20)%2 == 0) ? SKYBLUE : DARKGRAY);

                DrawText(playerName, textBox.x + 10, textBox.y + 10, 20, BLACK);

                // Курсор, що блимає
                if (((framesCounter/20)%2 == 0) && strlen(playerName) < 15) {
                    DrawText("_", textBox.x + 10 + MeasureText(playerName, 20), textBox.y + 10, 20, SKYBLUE);
                }

                DrawText("Press ENTER to close", authPanel.x + 200 - MeasureText("Press ENTER to close", 16)/2, authPanel.y + 150, 16, GRAY);
            }
        }
        if (game.currentState == LEADERBOARD) {
            DrawText("LEADERBOARD", VIRTUAL_WIDTH / 2 - MeasureText("LEADERBOARD", 40) / 2, 50, 40, SKYBLUE);
            
            int panelWidth = 500;
            int panelHeight = 400;
            int panelX = VIRTUAL_WIDTH / 2 - panelWidth / 2;
            int panelY = 120;

            DrawRectangle(panelX, panelY, panelWidth, panelHeight, Fade(DARKGRAY, 0.8f));
            DrawRectangleLines(panelX, panelY, panelWidth, panelHeight, SKYBLUE);

            if (!recordsLoaded) {
                DrawText("Connecting to server...", VIRTUAL_WIDTH / 2 - 
                    MeasureText("Connecting to server...", 20) / 2, panelY + 180, 20, LIGHTGRAY);
            } else {
                // Заголовки стовпців
                DrawText("RANK", panelX + 30, panelY + 20, 20, LIGHTGRAY);
                DrawText("NAME", panelX + 120, panelY + 20, 20, LIGHTGRAY);
                DrawText("SCORE", panelX + 380, panelY + 20, 20, LIGHTGRAY);
                DrawLine(panelX + 20, panelY + 50, panelX + panelWidth - 20, panelY + 50, SKYBLUE);

                // Виведення 10 рекордів
                for (int i = 0; i < 10; i++) {
                    int rowY = panelY + 70 + i * 30;

                    // Чередування кольорів рядків (зебра) для зручності читання
                    if (i % 2 == 0) DrawRectangle(panelX + 10, rowY - 5, panelWidth - 20, 30, Fade(SKYBLUE, 0.1f));

                    // Створюємо кастомні яскраві кольори для медалей
                    Color silverMedal = (Color){ 170, 190, 210, 255 }; // Яскраве срібло з легким блакитним відтінком
                    Color bronzeMedal = (Color){ 205, 127, 50, 255 };  // Насичена класична бронза
                    // Колір для топ-3 (Золото, Срібло, Бронза)
                    Color rankCol = (i == 0) ? GOLD : (i == 1) ? silverMedal : (i == 2) ? bronzeMedal : RAYWHITE;

                    DrawText(TextFormat("#%d", i + 1), panelX + 40, rowY, 20, rankCol);
                    DrawText(records[i].name, panelX + 120, rowY, 20, RAYWHITE);
                    DrawText(TextFormat("%d", records[i].value), panelX + 380, rowY, 20, SKYBLUE);
                }
            }

            // Кнопка BACK
            Rectangle backBtn = {VIRTUAL_WIDTH / 2 - 100, VIRTUAL_HEIGHT - 80, 200, 40};
            bool hoverBack = CheckCollisionPointRec(virtMouse, backBtn);
            DrawRectangleRec(backBtn, hoverBack ? LIGHTGRAY : GRAY);
            DrawText("BACK", backBtn.x + 75, backBtn.y + 10, 20, BLACK);
        }
        if (game.currentState == SETTINGS) {
            DrawPauseOverlay(&game);
        }
        if (game.currentState == PAUSE) {
            DrawPauseOverlay(&game);
        }
        if (game.currentState == VICTORY_PROMPT) {
            DrawRectangle(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT,
                              Fade(BLACK, 0.8f));
            DrawText("BOSSES DEFEATED!",
                    VIRTUAL_WIDTH / 2 - MeasureText("BOSSES DEFEATED!", 60) / 2,
                    VIRTUAL_HEIGHT / 2 - 150, 60, GOLD);
            DrawText("Do you want to continue in Endless Mode?",
                    VIRTUAL_WIDTH / 2 -
                    MeasureText("Do you want to continue in Endless Mode?", 30) / 2,
                    VIRTUAL_HEIGHT / 2 - 70, 30, LIGHTGRAY);

            Rectangle btnSandbox = {VIRTUAL_WIDTH / 2.0f - 150,
                                    VIRTUAL_HEIGHT / 2.0f, 300, 60};
            Rectangle btnMenu = {VIRTUAL_WIDTH / 2.0f - 150,
                                VIRTUAL_HEIGHT / 2.0f + 80, 300, 60};
            bool hoverS = CheckCollisionPointRec(GetMousePosition(), btnSandbox);
            DrawRectangleRec(btnSandbox, hoverS ? GREEN : DARKGREEN);
            DrawText("CONTINUE (SANDBOX)", btnSandbox.x + 10, btnSandbox.y + 15, 25, BLACK);
            bool hoverM = CheckCollisionPointRec(GetMousePosition(), btnMenu);
            DrawRectangleRec(btnMenu, hoverM ? LIGHTGRAY : GRAY);
            DrawText("MAIN MENU", btnMenu.x + 80, btnMenu.y + 15, 25, BLACK);
        }
        if (game.currentState == GAME_OVER) {
            // 1. Темна віньєтка та напівпрозорий фон
            DrawRectangleGradientV(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT,
                                    Fade(BLANK, 0.0f), Fade(MAROON, 0.9f));
            DrawRectangle(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT,
                            Fade(BLACK, 0.6f));
            int textX = VIRTUAL_WIDTH / 2 - MeasureText("GAME OVER", 80) / 2;
            int textY = VIRTUAL_HEIGHT / 2 - 150;
            // 2. Ефект Глітчу (з ймовірністю 20% текст "двоїться" червоним
            // та блакитним)
            if (GetRandomValue(0, 100) > 80) {
                DrawText("GAME OVER", textX + GetRandomValue(-6, 6),
                         textY + GetRandomValue(-6, 6), 80, RED);
                DrawText("GAME OVER", textX + GetRandomValue(-6, 6),
                         textY + GetRandomValue(-6, 6), 80, SKYBLUE);
            }
            DrawText("GAME OVER", textX, textY, 80, WHITE);

            // 3. Час виживання
            int m = (int)globalTimer / 60;
            int s = (int)globalTimer % 60;
            const char *timeText = TextFormat("Time Survived: %02d:%02d", m, s);
            DrawText(timeText,
                     VIRTUAL_WIDTH / 2 - MeasureText(timeText, 30) / 2,
                     VIRTUAL_HEIGHT / 2 - 50, 30, LIGHTGRAY);

            // 4. Кнопки (Спробувати ще раз / Меню)
            Rectangle btnRestart = {VIRTUAL_WIDTH / 2.0f - 150,
                                    VIRTUAL_HEIGHT / 2.0f + 50, 300, 60};
            Rectangle btnMenu = {VIRTUAL_WIDTH / 2.0f - 150,
                                 VIRTUAL_HEIGHT / 2.0f + 130, 300, 60};

            bool hoverR =
                CheckCollisionPointRec(GetMousePosition(), btnRestart);
            DrawRectangleRec(btnRestart, hoverR ? LIGHTGRAY : GRAY);
            DrawText("TRY AGAIN", btnRestart.x + 80, btnRestart.y + 15, 25,
                 BLACK);

            bool hoverM =
                CheckCollisionPointRec(GetMousePosition(), btnMenu);
            DrawRectangleRec(btnMenu, hoverM ? LIGHTGRAY : GRAY);
            DrawText("MAIN MENU", btnMenu.x + 80, btnMenu.y + 15, 25,
                     BLACK);
        }
        EndTextureMode();
        BeginDrawing();
        ClearBackground(BLACK);
        {
            int sw = GetScreenWidth();
            int sh = GetScreenHeight();
            float scale = fminf((float)sw / VIRTUAL_WIDTH, (float)sh / VIRTUAL_HEIGHT);
            int vw = (int)(VIRTUAL_WIDTH  * scale);
            int vh = (int)(VIRTUAL_HEIGHT * scale);
            int vx = (sw - vw) / 2;
            int vy = (sh - vh) / 2;
        
            Rectangle src = { 0, 0, (float)VIRTUAL_WIDTH, -(float)VIRTUAL_HEIGHT };
            Rectangle dst = { (float)vx, (float)vy, (float)vw, (float)vh };
            DrawTexturePro(game.renderTarget.texture, src, dst,
                           (Vector2){0, 0}, 0.0f, WHITE);
        }
        EndDrawing();
    }
    UnloadTexture(player->texture);
    UnloadTexture(game.muzzleFlashTex);
    UnloadTexture(game.renderTarget.texture);

    UnloadTexture(boss.faceTex);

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
