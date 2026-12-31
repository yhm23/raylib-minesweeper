/* raylib 程序入口与界面层。
 * M6：窗口、居中自适应棋盘、格子绘制、HUD、左键翻开与操作提示。
 * 业务规则全部委托给 game / minefield 模块，界面层只负责输入与绘制。 */
#include "game.h"
#include "raylib.h"

#include <stdio.h>
#include <time.h>

#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 760
#define BOARD_AREA_X 40
#define BOARD_AREA_Y 162
#define BOARD_AREA_WIDTH 920
#define BOARD_AREA_HEIGHT 508
#define BOARD_MAX_TILE_SIZE 44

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

static void DrawHeader(const Game *game)
{
    const DifficultyConfig *config = GameDifficultyConfig(game->difficulty);
    char summary[64];

    DrawRectangle(32, 24, 6, 34, COLOR_ACCENT);
    DrawText("MINESWEEPER", 50, 23, 32, COLOR_TEXT);

    if (config != NULL) {
        int summary_width;
        int badge_width;
        int badge_x = WINDOW_WIDTH - 32;
        Rectangle badge;

        snprintf(summary, sizeof(summary), "%s  |  %d x %d  |  %d mines",
                 config->name, config->cols, config->rows, config->mines);
        summary_width = MeasureText(summary, 18);
        badge_width = summary_width + 50;
        badge_x -= badge_width;
        badge = (Rectangle){ (float)badge_x, 23.0f, (float)badge_width, 40.0f };

        DrawRectangleRounded(badge, 0.35f, 8, COLOR_PANEL);
        DrawRectangleLinesEx(badge, 1.0f, COLOR_PANEL_EDGE);
        DrawCircleV((Vector2){ (float)badge_x + 17.0f, 43.0f }, 4.0f,
                    COLOR_ACCENT);
        DrawText(summary, badge_x + 29, 34, 18, COLOR_TEXT);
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
        "Left click: reveal  |  First click is always safe  |  Esc: quit";

    DrawRectangle(32, 688, WINDOW_WIDTH - 64, 1, COLOR_PANEL_EDGE);
    DrawCenteredText(hint, 32, 700, WINDOW_WIDTH - 64, 36, 18, COLOR_MUTED);
}

static void HandleBoardClick(Game *game, const BoardLayout *layout)
{
    Vector2 mouse;
    int col;
    int row;

    if (layout->tile_size <= 0 ||
        !IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        return;
    }

    mouse = GetMousePosition();
    if (mouse.x < (float)layout->x || mouse.y < (float)layout->y ||
        mouse.x >= (float)(layout->x + layout->width) ||
        mouse.y >= (float)(layout->y + layout->height)) {
        return;
    }

    col = (int)((mouse.x - (float)layout->x) /
                (float)layout->tile_size);
    row = (int)((mouse.y - (float)layout->y) /
                (float)layout->tile_size);
    (void)GameRevealCell(game, row, col);
}

int main(void)
{
    const int screen_width = WINDOW_WIDTH;
    const int screen_height = WINDOW_HEIGHT;
    Game game;

    GameInit(&game, DIFFICULTY_BEGINNER, (unsigned int)time(NULL));

    InitWindow(screen_width, screen_height,
               "C Programming Final Project - Minesweeper");
    SetTargetFPS(60);
    SetExitKey(KEY_ESCAPE);

    while (!WindowShouldClose()) {
        BoardLayout layout = CalculateBoardLayout(&game.board);

        HandleBoardClick(&game, &layout);
        GameUpdate(&game, (double)GetFrameTime());

        BeginDrawing();
        ClearBackground(COLOR_BACKGROUND);
        DrawHeader(&game);
        DrawHud(&game);
        DrawBoard(&game, &layout);
        DrawFooter();
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
