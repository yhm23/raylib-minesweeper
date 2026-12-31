/* raylib 程序入口与界面层。
 * M8：在完整鼠标 / 键盘交互之上接入最佳用时存档：启动时从 data/best_times.txt
 * 读取三个难度的历史纪录，胜利且刷新纪录时写回文件；文件缺失或损坏时
 * 按“暂无纪录”继续游戏，写盘失败也不会崩溃。
 * 业务规则全部委托给 game / minefield / score 模块，界面层只负责输入与绘制。 */
#include "game.h"
#include "raylib.h"
#include "score.h"

#include <stdbool.h>
#include <stdio.h>
#include <time.h>

#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 760
#define BOARD_AREA_X 40
#define BOARD_AREA_Y 162
#define BOARD_AREA_WIDTH 920
#define BOARD_AREA_HEIGHT 508
#define BOARD_MAX_TILE_SIZE 44

/* 最佳用时存档文件路径：相对仓库根目录，所以要在仓库根目录启动程序。 */
#define BEST_TIMES_PATH "data/best_times.txt"

static const Color COLOR_BACKGROUND = { 14, 17, 25, 255 };
static const Color COLOR_PANEL = { 25, 30, 43, 255 };
static const Color COLOR_PANEL_EDGE = { 48, 58, 80, 255 };
static const Color COLOR_BOARD_BACK = { 9, 12, 19, 255 };
static const Color COLOR_BOARD_SHADOW = { 5, 7, 13, 255 };
static const Color COLOR_TEXT = { 238, 242, 248, 255 };
static const Color COLOR_MUTED = { 138, 150, 174, 255 };
static const Color COLOR_ACCENT = { 247, 193, 72, 255 };
static const Color COLOR_TILE_LIGHT = { 188, 198, 216, 255 };
static const Color COLOR_TILE_HIGHLIGHT = { 225, 232, 244, 255 };
static const Color COLOR_TILE_SHADOW = { 103, 117, 143, 255 };
static const Color COLOR_TILE_REVEALED = { 34, 41, 56, 255 };
static const Color COLOR_TILE_REVEALED_EDGE = { 49, 59, 80, 255 };
static const Color COLOR_TILE_MINE = { 158, 63, 72, 255 };
static const Color COLOR_MINE = { 19, 21, 29, 255 };
static const Color COLOR_MINE_GLINT = { 245, 223, 198, 255 };
static const Color COLOR_FLAG = { 238, 79, 87, 255 };
static const Color COLOR_FLAG_DARK = { 117, 37, 48, 255 };

/* 棋盘在窗口中的像素布局，全部由棋盘尺寸计算得出。 */
typedef struct BoardLayout {
    int tile_size;
    int x;
    int y;
    int width;
    int height;
} BoardLayout;

static int MinInt(int a, int b)
{
    return a < b ? a : b;
}

static BoardLayout CalculateBoardLayout(const Board *board)
{
    BoardLayout layout = { 0, 0, 0, 0, 0 };
    int width_limit;
    int height_limit;

    if (board == NULL || board->rows <= 0 || board->cols <= 0) {
        return layout;
    }

    width_limit = BOARD_AREA_WIDTH / board->cols;
    height_limit = BOARD_AREA_HEIGHT / board->rows;
    layout.tile_size = MinInt(BOARD_MAX_TILE_SIZE,
                              MinInt(width_limit, height_limit));
    if (layout.tile_size < 1) {
        layout.tile_size = 1;
    }

    layout.width = board->cols * layout.tile_size;
    layout.height = board->rows * layout.tile_size;
    layout.x = BOARD_AREA_X + (BOARD_AREA_WIDTH - layout.width) / 2;
    layout.y = BOARD_AREA_Y + (BOARD_AREA_HEIGHT - layout.height) / 2;
    return layout;
}

static void DrawCenteredText(const char *text, int x, int y, int width,
                             int height, int font_size, Color color)
{
    int text_width = MeasureText(text, font_size);

    DrawText(text, x + (width - text_width) / 2,
             y + (height - font_size) / 2, font_size, color);
}

