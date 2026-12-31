/* raylib 程序入口与界面层。
 * M10：在界面层加入悬停/按下反馈、按下后松手翻开、和弦翻开、
 * 可点击难度标签与 RESTART 按钮，并限制单帧时间增量。
 * 所有游戏规则仍委托给 game / minefield / score 模块，纯 C 模块不依赖 raylib。 */
#include "game.h"
#include "raylib.h"
#include "score.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 760
#define BOARD_AREA_X 40
#define BOARD_AREA_Y 162
#define BOARD_AREA_WIDTH 920
#define BOARD_AREA_HEIGHT 508
#define BOARD_MAX_TILE_SIZE 44
#define MAX_FRAME_DELTA 0.1f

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
static const Color COLOR_TILE_HOVER = { 204, 214, 232, 255 };
static const Color COLOR_TILE_HIGHLIGHT = { 225, 232, 244, 255 };
static const Color COLOR_TILE_SHADOW = { 103, 117, 143, 255 };
static const Color COLOR_TILE_REVEALED = { 34, 41, 56, 255 };
static const Color COLOR_TILE_REVEALED_EDGE = { 49, 59, 80, 255 };
static const Color COLOR_TILE_MINE = { 158, 63, 72, 255 };
static const Color COLOR_MINE = { 19, 21, 29, 255 };
static const Color COLOR_MINE_GLINT = { 245, 223, 198, 255 };
static const Color COLOR_FLAG = { 238, 79, 87, 255 };
static const Color COLOR_FLAG_DARK = { 117, 37, 48, 255 };
static const Color COLOR_CHORD_PREVIEW = { 222, 205, 158, 255 };

/* 棋盘在窗口中的像素布局，全部由棋盘尺寸计算得出。 */
typedef struct BoardLayout {
    int tile_size;
    int x;
    int y;
    int width;
    int height;
} BoardLayout;

/* 鼠标左键 / 中键按下后暂时记录的目标；松手仍在原目标内才执行。 */
typedef enum UiControl {
    UI_CONTROL_NONE = 0,
    UI_CONTROL_REVEAL,
    UI_CONTROL_CHORD,
    UI_CONTROL_DIFFICULTY,
    UI_CONTROL_RESTART
} UiControl;

typedef struct UiState {
    UiControl press_control;
    int press_button;
    int press_row;
    int press_col;
    int press_index;
    bool chord_preview_active;
} UiState;

static int MinInt(int a, int b)
{
    return a < b ? a : b;
}

static int AbsInt(int value)
{
    return value < 0 ? -value : value;
}

static Color ShadeColor(Color color, float factor)
{
    int red = (int)((float)color.r * factor);
    int green = (int)((float)color.g * factor);
    int blue = (int)((float)color.b * factor);

    if (red > 255) red = 255;
    if (green > 255) green = 255;
    if (blue > 255) blue = 255;
    return (Color){ (unsigned char)red, (unsigned char)green,
                    (unsigned char)blue, color.a };
}

static void ResetUi(UiState *ui)
{
    if (ui != NULL) {
        memset(ui, 0, sizeof(*ui));
    }
}

