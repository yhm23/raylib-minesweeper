/* raylib 程序入口与界面层。
 * M13：在 M10-M12 的交互与视觉基础上，加入终局用时 / NEW BEST 提示、
 * PLAY AGAIN 按钮、负雷数红色提醒、动态鼠标光标与终局卡片弹出动画；
 * 所有界面状态都只保存在界面层，纯 C 模块和单元测试不受影响。 */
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
#define REVEAL_STEP_DELAY 0.018f
#define REVEAL_TILE_DURATION 0.16f
#define FLAG_BOUNCE_DURATION 0.12f
#define SHAKE_DURATION 0.20f
#define EXPLOSION_RING_DURATION 0.55f
#define END_OVERLAY_DURATION 0.18f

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
static const Color COLOR_TILE_EXPLODED = { 220, 63, 73, 255 };
static const Color COLOR_TILE_WRONG_FLAG = { 164, 94, 103, 255 };

/* 棋盘在窗口中的像素布局，全部由棋盘尺寸计算得出。 */
typedef struct BoardLayout {
    int tile_size;
    int x;
    int y;
    int width;
    int height;
} BoardLayout;

/* 单个格子的临时视觉状态，绘制函数无需了解动画计时细节。 */
typedef struct CellVisual {
    bool hovered;
    bool pressed;
    bool chord_preview;
    bool exploded;
    bool wrong_flag;
    float reveal_progress;
    float flag_scale;
} CellVisual;

/* 鼠标左键 / 中键按下后暂时记录的目标；松手仍在原目标内才执行。 */
typedef enum UiControl {
    UI_CONTROL_NONE = 0,
    UI_CONTROL_REVEAL,
    UI_CONTROL_CHORD,
    UI_CONTROL_DIFFICULTY,
    UI_CONTROL_RESTART,
    UI_CONTROL_PLAY_AGAIN
} UiControl;

typedef struct UiState {
    UiControl press_control;
    int press_button;
    int press_row;
    int press_col;
    int press_index;
    bool chord_preview_active;
    bool is_new_best;

    /* 全部动画只保存在界面层，不写入 game / minefield 的状态。 */
    float reveal_delay[MINEFIELD_MAX_ROWS][MINEFIELD_MAX_COLS];
    float reveal_anim[MINEFIELD_MAX_ROWS][MINEFIELD_MAX_COLS];
    float flag_anim[MINEFIELD_MAX_ROWS][MINEFIELD_MAX_COLS];
    float shake_timer;
    float explosion_timer;
    float end_overlay_timer;
    int exploded_row;
    int exploded_col;
} UiState;

static int MinInt(int a, int b)
{
    return a < b ? a : b;
}

static int MaxInt(int a, int b)
{
    return a > b ? a : b;
}

static int AbsInt(int value)
{
    return value < 0 ? -value : value;
}

static float Clamp01(float value)
{
    if (value < 0.0f) {
        return 0.0f;
    }
    if (value > 1.0f) {
        return 1.0f;
    }
    return value;
}

static Color WithAlpha(Color color, float alpha)
{
    color.a = (unsigned char)((float)color.a * Clamp01(alpha));
    return color;
}

static float EaseOutCubic(float progress)
{
    float inverse = 1.0f - Clamp01(progress);
    return 1.0f - inverse * inverse * inverse;
}

static Rectangle ScaleRect(Rectangle rect, float scale)
{
    Rectangle scaled;
    float width = rect.width * scale;
    float height = rect.height * scale;

    scaled.x = rect.x + (rect.width - width) * 0.5f;
    scaled.y = rect.y + (rect.height - height) * 0.5f;
    scaled.width = width;
    scaled.height = height;
    return scaled;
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
    int row;
    int col;

    if (ui == NULL) {
        return;
    }
    memset(ui, 0, sizeof(*ui));
    ui->press_row = -1;
    ui->press_col = -1;
    ui->press_index = -1;
    ui->exploded_row = -1;
    ui->exploded_col = -1;
    for (row = 0; row < MINEFIELD_MAX_ROWS; row++) {
        for (col = 0; col < MINEFIELD_MAX_COLS; col++) {
            ui->reveal_anim[row][col] = 1.0f;
        }
    }
}