static Color NumberColor(unsigned char number)
{
    switch (number) {
    case 1:
        return (Color){ 82, 146, 255, 255 };
    case 2:
        return (Color){ 63, 184, 116, 255 };
    case 3:
        return (Color){ 246, 99, 104, 255 };
    case 4:
        return (Color){ 170, 128, 255, 255 };
    case 5:
        return (Color){ 242, 163, 76, 255 };
    case 6:
        return (Color){ 48, 191, 191, 255 };
    case 7:
        return (Color){ 231, 235, 244, 255 };
    case 8:
        return (Color){ 164, 173, 190, 255 };
    default:
        return COLOR_TEXT;
    }
}

static void DrawFlagIcon(Rectangle tile)
{
    float pole_x = tile.x + tile.width * 0.47f;
    float pole_top = tile.y + tile.height * 0.22f;
    float pole_bottom = tile.y + tile.height * 0.73f;
    float flag_width = tile.width * 0.29f;
    float flag_height = tile.height * 0.31f;
    Vector2 top = { pole_x + 1.0f, pole_top };
    Vector2 right = { pole_x + flag_width, pole_top + flag_height * 0.5f };
    Vector2 bottom = { pole_x + 1.0f, pole_top + flag_height };

    DrawRectangle((int)pole_x - 1, (int)pole_top, 3,
                  (int)(pole_bottom - pole_top), COLOR_FLAG_DARK);
    DrawTriangle(top, bottom, right, COLOR_FLAG);
    DrawRectangle((int)(tile.x + tile.width * 0.27f), (int)pole_bottom - 2,
                  (int)(tile.width * 0.46f), 4, COLOR_FLAG_DARK);
}

static void DrawMineIcon(Rectangle tile)
{
    float center_x = tile.x + tile.width * 0.5f;
    float center_y = tile.y + tile.height * 0.5f;
    float radius = tile.width * 0.22f;
    float spike = radius * 1.38f;
    Vector2 center = { center_x, center_y };
    Vector2 glint = { center_x - radius * 0.30f, center_y - radius * 0.30f };

    DrawRectangle((int)(center_x - spike), (int)center_y - 1,
                  (int)(spike * 2.0f), 3, COLOR_MINE);
    DrawRectangle((int)center_x - 1, (int)(center_y - spike), 3,
                  (int)(spike * 2.0f), COLOR_MINE);
    DrawCircleV(center, radius, COLOR_MINE);
    DrawCircleV(glint, radius * 0.24f, COLOR_MINE_GLINT);
}

static void DrawCell(const Cell *cell, Rectangle tile)
{
    Rectangle face = { tile.x + 1.0f, tile.y + 1.0f,
                       tile.width - 2.0f, tile.height - 2.0f };
    int size = (int)tile.width;

    if (cell->revealed) {
        Color base_color = cell->has_mine ? COLOR_TILE_MINE
                                          : COLOR_TILE_REVEALED;

        DrawRectangleRounded(face, 0.10f, 4, base_color);
        DrawRectangleLinesEx(face, 1.0f, COLOR_TILE_REVEALED_EDGE);
        if (cell->has_mine) {
            DrawMineIcon(tile);
        } else if (cell->adjacent_mines > 0) {
            char digit[2];
            int font_size = (int)(tile.width * 0.58f);
            int text_width;

            digit[0] = (char)('0' + cell->adjacent_mines);
            digit[1] = '\0';
            if (font_size < 12) {
                font_size = 12;
            }
            text_width = MeasureText(digit, font_size);
            DrawText(digit,
                     (int)(tile.x + (tile.width - (float)text_width) * 0.5f),
                     (int)(tile.y + (tile.height - (float)font_size) * 0.5f),
                     font_size, NumberColor(cell->adjacent_mines));
        }
        return;
    }

    DrawRectangleRounded(face, 0.16f, 4, COLOR_TILE_LIGHT);
    if (size >= 24) {
        int px = (int)face.x;
        int py = (int)face.y;
        int fw = (int)face.width;
        int fh = (int)face.height;
        int bevel = 3;
        int thickness = size >= 34 ? 3 : 2;

        DrawRectangle(px + bevel, py + bevel, fw - bevel * 2, thickness,
                      COLOR_TILE_HIGHLIGHT);
        DrawRectangle(px + bevel, py + bevel, thickness, fh - bevel * 2,
                      COLOR_TILE_HIGHLIGHT);
        DrawRectangle(px + bevel, py + fh - bevel - thickness,
                      fw - bevel * 2, thickness, COLOR_TILE_SHADOW);
        DrawRectangle(px + fw - bevel - thickness, py + bevel, thickness,
                      fh - bevel * 2, COLOR_TILE_SHADOW);
    }

    if (cell->flagged) {
        DrawFlagIcon(tile);
    }
}