static void ClearPress(UiState *ui)
{
    ui->press_control = UI_CONTROL_NONE;
    ui->press_button = MOUSE_BUTTON_LEFT;
    ui->press_row = -1;
    ui->press_col = -1;
    ui->press_index = -1;
    ui->chord_preview_active = false;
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

static bool MouseToCell(const BoardLayout *layout, Vector2 mouse,
                        int *row, int *col)
{
    int cell_col;
    int cell_row;

    if (layout == NULL || layout->tile_size <= 0) {
        return false;
    }
    if (mouse.x < (float)layout->x || mouse.y < (float)layout->y ||
        mouse.x >= (float)(layout->x + layout->width) ||
        mouse.y >= (float)(layout->y + layout->height)) {
        return false;
    }

    cell_col = (int)((mouse.x - (float)layout->x) /
                     (float)layout->tile_size);
    cell_row = (int)((mouse.y - (float)layout->y) /
                     (float)layout->tile_size);
    if (row != NULL) {
        *row = cell_row;
    }
    if (col != NULL) {
        *col = cell_col;
    }
    return true;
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

static void DrawCell(const Cell *cell, Rectangle tile, bool hovered,
                     bool pressed, bool chord_preview)
{
    Rectangle face = { tile.x + 1.0f, tile.y + 1.0f,
                       tile.width - 2.0f, tile.height - 2.0f };
    int size = (int)tile.width;

    if (pressed) {
        face.x += 1.0f;
        face.y += 1.0f;
        face.width -= 2.0f;
        face.height -= 2.0f;
    }

    if (cell->revealed) {
        Color base_color = cell->has_mine ? COLOR_TILE_MINE
                                          : COLOR_TILE_REVEALED;

        if (pressed) {
            base_color = ShadeColor(base_color, 0.80f);
        }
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

    if (chord_preview) {
        DrawRectangleRounded(face, 0.16f, 4, COLOR_CHORD_PREVIEW);
    } else if (pressed) {
        DrawRectangleRounded(face, 0.16f, 4,
                             ShadeColor(COLOR_TILE_LIGHT, 0.84f));
    } else if (hovered) {
        DrawRectangleRounded(face, 0.16f, 4, COLOR_TILE_HOVER);
    } else {
        DrawRectangleRounded(face, 0.16f, 4, COLOR_TILE_LIGHT);
    }

    if (size >= 24 && !pressed) {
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

    if (hovered) {
        DrawRectangleRoundedLinesEx(face, 0.16f, 4, 2.0f, COLOR_ACCENT);
    }
    if (chord_preview) {
        DrawRectangleRoundedLinesEx(face, 0.16f, 4, 2.5f, COLOR_ACCENT);
    }

    if (cell->flagged) {
        DrawFlagIcon(tile);
    }
}

static bool IsTerminalStatus(const Game *game)
{
    return game->status == GAME_STATUS_WON ||
           game->status == GAME_STATUS_LOST;
}

static bool CanRevealCellAt(const Game *game, int row, int col)
{
    const Cell *cell;

    if (game == NULL || IsTerminalStatus(game) ||
        !BoardIsInside(&game->board, row, col)) {
        return false;
    }
    cell = &game->board.cells[row][col];
    return !cell->revealed && !cell->flagged;
}

static int CountAdjacentFlags(const Board *board, int row, int col)
{
    int dr;
    int dc;
    int count = 0;

    for (dr = -1; dr <= 1; dr++) {
        for (dc = -1; dc <= 1; dc++) {
            int next_row = row + dr;
            int next_col = col + dc;

            if ((dr == 0 && dc == 0) ||
                !BoardIsInside(board, next_row, next_col)) {
                continue;
            }
            if (board->cells[next_row][next_col].flagged) {
                count++;
            }
        }
    }
    return count;
}

static bool CanChordAt(const Game *game, int row, int col)
{
    const Cell *cell;
    int dr;
    int dc;
    bool has_hidden_neighbor = false;

    if (game == NULL || IsTerminalStatus(game) ||
        !BoardIsInside(&game->board, row, col)) {
        return false;
    }
    cell = &game->board.cells[row][col];
    if (!cell->revealed || cell->has_mine || cell->adjacent_mines == 0) {
        return false;
    }
    if (CountAdjacentFlags(&game->board, row, col) !=
        (int)cell->adjacent_mines) {
        return false;
    }

    for (dr = -1; dr <= 1; dr++) {
        for (dc = -1; dc <= 1; dc++) {
            int next_row = row + dr;
            int next_col = col + dc;
            const Cell *next;

            if ((dr == 0 && dc == 0) ||
                !BoardIsInside(&game->board, next_row, next_col)) {
                continue;
            }
            next = &game->board.cells[next_row][next_col];
            if (!next->revealed && !next->flagged) {
                has_hidden_neighbor = true;
            }
        }
    }
    return has_hidden_neighbor;
}

static bool RevealAtCell(Game *game, int row, int col)
{
    int difficulty_index = (int)game->difficulty;
    double previous_best = game->best_seconds[difficulty_index];
    RevealOutcome outcome;

    outcome = GameRevealCell(game, row, col);
    return outcome == REVEAL_OUTCOME_SAFE &&
           game->status == GAME_STATUS_WON &&
           game->best_seconds[difficulty_index] != previous_best;
}

static bool ChordAtCell(Game *game, int row, int col)
{
    int difficulty_index = (int)game->difficulty;
    double previous_best = game->best_seconds[difficulty_index];
    int dr;
    int dc;

    if (!CanChordAt(game, row, col)) {
        return false;
    }

    for (dr = -1; dr <= 1; dr++) {
        for (dc = -1; dc <= 1; dc++) {
            int next_row = row + dr;
            int next_col = col + dc;
            RevealOutcome outcome;

            if ((dr == 0 && dc == 0) ||
                !BoardIsInside(&game->board, next_row, next_col)) {
                continue;
            }
            if (!CanRevealCellAt(game, next_row, next_col)) {
                continue;
            }
            outcome = GameRevealCell(game, next_row, next_col);
            if (outcome == REVEAL_OUTCOME_MINE ||
                game->status == GAME_STATUS_WON) {
                return game->status == GAME_STATUS_WON &&
                       game->best_seconds[difficulty_index] != previous_best;
            }
        }
    }
    return false;
}

static void DrawBoard(const Game *game, const UiState *ui,
                      const BoardLayout *layout)
{
    Rectangle shadow = { (float)(layout->x + 6), (float)(layout->y + 8),
                         (float)layout->width, (float)layout->height };
    Rectangle frame = { (float)(layout->x - 4), (float)(layout->y - 4),
                        (float)(layout->width + 8),
                        (float)(layout->height + 8) };
    Rectangle well = { (float)(layout->x - 2), (float)(layout->y - 2),
                       (float)(layout->width + 4),
                       (float)(layout->height + 4) };
    Vector2 mouse = GetMousePosition();
    int mouse_row = -1;
    int mouse_col = -1;
    bool mouse_on_board = MouseToCell(layout, mouse, &mouse_row, &mouse_col);
    bool gesture_down = ui->press_control != UI_CONTROL_NONE &&
                        IsMouseButtonDown(ui->press_button);
    int row;
    int col;

    DrawRectangleRounded(shadow, 0.02f, 6, COLOR_BOARD_SHADOW);
    DrawRectangleRounded(frame, 0.025f, 6, COLOR_PANEL_EDGE);
    DrawRectangleRec(well, COLOR_BOARD_BACK);

    for (row = 0; row < game->board.rows; row++) {
        for (col = 0; col < game->board.cols; col++) {
            const Cell *cell = &game->board.cells[row][col];
            Rectangle tile = {
                (float)(layout->x + col * layout->tile_size),
                (float)(layout->y + row * layout->tile_size),
                (float)layout->tile_size,
                (float)layout->tile_size
            };
            bool hovered = !IsTerminalStatus(game) && mouse_on_board &&
                           row == mouse_row && col == mouse_col &&
                           !cell->revealed && !cell->flagged;
            bool pressed = gesture_down &&
                           (ui->press_control == UI_CONTROL_REVEAL ||
                            ui->press_control == UI_CONTROL_CHORD) &&
                           mouse_on_board &&
                           row == mouse_row && col == mouse_col &&
                           row == ui->press_row && col == ui->press_col;
            bool chord_preview = ui->chord_preview_active &&
                                 !IsTerminalStatus(game) &&
                                 !cell->revealed && !cell->flagged &&
                                 AbsInt(row - ui->press_row) <= 1 &&
                                 AbsInt(col - ui->press_col) <= 1 &&
                                 !(row == ui->press_row &&
                                   col == ui->press_col);

            DrawCell(cell, tile, hovered, pressed, chord_preview);
        }
    }
}

static Rectangle RestartButtonRect(void)
{
    return (Rectangle){ (float)(WINDOW_WIDTH - 32 - 108), 23.0f,
                        108.0f, 42.0f };
}

static Rectangle DifficultyTabRect(int index)
{
    static const int TAB_WIDTHS[DIFFICULTY_COUNT] = { 144, 168, 124 };
    const int gap = 8;
    const int restart_gap = 12;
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

    x = (int)RestartButtonRect().x - restart_gap - total_width;
    for (i = 0; i < index; i++) {
        x += TAB_WIDTHS[i] + gap;
    }
    return (Rectangle){ (float)x, 23.0f, (float)TAB_WIDTHS[index], 42.0f };
}

static void DrawHeader(const Game *game, const UiState *ui)
{
    Vector2 mouse = GetMousePosition();
    Rectangle restart = RestartButtonRect();
    int i;

    DrawRectangle(32, 24, 6, 34, COLOR_ACCENT);
    DrawText("MINESWEEPER", 50, 23, 32, COLOR_TEXT);

    for (i = 0; i < (int)DIFFICULTY_COUNT; i++) {
        const DifficultyConfig *config = GameDifficultyConfig((Difficulty)i);
        Rectangle tab = DifficultyTabRect(i);
        Rectangle face = tab;
        Color fill = COLOR_PANEL;
        Color border = COLOR_PANEL_EDGE;
        Color label_color = COLOR_MUTED;
        Color meta_color = COLOR_MUTED;
        bool active = (int)game->difficulty == i;
        bool hovered = CheckCollisionPointRec(mouse, tab);
        bool pressed = ui->press_control == UI_CONTROL_DIFFICULTY &&
                       ui->press_index == i &&
                       IsMouseButtonDown(ui->press_button) && hovered;
        char label[32];
        char meta[32];

        if (config == NULL) {
            continue;
        }

        if (active) {
            fill = COLOR_ACCENT;
            border = COLOR_ACCENT;
            label_color = COLOR_BOARD_BACK;
            meta_color = (Color){ 78, 61, 24, 255 };
        } else if (hovered) {
            fill = (Color){ 36, 44, 63, 255 };
            border = COLOR_TILE_SHADOW;
            label_color = COLOR_TEXT;
            meta_color = (Color){ 180, 191, 211, 255 };
        }
        if (pressed) {
            face.x += 1.0f;
            face.y += 1.0f;
            face.width -= 2.0f;
            face.height -= 2.0f;
            if (!active) {
                fill = (Color){ 30, 37, 54, 255 };
                border = COLOR_ACCENT;
            }
        }

        snprintf(label, sizeof(label), "%d %s", i + 1, config->name);
        snprintf(meta, sizeof(meta), "%dx%d / %d mines",
                 config->cols, config->rows, config->mines);

        DrawRectangleRounded(face, 0.30f, 8, fill);
        DrawRectangleRoundedLinesEx(face, 0.30f, 8,
                                    active ? 2.0f : 1.0f, border);
        DrawCenteredText(label, (int)face.x, (int)face.y + 4,
                         (int)face.width, 20, 16, label_color);
        DrawCenteredText(meta, (int)face.x, (int)face.y + 23,
                         (int)face.width, 13, 10, meta_color);
    }

    {
        bool hovered = CheckCollisionPointRec(mouse, restart);
        bool pressed = ui->press_control == UI_CONTROL_RESTART &&
                       IsMouseButtonDown(ui->press_button) && hovered;
        Rectangle face = restart;
        Color fill = hovered ? (Color){ 47, 43, 32, 255 } : COLOR_PANEL;
        Color border = COLOR_ACCENT;
        Color text_color = hovered ? COLOR_ACCENT : (Color){ 230, 196, 119, 255 };

        if (pressed) {
            face.x += 1.0f;
            face.y += 1.0f;
            face.width -= 2.0f;
            face.height -= 2.0f;
            fill = (Color){ 39, 36, 28, 255 };
        }
        DrawRectangleRounded(face, 0.32f, 8, fill);
        DrawRectangleRoundedLinesEx(face, 0.32f, 8, 2.0f, border);
        DrawCenteredText("RESTART", (int)face.x, (int)face.y,
                         (int)face.width, (int)face.height, 16, text_color);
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
        "Left: reveal / chord  |  Right: flag  |  R: restart  |  "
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

    if (!IsTerminalStatus(game)) {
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

static void HandleKeyboardInput(Game *game, UiState *ui)
{
    if (IsKeyPressed(KEY_R)) {
        GameRestart(game);
        ResetUi(ui);
        return;
    }
    if (IsKeyPressed(KEY_ONE)) {
        if (GameSetDifficulty(game, DIFFICULTY_BEGINNER)) {
            ResetUi(ui);
        }
    } else if (IsKeyPressed(KEY_TWO)) {
        if (GameSetDifficulty(game, DIFFICULTY_INTERMEDIATE)) {
            ResetUi(ui);
        }
    } else if (IsKeyPressed(KEY_THREE)) {
        if (GameSetDifficulty(game, DIFFICULTY_EXPERT)) {
            ResetUi(ui);
        }
    }
}

static bool HandleMouseInput(Game *game, UiState *ui,
                             const BoardLayout *layout)
{
    Vector2 mouse = GetMousePosition();
    int row = -1;
    int col = -1;
    bool on_cell = MouseToCell(layout, mouse, &row, &col);
    bool best_time_updated = false;

    /* 右键插旗保持即时触发；翻开与和弦则统一在松手时确认。 */
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && on_cell &&
        !IsTerminalStatus(game)) {
        (void)GameToggleFlag(game, row, col);
    }

    if (ui->press_control == UI_CONTROL_NONE) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            int i;

            if (!IsTerminalStatus(game)) {
                for (i = 0; i < (int)DIFFICULTY_COUNT; i++) {
                    if (CheckCollisionPointRec(mouse, DifficultyTabRect(i))) {
                        ui->press_control = UI_CONTROL_DIFFICULTY;
                        ui->press_button = MOUSE_BUTTON_LEFT;
                        ui->press_index = i;
                        break;
                    }
                }
                if (ui->press_control == UI_CONTROL_NONE &&
                    CheckCollisionPointRec(mouse, RestartButtonRect())) {
                    ui->press_control = UI_CONTROL_RESTART;
                    ui->press_button = MOUSE_BUTTON_LEFT;
                }
                if (ui->press_control == UI_CONTROL_NONE && on_cell) {
                    if (CanChordAt(game, row, col)) {
                        ui->press_control = UI_CONTROL_CHORD;
                        ui->press_button = MOUSE_BUTTON_LEFT;
                        ui->press_row = row;
                        ui->press_col = col;
                    } else if (CanRevealCellAt(game, row, col)) {
                        ui->press_control = UI_CONTROL_REVEAL;
                        ui->press_button = MOUSE_BUTTON_LEFT;
                        ui->press_row = row;
                        ui->press_col = col;
                    }
                }
            } else if (CheckCollisionPointRec(mouse, RestartButtonRect())) {
                ui->press_control = UI_CONTROL_RESTART;
                ui->press_button = MOUSE_BUTTON_LEFT;
            }
        } else if (IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE) &&
                   on_cell && CanChordAt(game, row, col)) {
            ui->press_control = UI_CONTROL_CHORD;
            ui->press_button = MOUSE_BUTTON_MIDDLE;
            ui->press_row = row;
            ui->press_col = col;
        }
    }

    ui->chord_preview_active =
        ui->press_control == UI_CONTROL_CHORD &&
        IsMouseButtonDown(ui->press_button) && on_cell &&
        row == ui->press_row && col == ui->press_col &&
        CanChordAt(game, ui->press_row, ui->press_col);

    if (ui->press_control != UI_CONTROL_NONE &&
        IsMouseButtonReleased(ui->press_button)) {
        switch (ui->press_control) {
        case UI_CONTROL_DIFFICULTY:
            if (ui->press_index >= 0 &&
                ui->press_index < (int)DIFFICULTY_COUNT &&
                CheckCollisionPointRec(mouse,
                                       DifficultyTabRect(ui->press_index))) {
                if (GameSetDifficulty(game, (Difficulty)ui->press_index)) {
                    ResetUi(ui);
                } else {
                    ClearPress(ui);
                }
            } else {
                ClearPress(ui);
            }
            break;
        case UI_CONTROL_RESTART:
            if (CheckCollisionPointRec(mouse, RestartButtonRect())) {
                GameRestart(game);
                ResetUi(ui);
            } else {
                ClearPress(ui);
            }
            break;
        case UI_CONTROL_REVEAL:
            if (on_cell && row == ui->press_row && col == ui->press_col &&
                CanRevealCellAt(game, ui->press_row, ui->press_col)) {
                best_time_updated =
                    RevealAtCell(game, ui->press_row, ui->press_col);
            }
            ClearPress(ui);
            break;
        case UI_CONTROL_CHORD:
            if (on_cell && row == ui->press_row && col == ui->press_col &&
                CanChordAt(game, ui->press_row, ui->press_col)) {
                best_time_updated =
                    ChordAtCell(game, ui->press_row, ui->press_col);
            }
            ClearPress(ui);
            break;
        default:
            ClearPress(ui);
            break;
        }
    } else if (ui->press_control != UI_CONTROL_NONE &&
               !IsMouseButtonDown(ui->press_button)) {
        ClearPress(ui);
    }

    return best_time_updated;
}

int main(void)
{
    const int screen_width = WINDOW_WIDTH;
    const int screen_height = WINDOW_HEIGHT;
    Game game;
    UiState ui;

    GameInit(&game, DIFFICULTY_BEGINNER, (unsigned int)time(NULL));
    (void)LoadBestTimes(BEST_TIMES_PATH, game.best_seconds);
    ResetUi(&ui);

    InitWindow(screen_width, screen_height,
               "C Programming Final Project - Minesweeper");
    SetTargetFPS(60);
    SetExitKey(KEY_ESCAPE);

    while (!WindowShouldClose()) {
        BoardLayout layout;
        bool best_time_updated;
        float frame_dt = GetFrameTime();

        if (frame_dt < 0.0f) {
            frame_dt = 0.0f;
        } else if (frame_dt > MAX_FRAME_DELTA) {
            frame_dt = MAX_FRAME_DELTA;
        }

        HandleKeyboardInput(&game, &ui);
        layout = CalculateBoardLayout(&game.board);
        best_time_updated = HandleMouseInput(&game, &ui, &layout);
        GameUpdate(&game, (double)frame_dt);
        if (best_time_updated) {
            (void)SaveBestTimes(BEST_TIMES_PATH, game.best_seconds);
        }

        BeginDrawing();
        ClearBackground(COLOR_BACKGROUND);
        DrawHeader(&game, &ui);
        DrawHud(&game);
        DrawBoard(&game, &ui, &layout);
        DrawEndOverlay(&game, &layout);
        DrawFooter();
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
