#include "shells.h"
#include "game.h"
#include <math.h>

void SpawnShell(Game *game, Vector2 gunPos, Vector2 aimDir)
{
    for (int i = 0; i < MAX_SHELLS; i++)
    {
        if (!game->shells[i].active)
        {
            if (Vector2Length(aimDir) < 0.01f) return;
            aimDir = Vector2Normalize(aimDir);

            // Смещение назад от центра башни
            float backOffset = 20.0f;
            Vector2 backDir = Vector2Scale(aimDir, -1.0f);

            Vector2 spawnPos = Vector2Add(
                gunPos,
                Vector2Scale(backDir, backOffset)
            );

            // разброс
            float spread = GetRandomValue(-75, 75) * DEG2RAD;
            backDir = Vector2Rotate(backDir, spread);

            // Начальная скорость (+-75)
            float ejectSpeed = (300 - GetRandomValue(0, 75));

            game->shells[i].pos = spawnPos;
            game->shells[i].vel = Vector2Scale(backDir, ejectSpeed);

            game->shells[i].rotation = GetRandomValue(0, 360);
            game->shells[i].rotSpeed = GetRandomValue(-360, 360);

            game->shells[i].life = 1.75f;
            game->shells[i].active = true;

            break;
        }
    }
}

void UpdateShells(Game *game, float dt)
{
    for (int i = 0; i < MAX_SHELLS; i++)
    {
        Shell *s = &game->shells[i];
        if (!s->active) continue;

        s->life -= dt;
        if (s->life <= 0.0f)
        {
            s->active = false;
            continue;
        }

        // Движение
        s->pos = Vector2Add(s->pos, Vector2Scale(s->vel, dt));

        // Сильное трение (чтобы не улетали далеко)
        s->vel = Vector2Scale(s->vel, 0.85f);

        // Полная остановка
        if (Vector2Length(s->vel) < 5.0f)
        {
            s->vel = (Vector2){0, 0};
            s->rotSpeed = 0;
        }

        s->rotation += s->rotSpeed * dt;
    }
}

void DrawShells(Game *game)
{
    for (int i = 0; i < MAX_SHELLS; i++)
    {
        Shell *s = &game->shells[i];
        if (!s->active) continue;

        float alpha = s->life / 3.0f;

        DrawRectanglePro(
            (Rectangle){s->pos.x, s->pos.y, 10, 5},
            (Vector2){3, 1.5f},
            s->rotation,
            Fade(WHITE, alpha)
        );
    }
}

