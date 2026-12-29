#include "minefield.h"

#include <stdint.h>
#include <string.h>

/* xorshift32 的状态不能为 0；调用者传入 0 时改用这个非零种子。 */
#define MINEFIELD_FALLBACK_SEED 0x9E3779B9u

static uint32_t NextRandom(uint32_t *state)
{
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

void BoardInit(Board *board, int rows, int cols, int mine_count)
{
    if (board == NULL) {
        return;
    }

    memset(board, 0, sizeof(*board));

    /* 尺寸必须落在固定容量内。 */
    if (rows < 1 || rows > MINEFIELD_MAX_ROWS ||
        cols < 1 || cols > MINEFIELD_MAX_COLS) {
        return;
    }
    /* 至少留出一个安全格，否则游戏没有意义。 */
    if (mine_count < 0 || mine_count >= rows * cols) {
        return;
    }

    board->rows = rows;
    board->cols = cols;
    board->mine_count = mine_count;
}

bool BoardIsInside(const Board *board, int row, int col)
{
    return board != NULL && row >= 0 && row < board->rows &&
           col >= 0 && col < board->cols;
}

int BoardAdjacentMines(const Board *board, int row, int col)
{
    int dr, dc;
    int count = 0;

    if (!BoardIsInside(board, row, col)) {
        return 0;
    }

    for (dr = -1; dr <= 1; dr++) {
        for (dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc == 0) {
                continue;
            }
            if (BoardIsInside(board, row + dr, col + dc) &&
                board->cells[row + dr][col + dc].has_mine) {
                count++;
            }
        }
    }
    return count;
}

bool BoardPlaceMines(Board *board, int safe_row, int safe_col, unsigned int seed)
{
    int candidates[MINEFIELD_MAX_ROWS * MINEFIELD_MAX_COLS];
    int candidate_count = 0;
    int row, col, i;
    uint32_t random_state;

    if (board == NULL || !BoardIsInside(board, safe_row, safe_col) ||
        board->mines_placed) {
        return false;
    }
    if (board->mine_count < 0 || board->mine_count >= board->rows * board->cols) {
        return false;
    }

    /* 先把安全区之外的格子收集为候选下标（编码为 row * cols + col）。 */
    for (row = 0; row < board->rows; row++) {
        for (col = 0; col < board->cols; col++) {
            if (row >= safe_row - 1 && row <= safe_row + 1 &&
                col >= safe_col - 1 && col <= safe_col + 1) {
                continue;
            }
            candidates[candidate_count++] = row * board->cols + col;
        }
    }
    if (candidate_count < board->mine_count) {
        return false;
    }

    random_state = (uint32_t)seed;
    if (random_state == 0u) {
        random_state = MINEFIELD_FALLBACK_SEED;
    }

    /* 部分 Fisher–Yates：只需把前 mine_count 个位置确定下来。 */
    for (i = 0; i < board->mine_count; i++) {
        int remaining = candidate_count - i;
        int chosen = i + (int)(NextRandom(&random_state) % (uint32_t)remaining);
        int temporary = candidates[i];
        candidates[i] = candidates[chosen];
        candidates[chosen] = temporary;
    }

    for (i = 0; i < board->mine_count; i++) {
        int index = candidates[i];
        board->cells[index / board->cols][index % board->cols].has_mine = true;
    }

    for (row = 0; row < board->rows; row++) {
        for (col = 0; col < board->cols; col++) {
            board->cells[row][col].adjacent_mines =
                (unsigned char)BoardAdjacentMines(board, row, col);
        }
    }

    board->mines_placed = true;
    return true;
}

RevealOutcome BoardReveal(Board *board, int row, int col)
{
    int stack[MINEFIELD_MAX_ROWS * MINEFIELD_MAX_COLS];
    int stack_size = 0;
    int dr, dc;
    Cell *start;

    if (board == NULL || !board->mines_placed ||
        !BoardIsInside(board, row, col)) {
        return REVEAL_OUTCOME_NONE;
    }

    start = &board->cells[row][col];
    if (start->revealed || start->flagged) {
        return REVEAL_OUTCOME_NONE;
    }

    if (start->has_mine) {
        start->revealed = true;
        return REVEAL_OUTCOME_MINE;
    }

    /* 入栈时就标记为已翻开，因此每个安全格最多入栈一次。 */
    start->revealed = true;
    board->revealed_count++;
    stack[stack_size++] = row * board->cols + col;

    while (stack_size > 0) {
        int index = stack[--stack_size];
        int current_row = index / board->cols;
        int current_col = index % board->cols;

        if (board->cells[current_row][current_col].adjacent_mines != 0) {
            continue;
        }

        for (dr = -1; dr <= 1; dr++) {
            for (dc = -1; dc <= 1; dc++) {
                int next_row = current_row + dr;
                int next_col = current_col + dc;
                Cell *next;

                if ((dr == 0 && dc == 0) ||
                    !BoardIsInside(board, next_row, next_col)) {
                    continue;
                }

                next = &board->cells[next_row][next_col];
                if (!next->revealed && !next->flagged && !next->has_mine) {
                    next->revealed = true;
                    board->revealed_count++;
                    stack[stack_size++] = next_row * board->cols + next_col;
                }
            }
        }
    }

    return REVEAL_OUTCOME_SAFE;
}

bool BoardToggleFlag(Board *board, int row, int col)
{
    Cell *cell;

    if (!BoardIsInside(board, row, col)) {
        return false;
    }

    cell = &board->cells[row][col];
    if (cell->revealed) {
        return false;
    }

    if (cell->flagged) {
        cell->flagged = false;
        board->flagged_count--;
    } else {
        cell->flagged = true;
        board->flagged_count++;
    }
    return true;
}

bool BoardIsWon(const Board *board)
{
    return board != NULL && board->mines_placed &&
           board->revealed_count == board->rows * board->cols - board->mine_count;
}

void BoardRevealAllMines(Board *board)
{
    int row, col;

    if (board == NULL) {
        return;
    }

    for (row = 0; row < board->rows; row++) {
        for (col = 0; col < board->cols; col++) {
            if (board->cells[row][col].has_mine) {
                board->cells[row][col].revealed = true;
            }
        }
    }
}

int BoardRemainingMines(const Board *board)
{
    if (board == NULL) {
        return 0;
    }
    return board->mine_count - board->flagged_count;
}
