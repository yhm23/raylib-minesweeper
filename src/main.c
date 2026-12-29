/* raylib 程序入口。
 * 当前阶段：minefield 棋盘模块已完成基础部分，游戏界面将在后续提交中实现，
 * 这里先保留一个可运行的最小窗口，保证项目始终可以编译和启动。 */
#include "raylib.h"

int main(void)
{
    const int screen_width = 1000;
    const int screen_height = 760;

    InitWindow(screen_width, screen_height,
               "C Programming Final Project - Minesweeper");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground((Color){ 22, 24, 30, 255 });
        DrawText("MINESWEEPER", 80, 96, 56, RAYWHITE);
        DrawText("Core minefield module is ready. Game interface coming in later commits.",
                 80, 172, 20, (Color){ 160, 168, 184, 255 });
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