static void DrawBoard(const Game *game, const BoardLayout *layout)
{
    Rectangle shadow = { (float)(layout->x + 6), (float)(layout->y + 8),
                         (float)layout->width, (float)layout->height };
    Rectangle frame = { (float)(layout->x - 4), (float)(layout->y - 4),
                        (float)(layout->width + 8),
                        (float)(layout->height + 8) };
    Rectangle well = { (float)(layout->x - 2), (float)(layout->y - 2),
                       (float)(layout->width + 4),
                       (float)(layout->height + 4) };
    int row;
    int col;

    DrawRectangleRounded(shadow, 0.02f, 6, COLOR_BOARD_SHADOW);
    DrawRectangleRounded(frame, 0.025f, 6, COLOR_PANEL_EDGE);
    DrawRectangleRec(well, COLOR_BOARD_BACK);

    for (row = 0; row < game->board.rows; row++) {
        for (col = 0; col < game->board.cols; col++) {
            Rectangle tile = {
                (float)(layout->x + col * layout->tile_size),
                (float)(layout->y + row * layout->tile_size),
                (float)layout->tile_size,
                (float)layout->tile_size
            };

            DrawCell(&game->board.cells[row][col], tile);
        }
    }
}

static Rectangle DifficultyTabRect(int index)
{
    static const int TAB_WIDTHS[DIFFICULTY_COUNT] = { 132, 166, 112 };
    const int gap = 8;
    int total_width = 0;
    int x;
    int i;

    if (index < 0 || index >= (int)DIFFICULTY_COUNT) {
        return (Rectangle){ 0.0f, 0.0f, 0.0f, 0.0f };
    }

    for (i = 0; i < (int)DIFFICULTY_COUNT; i++) {
        total_width += TAB_WIDTHS[i];
        if (i > 0) {
            total_width += gap;
        }
    }

    x = WINDOW_WIDTH - 32 - total_width;
    for (i = 0; i < index; i++) {
        x += TAB_WIDTHS[i] + gap;
    }
    return (Rectangle){ (float)x, 23.0f, (float)TAB_WIDTHS[index], 40.0f };
}

static void DrawHeader(const Game *game)
{
    Vector2 mouse = GetMousePosition();
    int i;

    DrawRectangle(32, 24, 6, 34, COLOR_ACCENT);
    DrawText("MINESWEEPER", 50, 23, 32, COLOR_TEXT);

    for (i = 0; i < (int)DIFFICULTY_COUNT; i++) {
        const DifficultyConfig *config = GameDifficultyConfig((Difficulty)i);
        Rectangle tab = DifficultyTabRect(i);
        Color fill = COLOR_PANEL;
        Color border = COLOR_PANEL_EDGE;
        Color label_color = COLOR_MUTED;
        char label[40];

        if (config == NULL) {
            continue;
        }

        if ((int)game->difficulty == i) {
            fill = COLOR_ACCENT;
            border = COLOR_ACCENT;
            label_color = COLOR_BOARD_BACK;
        } else if (CheckCollisionPointRec(mouse, tab)) {
            fill = (Color){ 32, 39, 56, 255 };
            border = COLOR_TILE_SHADOW;
            label_color = COLOR_TEXT;
        }

        snprintf(label, sizeof(label), "%d %s", i + 1, config->name);
        DrawRectangleRounded(tab, 0.32f, 8, fill);
        DrawRectangleLinesEx(tab, (int)game->difficulty == i ? 2.0f : 1.0f,
                             border);
        DrawCenteredText(label, (int)tab.x, (int)tab.y, (int)tab.width,
                         (int)tab.height, 17, label_color);
    }
}

static double CurrentBestTime(const Game *game)
{
    int index = (int)game->difficulty;

    if (index < 0 || index >= (int)DIFFICULTY_COUNT) {
        return 0.0;
    }
    return game->best_seconds[index];
}

