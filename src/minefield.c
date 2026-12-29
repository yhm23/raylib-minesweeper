#include "minefield.h"

#include <string.h>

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