static void UpdateUiAnimations(UiState *ui, float delta_seconds)
{
    int row;
    int col;

    if (ui == NULL || delta_seconds <= 0.0f) {
        return;
    }

    for (row = 0; row < MINEFIELD_MAX_ROWS; row++) {
        for (col = 0; col < MINEFIELD_MAX_COLS; col++) {
            if (ui->flag_anim[row][col] > 0.0f) {
                ui->flag_anim[row][col] -= delta_seconds;
                if (ui->flag_anim[row][col] < 0.0f) {
                    ui->flag_anim[row][col] = 0.0f;
                }
            }
            if (ui->reveal_delay[row][col] > 0.0f) {
                ui->reveal_delay[row][col] -= delta_seconds;
                if (ui->reveal_delay[row][col] < 0.0f) {
                    float overflow = -ui->reveal_delay[row][col];
                    ui->reveal_delay[row][col] = 0.0f;
                    ui->reveal_anim[row][col] +=
                        overflow / REVEAL_TILE_DURATION;
                    ui->reveal_anim[row][col] =
                        Clamp01(ui->reveal_anim[row][col]);
                }
            } else if (ui->reveal_anim[row][col] < 1.0f) {
                ui->reveal_anim[row][col] +=
                    delta_seconds / REVEAL_TILE_DURATION;
                ui->reveal_anim[row][col] =
                    Clamp01(ui->reveal_anim[row][col]);
            }
        }
    }

    if (ui->shake_timer > 0.0f) {
        ui->shake_timer -= delta_seconds;
        if (ui->shake_timer < 0.0f) {
            ui->shake_timer = 0.0f;
        }
    }
    if (ui->explosion_timer > 0.0f) {
        ui->explosion_timer -= delta_seconds;
        if (ui->explosion_timer < 0.0f) {
            ui->explosion_timer = 0.0f;
        }
    }
    if (ui->end_overlay_timer > 0.0f) {
        ui->end_overlay_timer -= delta_seconds;
        if (ui->end_overlay_timer < 0.0f) {
            ui->end_overlay_timer = 0.0f;
        }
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
    DrawRectangleRounded((Rectangle){ tile.x + tile.width * 0.27f,
                                      pole_bottom - 2.0f,
                                      tile.width * 0.46f, 4.0f },
                         0.65f, 6, COLOR_FLAG_DARK);
}

static void DrawMineIcon(Rectangle tile, float alpha)
{
    float center_x = tile.x + tile.width * 0.5f;
    float center_y = tile.y + tile.height * 0.5f;
    float radius = tile.width * 0.22f;
    float spike = radius * 1.38f;
    Vector2 center = { center_x, center_y };
    Vector2 glint = { center_x - radius * 0.30f, center_y - radius * 0.30f };
    Color mine_color = WithAlpha(COLOR_MINE, alpha);
    Color glint_color = WithAlpha(COLOR_MINE_GLINT, alpha);

    DrawRectangle((int)(center_x - spike), (int)center_y - 1,
                  (int)(spike * 2.0f), 3, mine_color);
    DrawRectangle((int)center_x - 1, (int)(center_y - spike), 3,
                  (int)(spike * 2.0f), mine_color);
    {
        /* 补上 45° 斜刺：端点与横竖刺等距，让地雷一眼可辨。 */
        float diagonal = spike * 0.7071f;
        float diagonal_thickness = radius * 0.32f;

        if (diagonal_thickness < 2.0f) {
            diagonal_thickness = 2.0f;
        }
        DrawLineEx((Vector2){ center_x - diagonal, center_y - diagonal },
                   (Vector2){ center_x + diagonal, center_y + diagonal },
                   diagonal_thickness, mine_color);
        DrawLineEx((Vector2){ center_x + diagonal, center_y - diagonal },
                   (Vector2){ center_x - diagonal, center_y + diagonal },
                   diagonal_thickness, mine_color);
    }
    DrawCircleV(center, radius, mine_color);
    DrawCircleV(glint, radius * 0.24f, glint_color);
}

static void DrawWrongFlagCross(Rectangle tile, float alpha)
{
    float margin = tile.width * 0.24f;
    float thickness = MaxInt(2, (int)(tile.width * 0.075f));
    Vector2 first = { tile.x + margin, tile.y + margin };
    Vector2 second = { tile.x + tile.width - margin,
                       tile.y + tile.height - margin };
    Vector2 third = { tile.x + tile.width - margin, tile.y + margin };
    Vector2 fourth = { tile.x + margin, tile.y + tile.height - margin };
    Color shadow = WithAlpha(COLOR_BOARD_SHADOW, alpha * 0.70f);
    Color mark = WithAlpha(COLOR_TEXT, alpha);

    DrawLineEx(first, second, thickness + 2.0f, shadow);
    DrawLineEx(third, fourth, thickness + 2.0f, shadow);
    DrawLineEx(first, second, thickness, mark);
    DrawLineEx(third, fourth, thickness, mark);
}

static void DrawCell(const Cell *cell, Rectangle tile, bool alternate,
                     const CellVisual *visual)
{
    Rectangle face = { tile.x + 1.0f, tile.y + 1.0f,
                       tile.width - 2.0f, tile.height - 2.0f };
    int size = (int)tile.width;

    if (visual->pressed) {
        face.x += 1.0f;
        face.y += 1.0f;
        face.width -= 2.0f;
        face.height -= 2.0f;
    }

    if (cell->revealed) {
        float progress = Clamp01(visual->reveal_progress);
        float eased = EaseOutCubic(progress);
        float scale = 0.72f + 0.28f * eased;
        float alpha = 0.18f + 0.82f * progress;
        Rectangle draw_tile = ScaleRect(tile, scale);
        Color base_color;
        Color edge_color = WithAlpha(COLOR_TILE_REVEALED_EDGE, alpha);

        if (cell->has_mine) {
            base_color = visual->exploded ? COLOR_TILE_EXPLODED
                                          : COLOR_TILE_MINE;
        } else {
            base_color = alternate ? (Color){ 38, 45, 62, 255 }
                                   : COLOR_TILE_REVEALED;
        }
        if (visual->pressed) {
            base_color = ShadeColor(base_color, 0.80f);
        }
        face.x = draw_tile.x + 1.0f;
        face.y = draw_tile.y + 1.0f;
        face.width = draw_tile.width - 2.0f;
        face.height = draw_tile.height - 2.0f;
        if (visual->pressed) {
            face.x += 1.0f;
            face.y += 1.0f;
            face.width -= 2.0f;
            face.height -= 2.0f;
        }

        DrawRectangleRounded(face, 0.10f, 4, WithAlpha(base_color, alpha));
        DrawRectangleLinesEx(face, 1.0f, edge_color);
        if (cell->has_mine) {
            DrawMineIcon(draw_tile, alpha);
        } else if (cell->adjacent_mines > 0) {
            char digit[2];
            /* 取 24 / 20 这类清晰档位，默认位图字体放大后不容易发虚。 */
            int font_size = draw_tile.width >= 40.0f ? 24 : 20;
            int text_width;
            int text_x;
            int text_y;

            digit[0] = (char)('0' + cell->adjacent_mines);
            digit[1] = '\0';
            text_width = MeasureText(digit, font_size);
            text_x = (int)(draw_tile.x +
                           (draw_tile.width - (float)text_width) * 0.5f);
            text_y = (int)(draw_tile.y +
                           (draw_tile.height - (float)font_size) * 0.5f);
            /* 1px 暗色投影，提升数字与底色的对比度。 */
            DrawText(digit, text_x + 1, text_y + 1, font_size,
                     WithAlpha(COLOR_BOARD_SHADOW, alpha * 0.75f));
            DrawText(digit, text_x, text_y, font_size,
                     WithAlpha(NumberColor(cell->adjacent_mines), alpha));
        }
        return;
    }

    if (visual->wrong_flag) {
        DrawRectangleRounded(face, 0.16f, 4, COLOR_TILE_WRONG_FLAG);
        if (size >= 24) {
            DrawRectangleRoundedLinesEx(face, 0.16f, 4, 1.0f,
                                        WithAlpha(COLOR_TEXT, 0.25f));
        }
        DrawWrongFlagCross(face, 1.0f);
        return;
    }

    if (visual->chord_preview) {
        DrawRectangleRounded(face, 0.16f, 4, COLOR_CHORD_PREVIEW);
    } else if (visual->pressed) {
        DrawRectangleRounded(face, 0.16f, 4,
                             ShadeColor(COLOR_TILE_LIGHT, 0.84f));
    } else if (visual->hovered) {
        DrawRectangleRounded(face, 0.16f, 4, COLOR_TILE_HOVER);
    } else {
        DrawRectangleRounded(face, 0.16f, 4, COLOR_TILE_LIGHT);
    }

    if (!visual->pressed) {
        /* 只留一圈低对比度的细描边，替代过去四条生硬的斜角线。 */
        Rectangle rim = { face.x + 1.0f, face.y + 1.0f,
                          face.width - 2.0f, face.height - 2.0f };

        DrawRectangleRoundedLinesEx(rim, 0.16f, 4, 1.5f,
                                    WithAlpha(COLOR_TILE_HIGHLIGHT,
                                              size >= 34 ? 0.55f : 0.42f));
    }

    if (visual->hovered) {
        DrawRectangleRoundedLinesEx(face, 0.16f, 4, 2.0f, COLOR_ACCENT);
    }
    if (visual->chord_preview) {
        DrawRectangleRoundedLinesEx(face, 0.16f, 4, 2.5f, COLOR_ACCENT);
    }

    if (cell->flagged) {
        DrawFlagIcon(ScaleRect(tile, visual->flag_scale));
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

static void CaptureRevealSnapshot(const Board *board,
                                  bool snapshot[MINEFIELD_MAX_ROWS]
                                               [MINEFIELD_MAX_COLS])
{
    int row;
    int col;

    memset(snapshot, 0,
           sizeof(bool) * MINEFIELD_MAX_ROWS * MINEFIELD_MAX_COLS);
    for (row = 0; row < board->rows; row++) {
        for (col = 0; col < board->cols; col++) {
            snapshot[row][col] = board->cells[row][col].revealed;
        }
    }
}

static void AnimateNewReveals(UiState *ui, const Game *game,
                              bool was_revealed[MINEFIELD_MAX_ROWS]
                                                 [MINEFIELD_MAX_COLS],
                              int anchor_row, int anchor_col)
{
    int row;
    int col;

    for (row = 0; row < game->board.rows; row++) {
        for (col = 0; col < game->board.cols; col++) {
            if (game->board.cells[row][col].revealed &&
                !was_revealed[row][col]) {
                if (game->status == GAME_STATUS_LOST) {
                    ui->reveal_delay[row][col] = 0.0f;
                    ui->reveal_anim[row][col] = 1.0f;
                } else {
                    int distance = MaxInt(AbsInt(row - anchor_row),
                                          AbsInt(col - anchor_col));
                    ui->reveal_delay[row][col] =
                        REVEAL_STEP_DELAY * (float)distance;
                    ui->reveal_anim[row][col] = 0.0f;
                }
            }
        }
    }
}

static void TriggerExplosion(UiState *ui, int row, int col)
{
    ui->exploded_row = row;
    ui->exploded_col = col;
    ui->shake_timer = SHAKE_DURATION;
    ui->explosion_timer = EXPLOSION_RING_DURATION;
}

static bool RevealAtCell(Game *game, UiState *ui, int row, int col)
{
    int difficulty_index = (int)game->difficulty;
    double previous_best = game->best_seconds[difficulty_index];
    bool was_revealed[MINEFIELD_MAX_ROWS][MINEFIELD_MAX_COLS];
    RevealOutcome outcome;

    bool best_time_updated;

    CaptureRevealSnapshot(&game->board, was_revealed);
    outcome = GameRevealCell(game, row, col);
    if (outcome == REVEAL_OUTCOME_MINE) {
        TriggerExplosion(ui, row, col);
    }
    AnimateNewReveals(ui, game, was_revealed, row, col);
    best_time_updated = outcome == REVEAL_OUTCOME_SAFE &&
                        game->status == GAME_STATUS_WON &&
                        game->best_seconds[difficulty_index] !=
                            previous_best;
    if (best_time_updated) {
        ui->is_new_best = true;
    }
    if (IsTerminalStatus(game)) {
        ui->end_overlay_timer = END_OVERLAY_DURATION;
    }
    return best_time_updated;
}

static bool ChordAtCell(Game *game, UiState *ui, int row, int col)
{
    int difficulty_index = (int)game->difficulty;
    double previous_best = game->best_seconds[difficulty_index];
    bool was_revealed[MINEFIELD_MAX_ROWS][MINEFIELD_MAX_COLS];
    int dr;
    int dc;

    if (!CanChordAt(game, row, col)) {
        return false;
    }

    CaptureRevealSnapshot(&game->board, was_revealed);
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
            if (outcome == REVEAL_OUTCOME_MINE) {
                TriggerExplosion(ui, next_row, next_col);
                AnimateNewReveals(ui, game, was_revealed, row, col);
                ui->end_overlay_timer = END_OVERLAY_DURATION;
                return false;
            }
            if (game->status == GAME_STATUS_WON) {
                bool best_time_updated =
                    game->best_seconds[difficulty_index] != previous_best;

                AnimateNewReveals(ui, game, was_revealed, row, col);
                if (best_time_updated) {
                    ui->is_new_best = true;
                }
                ui->end_overlay_timer = END_OVERLAY_DURATION;
                return best_time_updated;
            }
        }
    }
    AnimateNewReveals(ui, game, was_revealed, row, col);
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
    int shake_x = 0;
    int shake_y = 0;
    int row;
    int col;

    if (ui->shake_timer > 0.0f) {
        float ratio = Clamp01(ui->shake_timer / SHAKE_DURATION);
        int amplitude = 1 + (int)(ratio * 2.0f);
        shake_x = GetRandomValue(-amplitude, amplitude);
        shake_y = GetRandomValue(-amplitude, amplitude);
    }

    shadow.x += (float)shake_x;
    shadow.y += (float)shake_y;
    frame.x += (float)shake_x;
    frame.y += (float)shake_y;
    well.x += (float)shake_x;
    well.y += (float)shake_y;

    DrawRectangleRounded(shadow, 0.02f, 6, COLOR_BOARD_SHADOW);
    DrawRectangleRounded(frame, 0.025f, 6, COLOR_PANEL_EDGE);
    DrawRectangleRec(well, COLOR_BOARD_BACK);

    for (row = 0; row < game->board.rows; row++) {
        for (col = 0; col < game->board.cols; col++) {
            const Cell *cell = &game->board.cells[row][col];
            Rectangle tile = {
                (float)(layout->x + shake_x + col * layout->tile_size),
                (float)(layout->y + shake_y + row * layout->tile_size),
                (float)layout->tile_size,
                (float)layout->tile_size
            };
            CellVisual visual;
            float flag_timer = ui->flag_anim[row][col];

            visual.hovered = !IsTerminalStatus(game) && mouse_on_board &&
                             row == mouse_row && col == mouse_col &&
                             !cell->revealed && !cell->flagged;
            visual.pressed = gesture_down &&
                             (ui->press_control == UI_CONTROL_REVEAL ||
                              ui->press_control == UI_CONTROL_CHORD) &&
                             mouse_on_board &&
                             row == mouse_row && col == mouse_col &&
                             row == ui->press_row &&
                             col == ui->press_col;
            visual.chord_preview = ui->chord_preview_active &&
                                   !IsTerminalStatus(game) &&
                                   !cell->revealed && !cell->flagged &&
                                   AbsInt(row - ui->press_row) <= 1 &&
                                   AbsInt(col - ui->press_col) <= 1 &&
                                   !(row == ui->press_row &&
                                     col == ui->press_col);
            visual.exploded = game->status == GAME_STATUS_LOST &&
                              row == ui->exploded_row &&
                              col == ui->exploded_col && cell->has_mine;
            visual.wrong_flag = game->status == GAME_STATUS_LOST &&
                                cell->flagged && !cell->has_mine;
            visual.reveal_progress = cell->revealed
                                         ? ui->reveal_anim[row][col]
                                         : 1.0f;
            visual.flag_scale = 1.0f;
            if (flag_timer > 0.0f) {
                float progress =
                    1.0f - Clamp01(flag_timer / FLAG_BOUNCE_DURATION);
                visual.flag_scale =
                    1.0f + 1.2f * progress * (1.0f - progress);
            }

            DrawCell(cell, tile, ((row + col) % 2) != 0, &visual);
        }
    }

    if (game->status == GAME_STATUS_LOST &&
        ui->explosion_timer > 0.0f &&
        ui->exploded_row >= 0 && ui->exploded_row < game->board.rows &&
        ui->exploded_col >= 0 && ui->exploded_col < game->board.cols) {
        float progress =
            1.0f - Clamp01(ui->explosion_timer / EXPLOSION_RING_DURATION);
        float eased = EaseOutCubic(progress);
        float base_radius = (float)layout->tile_size * 0.34f;
        float max_radius = (float)layout->tile_size * 1.45f;
        float radius = base_radius + (max_radius - base_radius) * eased;
        float alpha = 1.0f - progress;
        Vector2 center = {
            (float)(layout->x + shake_x +
                    ui->exploded_col * layout->tile_size) +
                (float)layout->tile_size * 0.5f,
            (float)(layout->y + shake_y +
                    ui->exploded_row * layout->tile_size) +
                (float)layout->tile_size * 0.5f
        };
        float thickness = 3.0f;

        DrawRing(center, radius - thickness, radius + thickness,
                 0.0f, 360.0f, 36, WithAlpha(COLOR_ACCENT, alpha));
        if (radius * 0.68f > thickness) {
            DrawRing(center, radius * 0.68f - 1.5f,
                     radius * 0.68f + 1.5f, 0.0f, 360.0f, 36,
                     WithAlpha(COLOR_FLAG, alpha * 0.60f));
        }
    }
}
static Rectangle RestartButtonRect(void)
{
    return (Rectangle){ (float)(WINDOW_WIDTH - 32 - 108), 23.0f,
                        108.0f, 42.0f };
}

static Rectangle EndOverlayPanelRect(const BoardLayout *layout)
{
    int panel_width = MinInt(540, layout->width - 28);
    int panel_height = 184;
    int panel_x;
    int panel_y;

    if (panel_width < 300) {
        panel_width = 300;
    }
    panel_x = layout->x + (layout->width - panel_width) / 2;
    panel_y = layout->y + (layout->height - panel_height) / 2;
    return (Rectangle){ (float)panel_x, (float)panel_y,
                        (float)panel_width, (float)panel_height };
}

static Rectangle PlayAgainButtonRect(const BoardLayout *layout)
{
    Rectangle panel = EndOverlayPanelRect(layout);
    int button_width = MinInt(216, (int)panel.width - 64);

    if (button_width < 140) {
        button_width = 140;
    }
    return (Rectangle){
        panel.x + (panel.width - (float)button_width) * 0.5f,
        panel.y + 110.0f,
        (float)button_width,
        42.0f
    };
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

static void DrawHud(const Game *game, const UiState *ui)
{
    static const char *LABELS[4] = { "MINES", "FLAGS", "TIME", "BEST" };
    char values[4][24];
    double best = CurrentBestTime(game);
    int remaining = BoardRemainingMines(&game->board);
    int gap = 12;
    int start_x = 32;
    int top = 78;
    int height = 68;
    int card_width = (WINDOW_WIDTH - start_x * 2 - gap * 3) / 4;
    int i;

    snprintf(values[0], sizeof(values[0]), "%d", remaining);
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
        Color value_color = COLOR_TEXT;

        if (i == 0 && remaining < 0) {
            value_color = COLOR_FLAG;
        } else if (i == 2 && game->status == GAME_STATUS_PLAYING) {
            value_color = COLOR_ACCENT;
        } else if (i == 3 && game->status == GAME_STATUS_WON &&
                   ui->is_new_best) {
            value_color = COLOR_ACCENT;
        }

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

static void DrawEndOverlay(const Game *game, const UiState *ui,
                           const BoardLayout *layout)
{
    const char *title;
    char detail[40];
    Color title_color;
    Color detail_color;
    Rectangle base_panel;
    Rectangle panel;
    Rectangle panel_shadow;
    Rectangle button_base;
    Rectangle button;
    Vector2 mouse = GetMousePosition();
    float progress;
    float eased;
    float scale;
    float alpha;
    int title_font = 42;
    int title_width;
    int max_title_width;
    int detail_font;
    int button_font;

    if (!IsTerminalStatus(game)) {
        return;
    }

    if (game->status == GAME_STATUS_WON) {
        title = "YOU WIN!";
        title_color = COLOR_ACCENT;
        if (ui->is_new_best) {
            snprintf(detail, sizeof(detail), "NEW BEST! %.1fs",
                     game->elapsed_seconds);
            detail_color = COLOR_ACCENT;
        } else {
            snprintf(detail, sizeof(detail), "TIME %.1fs",
                     game->elapsed_seconds);
            detail_color = COLOR_TEXT;
        }
    } else {
        title = "BOOM! GAME OVER";
        title_color = COLOR_FLAG;
        snprintf(detail, sizeof(detail), "TIME %.1fs",
                 game->elapsed_seconds);
        detail_color = COLOR_TEXT;
    }

    base_panel = EndOverlayPanelRect(layout);
    progress = 1.0f -
               Clamp01(ui->end_overlay_timer / END_OVERLAY_DURATION);
    eased = EaseOutCubic(progress);
    scale = 0.92f + 0.08f * eased;
    alpha = eased;
    panel = ScaleRect(base_panel, scale);

    /* 不铺满整个棋盘：只用一张半透明圆角卡片，透过它仍能看清完整雷图。 */
    panel_shadow = (Rectangle){ panel.x, panel.y + 8.0f * scale,
                                panel.width, panel.height };
    DrawRectangleRounded(panel_shadow, 0.16f, 12,
                         WithAlpha((Color){ 4, 6, 12, 110 }, alpha));
    DrawRectangleRounded(panel, 0.16f, 12,
                         WithAlpha((Color){ 14, 19, 31, 160 }, alpha));
    DrawRectangleRoundedLinesEx(panel, 0.16f, 12, 2.0f,
                                WithAlpha(title_color, alpha));

    title_width = MeasureText(title, title_font);
    max_title_width = (int)panel.width - 32;
    if (title_width > max_title_width && title_width > 0) {
        title_font = title_font * max_title_width / title_width;
        if (title_font < 24) {
            title_font = 24;
        }
    }
    title_font = MaxInt(24, (int)((float)title_font * scale));

    {
        int title_y = (int)(panel.y + 12.0f * scale);
        int title_h = MaxInt(title_font, (int)(48.0f * scale));

        DrawCenteredText(title, (int)panel.x + 2, title_y + 2,
                         (int)panel.width, title_h, title_font,
                         WithAlpha(COLOR_BOARD_SHADOW, alpha * 0.85f));
        DrawCenteredText(title, (int)panel.x, title_y,
                         (int)panel.width, title_h, title_font,
                         WithAlpha(title_color, alpha));
    }

    detail_font = MaxInt(14, (int)(20.0f * scale));
    {
        int detail_y = (int)(panel.y + 64.0f * scale);
        int detail_h = MaxInt(detail_font, (int)(30.0f * scale));

        DrawCenteredText(detail, (int)panel.x + 1, detail_y + 1,
                         (int)panel.width, detail_h, detail_font,
                         WithAlpha(COLOR_BOARD_SHADOW, alpha * 0.80f));
        DrawCenteredText(detail, (int)panel.x, detail_y,
                         (int)panel.width, detail_h, detail_font,
                         WithAlpha(detail_color, alpha));
    }

    button_base = PlayAgainButtonRect(layout);
    button = ScaleRect(button_base, scale);
    {
        bool hovered = CheckCollisionPointRec(mouse, button_base);
        bool pressed = ui->press_control == UI_CONTROL_PLAY_AGAIN &&
                       IsMouseButtonDown(ui->press_button) && hovered;
        Rectangle face = button;
        Color fill = hovered ? COLOR_ACCENT : (Color){ 34, 43, 62, 240 };
        Color border = COLOR_ACCENT;
        Color label_color = hovered ? COLOR_BOARD_BACK : COLOR_ACCENT;

        if (pressed) {
            face.x += scale;
            face.y += scale;
            face.width -= 2.0f * scale;
            face.height -= 2.0f * scale;
            fill = ShadeColor(fill, 0.86f);
        }

        button_font = MaxInt(13, (int)(16.0f * scale));
        DrawRectangleRounded(face, 0.32f, 8, WithAlpha(fill, alpha));
        DrawRectangleRoundedLinesEx(face, 0.32f, 8, 2.0f,
                                    WithAlpha(border, alpha));
        DrawCenteredText("PLAY AGAIN", (int)face.x, (int)face.y,
                         (int)face.width, (int)face.height, button_font,
                         WithAlpha(label_color, alpha));
    }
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

static bool IsHandCursorTarget(const Game *game, const BoardLayout *layout,
                               Vector2 mouse)
{
    int i;
    int row = -1;
    int col = -1;

    for (i = 0; i < (int)DIFFICULTY_COUNT; i++) {
        if (CheckCollisionPointRec(mouse, DifficultyTabRect(i))) {
            return true;
        }
    }
    if (CheckCollisionPointRec(mouse, RestartButtonRect())) {
        return true;
    }
    if (IsTerminalStatus(game)) {
        return CheckCollisionPointRec(mouse, PlayAgainButtonRect(layout));
    }
    if (!MouseToCell(layout, mouse, &row, &col)) {
        return false;
    }
    return CanChordAt(game, row, col) || CanRevealCellAt(game, row, col);
}

static void UpdateMouseCursor(const Game *game, const BoardLayout *layout)
{
    static int active_cursor = -1;
    int desired_cursor = IsHandCursorTarget(game, layout, GetMousePosition())
                             ? MOUSE_CURSOR_POINTING_HAND
                             : MOUSE_CURSOR_DEFAULT;

    if (desired_cursor != active_cursor) {
        SetMouseCursor(desired_cursor);
        active_cursor = desired_cursor;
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
        bool was_flagged = game->board.cells[row][col].flagged;

        if (GameToggleFlag(game, row, col) && !was_flagged &&
            game->board.cells[row][col].flagged) {
            ui->flag_anim[row][col] = FLAG_BOUNCE_DURATION;
        }
    }

    if (ui->press_control == UI_CONTROL_NONE) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            int i;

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
            if (ui->press_control == UI_CONTROL_NONE &&
                IsTerminalStatus(game) &&
                CheckCollisionPointRec(mouse, PlayAgainButtonRect(layout))) {
                ui->press_control = UI_CONTROL_PLAY_AGAIN;
                ui->press_button = MOUSE_BUTTON_LEFT;
            }
            if (ui->press_control == UI_CONTROL_NONE &&
                !IsTerminalStatus(game) && on_cell) {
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
        case UI_CONTROL_PLAY_AGAIN:
            if (IsTerminalStatus(game) &&
                CheckCollisionPointRec(mouse, PlayAgainButtonRect(layout))) {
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
                    RevealAtCell(game, ui, ui->press_row, ui->press_col);
            }
            ClearPress(ui);
            break;
        case UI_CONTROL_CHORD:
            if (on_cell && row == ui->press_row && col == ui->press_col &&
                CanChordAt(game, ui->press_row, ui->press_col)) {
                best_time_updated =
                    ChordAtCell(game, ui, ui->press_row, ui->press_col);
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
        UpdateMouseCursor(&game, &layout);
        GameUpdate(&game, (double)frame_dt);
        UpdateUiAnimations(&ui, frame_dt);
        if (best_time_updated) {
            (void)SaveBestTimes(BEST_TIMES_PATH, game.best_seconds);
        }

        BeginDrawing();
        ClearBackground(COLOR_BACKGROUND);
        DrawHeader(&game, &ui);
        DrawHud(&game, &ui);
        DrawBoard(&game, &ui, &layout);
        DrawEndOverlay(&game, &ui, &layout);
        DrawFooter();
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