static void DrawHud(const Game *game)
{
    static const char *LABELS[4] = { "MINES", "FLAGS", "TIME", "BEST" };
    char values[4][24];
    double best = CurrentBestTime(game);
    int gap = 12;
    int start_x = 32;
    int top = 78;
    int height = 68;
    int card_width = (WINDOW_WIDTH - start_x * 2 - gap * 3) / 4;
    int i;

    snprintf(values[0], sizeof(values[0]), "%d",
             BoardRemainingMines(&game->board));
    snprintf(values[1], sizeof(values[1]), "%d",
             game->board.flagged_count);
    snprintf(values[2], sizeof(values[2]), "%.1fs", game->elapsed_seconds);
    if (best > 0.0) {
        snprintf(values[3], sizeof(values[3]), "%.1fs", best);
    } else {
        snprintf(values[3], sizeof(values[3]), "--");
    }

    for (i = 0; i < 4; i++) {
        int x = start_x + i * (card_width + gap);
        Rectangle card = { (float)x, (float)top, (float)card_width,
                           (float)height };
        Color value_color = (i == 2 && game->status == GAME_STATUS_PLAYING)
                                ? COLOR_ACCENT
                                : COLOR_TEXT;

        DrawRectangleRounded(card, 0.18f, 8, COLOR_PANEL);
        DrawRectangleLinesEx(card, 1.0f, COLOR_PANEL_EDGE);
        DrawText(LABELS[i], x + 16, top + 10, 14, COLOR_MUTED);
        DrawText(values[i], x + 16, top + 31, 26, value_color);
    }
}

static void DrawFooter(void)
{
    const char *hint =
        "Left click: reveal  |  Right click: flag  |  R: restart  |  "
        "1-3: difficulty  |  Esc: quit";
    int max_width = WINDOW_WIDTH - 64;
    int font_size = 18;
    int hint_width = MeasureText(hint, font_size);

    if (hint_width > max_width && hint_width > 0) {
        font_size = font_size * max_width / hint_width;
        if (font_size < 14) {
            font_size = 14;
        }
    }

    DrawRectangle(32, 688, WINDOW_WIDTH - 64, 1, COLOR_PANEL_EDGE);
    DrawCenteredText(hint, 32, 700, WINDOW_WIDTH - 64, 36, font_size,
                     COLOR_MUTED);
}

static void DrawEndOverlay(const Game *game, const BoardLayout *layout)
{
    const char *title;
    Color title_color;
    Rectangle scrim;
    Rectangle panel;
    int panel_width;
    int panel_height = 138;
    int panel_x;
    int panel_y;
    int title_font = 42;
    int title_width;
    int max_title_width;

    if (game->status != GAME_STATUS_WON &&
        game->status != GAME_STATUS_LOST) {
        return;
    }

    if (game->status == GAME_STATUS_WON) {
        title = "YOU WIN!";
        title_color = COLOR_ACCENT;
    } else {
        title = "BOOM! GAME OVER";
        title_color = COLOR_FLAG;
    }

    scrim = (Rectangle){ (float)layout->x, (float)layout->y,
                         (float)layout->width, (float)layout->height };
    DrawRectangleRec(scrim, (Color){ 9, 12, 19, 120 });

    panel_width = MinInt(540, layout->width - 28);
    if (panel_width < 300) {
        panel_width = 300;
    }
    panel_x = layout->x + (layout->width - panel_width) / 2;
    panel_y = layout->y + (layout->height - panel_height) / 2;
    panel = (Rectangle){ (float)panel_x, (float)panel_y,
                         (float)panel_width, (float)panel_height };

    DrawRectangleRounded(panel, 0.14f, 10, (Color){ 25, 30, 43, 245 });
    DrawRectangleLinesEx(panel, 2.0f, title_color);

    title_width = MeasureText(title, title_font);
    max_title_width = panel_width - 32;
    if (title_width > max_title_width && title_width > 0) {
        title_font = title_font * max_title_width / title_width;
        if (title_font < 24) {
            title_font = 24;
        }
    }

    DrawCenteredText(title, panel_x, panel_y + 16, panel_width, 54,
                     title_font, title_color);
    DrawCenteredText("Press R to play again", panel_x, panel_y + 78,
                     panel_width, 34, 20, COLOR_TEXT);
}

