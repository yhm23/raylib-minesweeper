/* TODO(STUDENT): 这是一个完整的贪吃蛇示例，可作为期末项目的参考。
 * 期末项目请在你自己的仓库中重写或改造它：
 *   1. 保留 raylib 的主循环骨架；
 *   2. 用结构体、数组和指针组织核心数据；
 *   3. 把业务逻辑拆分到 src/snake.c、src/game.c 等模块；
 *   4. 需要保存数据时，参考 src/score.c 的文件读写写法。
 *
 * 具体要求见 docs/ASSIGNMENT.md，操作步骤见 docs/STUDENT_GUIDE.md。
 */
#include "raylib.h"
#include "game.h"
#include "score.h"

#include <stdlib.h>
#include <time.h>

/* 窗口与棋盘尺寸：30 x 20 个格子，每格 24 像素。 */
#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 600
#define GRID_COLS 30
#define GRID_ROWS 20
#define CELL_SIZE 24
#define GRID_WIDTH (GRID_COLS * CELL_SIZE)
#define GRID_HEIGHT (GRID_ROWS * CELL_SIZE)
#define GRID_X ((SCREEN_WIDTH - GRID_WIDTH) / 2)
#define GRID_Y 96

/* 最高分文件路径。相对路径以运行程序时的当前目录为准，
 * 因此必须在项目根目录运行，data/ 才能被找到。 */
#define DATA_PATH "data/best_score.txt"

/* 把棋盘坐标转换为带内边距的屏幕矩形。 */
static Rectangle CellRect(Point p)
{
    return (Rectangle){
        (float)(GRID_X + p.x * CELL_SIZE + 2),
        (float)(GRID_Y + p.y * CELL_SIZE + 2),
        (float)(CELL_SIZE - 4),
        (float)(CELL_SIZE - 4)
    };
}

/* 读取键盘输入，并根据当前状态开始、暂停或重开游戏。 */
static void HandleInput(Game *game)
{
    if (IsKeyPressed(KEY_R)) {
        bool was_ready = (game->state == GAME_STATE_READY);
        GameReset(game);
        if (!was_ready) GameStart(game);
        return;
    }

    bool start = IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER);
    bool up = IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W);
    bool down = IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S);
    bool left = IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A);
    bool right = IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D);

    switch (game->state) {
    case GAME_STATE_READY:
        if (start) {
            GameStart(game);
        } else if (up || down || left || right) {
            if (up) (void)GameSetDirection(game, DIR_UP);
            else if (down) (void)GameSetDirection(game, DIR_DOWN);
            else if (left) (void)GameSetDirection(game, DIR_LEFT);
            else (void)GameSetDirection(game, DIR_RIGHT);
            GameStart(game);
        }
        break;

    case GAME_STATE_PLAYING:
        if (up) (void)GameSetDirection(game, DIR_UP);
        else if (down) (void)GameSetDirection(game, DIR_DOWN);
        else if (left) (void)GameSetDirection(game, DIR_LEFT);
        else if (right) (void)GameSetDirection(game, DIR_RIGHT);
        if (start) GameTogglePause(game);
        break;

    case GAME_STATE_PAUSED:
        if (start) GameTogglePause(game);
        break;

    case GAME_STATE_OVER:
    case GAME_STATE_WON:
        if (start) {
            GameReset(game);
            GameStart(game);
        }
        break;
    }
}

/* 在屏幕水平居中绘制一行文字。 */
static void DrawCenteredText(const char *text, int y, int size, Color color)
{
    int width = MeasureText(text, size);
    DrawText(text, (SCREEN_WIDTH - width) / 2, y, size, color);
}

/* 在棋盘区域绘制半透明遮罩和提示文字。 */
static void DrawOverlay(const char *title, const char *subtitle, Color color)
{
    DrawRectangle(GRID_X, GRID_Y, GRID_WIDTH, GRID_HEIGHT, (Color){8, 12, 18, 150});
    DrawCenteredText(title, GRID_Y + GRID_HEIGHT / 2 - 46, 38, color);
    DrawCenteredText(subtitle, GRID_Y + GRID_HEIGHT / 2 + 8, 18, LIGHTGRAY);
}

/* 绘制棋盘背景、边框和网格线。 */
static void DrawBoard(void)
{
    DrawRectangle(GRID_X - 2, GRID_Y - 2, GRID_WIDTH + 4, GRID_HEIGHT + 4,
                  (Color){70, 90, 110, 255});
    DrawRectangle(GRID_X, GRID_Y, GRID_WIDTH, GRID_HEIGHT,
                  (Color){24, 32, 42, 255});

    for (int x = 1; x < GRID_COLS; x++) {
        DrawRectangle(GRID_X + x * CELL_SIZE, GRID_Y, 1, GRID_HEIGHT,
                      (Color){255, 255, 255, 10});
    }
    for (int y = 1; y < GRID_ROWS; y++) {
        DrawRectangle(GRID_X, GRID_Y + y * CELL_SIZE, GRID_WIDTH, 1,
                      (Color){255, 255, 255, 10});
    }
}