static void HandleKeyboardInput(Game *game)
{
    if (IsKeyPressed(KEY_R)) {
        GameRestart(game);
        return;
    }
    if (IsKeyPressed(KEY_ONE)) {
        (void)GameSetDifficulty(game, DIFFICULTY_BEGINNER);
    } else if (IsKeyPressed(KEY_TWO)) {
        (void)GameSetDifficulty(game, DIFFICULTY_INTERMEDIATE);
    } else if (IsKeyPressed(KEY_THREE)) {
        (void)GameSetDifficulty(game, DIFFICULTY_EXPERT);
    }
}

static void HandleDifficultyClick(Game *game)
{
    Vector2 mouse;
    int i;

    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        return;
    }

    mouse = GetMousePosition();
    for (i = 0; i < (int)DIFFICULTY_COUNT; i++) {
        if (CheckCollisionPointRec(mouse, DifficultyTabRect(i))) {
            (void)GameSetDifficulty(game, (Difficulty)i);
            return;
        }
    }
}

static bool HandleBoardInput(Game *game, const BoardLayout *layout)
{
    bool left_pressed;
    bool right_pressed;
    Vector2 mouse;
    int col;
    int row;
    int difficulty_index;
    double previous_best;
    RevealOutcome outcome;

    left_pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    right_pressed = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
    if (layout->tile_size <= 0 || (!left_pressed && !right_pressed)) {
        return false;
    }

    mouse = GetMousePosition();
    if (mouse.x < (float)layout->x || mouse.y < (float)layout->y ||
        mouse.x >= (float)(layout->x + layout->width) ||
        mouse.y >= (float)(layout->y + layout->height)) {
        return false;
    }

    col = (int)((mouse.x - (float)layout->x) /
                (float)layout->tile_size);
    row = (int)((mouse.y - (float)layout->y) /
                (float)layout->tile_size);
    if (left_pressed) {
        /* GameRevealCell 胜利时会比较并更新最佳用时，
         * 比较前后两个值就知道这一下是不是刷新了纪录。 */
        difficulty_index = (int)game->difficulty;
        previous_best = game->best_seconds[difficulty_index];
        outcome = GameRevealCell(game, row, col);
        if (outcome == REVEAL_OUTCOME_SAFE &&
            game->status == GAME_STATUS_WON &&
            game->best_seconds[difficulty_index] != previous_best) {
            return true;
        }
    } else if (right_pressed) {
        (void)GameToggleFlag(game, row, col);
    }
    return false;
}

int main(void)
{
    const int screen_width = WINDOW_WIDTH;
    const int screen_height = WINDOW_HEIGHT;
    Game game;

    GameInit(&game, DIFFICULTY_BEGINNER, (unsigned int)time(NULL));
    /* 启动时读回三个难度的历史最佳用时；文件不存在或内容损坏时保持全 0，
     * 界面上 BEST 显示 "--"，其余功能不受影响。 */
    (void)LoadBestTimes(BEST_TIMES_PATH, game.best_seconds);

    InitWindow(screen_width, screen_height,
               "C Programming Final Project - Minesweeper");
    SetTargetFPS(60);
    SetExitKey(KEY_ESCAPE);

    while (!WindowShouldClose()) {
        BoardLayout layout;
        bool best_time_updated;

        HandleKeyboardInput(&game);
        HandleDifficultyClick(&game);
        layout = CalculateBoardLayout(&game.board);
        best_time_updated = HandleBoardInput(&game, &layout);
        GameUpdate(&game, (double)GetFrameTime());
        if (best_time_updated) {
            /* 写盘失败（例如 data/ 目录不存在）只忽略返回值：新纪录已经
             * 保存在 game.best_seconds 里，本局内照常生效，也不会崩溃。 */
            (void)SaveBestTimes(BEST_TIMES_PATH, game.best_seconds);
        }

        BeginDrawing();
        ClearBackground(COLOR_BACKGROUND);
        DrawHeader(&game);
        DrawHud(&game);
        DrawBoard(&game, &layout);
        DrawEndOverlay(&game, &layout);
        DrawFooter();
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