/* 从蛇尾画到蛇头，让蛇头显示在最上层。 */
static void DrawSnake(const Snake *snake)
{
    for (int i = snake->length - 1; i >= 0; i--) {
        Color color;
        if (i == 0) {
            color = (Color){150, 245, 170, 255};
        } else {
            int shade = 210 - (i * 90) / (snake->length > 1 ? snake->length - 1 : 1);
            color = (Color){45, (unsigned char)shade, 95, 255};
        }
        DrawRectangleRounded(CellRect(snake->body[i]), 0.28f, 6, color);
    }
}

/* 绘制带轻微呼吸效果的食物。 */
static void DrawFood(const Game *game)
{
    if (game->food.x < 0) return;

    Vector2 center = {
        (float)(GRID_X + game->food.x * CELL_SIZE + CELL_SIZE / 2),
        (float)(GRID_Y + game->food.y * CELL_SIZE + CELL_SIZE / 2)
    };
    float pulse = 1.0f + 0.08f * (float)((int)(GetTime() * 5.0) % 2);

    DrawCircleV(center, CELL_SIZE * 0.36f * pulse, (Color){255, 80, 80, 55});
    DrawCircleV(center, CELL_SIZE * 0.26f, (Color){255, 105, 95, 255});
    DrawCircleV(center, CELL_SIZE * 0.09f, (Color){255, 220, 210, 255});
}

/* 绘制顶部和底部的状态信息。 */
static void DrawHud(const Game *game)
{
    DrawText("SNAKE", 20, 14, 30, (Color){150, 245, 170, 255});
    DrawText(TextFormat("Score  %d", game->score), 20, 52, 20, RAYWHITE);
    DrawText(TextFormat("Best   %d", game->best_score), 20, 76, 20, LIGHTGRAY);

    const char *level = TextFormat("Level  %d", GameLevel(game));
    DrawText(level, SCREEN_WIDTH - MeasureText(level, 20) - 20, 52, 20, RAYWHITE);
    DrawText("SPACE start/pause   R restart   ESC quit",
             20, SCREEN_HEIGHT - 20, 16, GRAY);
}

/* 每帧绘制一次；所有 Draw* 调用都在 BeginDrawing/EndDrawing 之间。 */
static void DrawGame(const Game *game)
{
    BeginDrawing();
    ClearBackground((Color){12, 17, 24, 255});

    DrawRectangle(0, 0, SCREEN_WIDTH, GRID_Y, (Color){16, 23, 31, 255});
    DrawRectangle(0, GRID_Y + GRID_HEIGHT, SCREEN_WIDTH,
                  SCREEN_HEIGHT - (GRID_Y + GRID_HEIGHT), (Color){16, 23, 31, 255});

    DrawHud(game);
    DrawBoard();
    DrawFood(game);
    DrawSnake(&game->snake);

    switch (game->state) {
    case GAME_STATE_READY:
        DrawOverlay("SNAKE", "Press SPACE or an arrow key to start",
                    (Color){150, 245, 170, 255});
        break;
    case GAME_STATE_PAUSED:
        DrawOverlay("PAUSED", "Press SPACE to resume",
                    (Color){255, 220, 120, 255});
        break;
    case GAME_STATE_OVER:
        DrawOverlay("GAME OVER", "Press SPACE to restart",
                    (Color){255, 120, 110, 255});
        break;
    case GAME_STATE_WON:
        DrawOverlay("YOU WIN", "Press SPACE to restart",
                    (Color){150, 245, 170, 255});
        break;
    case GAME_STATE_PLAYING:
        break;
    }

    EndDrawing();
}

int main(void)
{
    Game game;
    float timer = 0.0f;

    srand((unsigned int)time(NULL));
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "C Programming Final Project - Snake");
    SetTargetFPS(60);

    GameInit(&game, GRID_COLS, GRID_ROWS, LoadBestScore(DATA_PATH));

    while (!WindowShouldClose()) {
        HandleInput(&game);

        /* 限制单帧步长，避免窗口卡顿后一次追太多步。 */
        float dt = GetFrameTime();
        if (dt > 0.25f) dt = 0.25f;

        if (game.state == GAME_STATE_PLAYING) {
            timer += dt;
            float interval = GameStepInterval(&game);
            while (timer >= interval && game.state == GAME_STATE_PLAYING) {
                timer -= interval;
                (void)GameStep(&game);

                if (game.score > game.best_score) {
                    game.best_score = game.score;
                    (void)SaveBestScore(DATA_PATH, game.best_score);
                }
                interval = GameStepInterval(&game);
            }
        } else {
            timer = 0.0f;
        }

        DrawGame(&game);
    }

    CloseWindow();
    return 0;
}
