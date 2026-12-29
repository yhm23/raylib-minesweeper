/* minefield 模块基础测试：初始化、边界判断、相邻雷计数。
 * 纯 C 测试，不依赖 raylib，也不会打开窗口。 */
#include "minefield.h"
#include <stdio.h>

/* 断言辅助函数：失败返回 0，main 用 ok &= ... 累积结果。 */
static int Check(int condition, const char *description)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", description);
        return 0;
    }
    printf("PASS: %s\n", description);
    return 1;
}

/* 整块棋盘（含最大容量以内的所有格子）是否都是空的初始状态。 */
static int IsEmptyBoard(const Board *board)
{
    int r, c;
    for (r = 0; r < MINEFIELD_MAX_ROWS; r++) {
        for (c = 0; c < MINEFIELD_MAX_COLS; c++) {
            const Cell *cell = &board->cells[r][c];
            if (cell->has_mine || cell->revealed || cell->flagged ||
                cell->adjacent_mines != 0) {
                return 0;
            }
        }
    }
    return 1;
}

int main(void)
{
    Board board;
    int ok = 1;
    int r, c;

    /* 正常初始化：Beginner 9×9 / 10 雷 */
    BoardInit(&board, 9, 9, 10);
    ok &= Check(board.rows == 9 && board.cols == 9, "init beginner dimensions");
    ok &= Check(board.mine_count == 10, "init stores mine count");
    ok &= Check(board.flagged_count == 0 && board.revealed_count == 0,
                "init counters are zero");
    ok &= Check(!board.mines_placed, "init does not place mines yet");
    ok &= Check(IsEmptyBoard(&board), "init clears every cell");

    /* 最大容量：Expert 16×30 / 99 雷 */
    BoardInit(&board, MINEFIELD_MAX_ROWS, MINEFIELD_MAX_COLS, 99);
    ok &= Check(board.rows == MINEFIELD_MAX_ROWS && board.cols == MINEFIELD_MAX_COLS &&
                    board.mine_count == 99,
                "init expert dimensions");
    ok &= Check(!board.cells[MINEFIELD_MAX_ROWS - 1][MINEFIELD_MAX_COLS - 1].has_mine,
                "expert board last cell is usable");

    /* 非法参数：棋盘应被清成无效状态 */
    BoardInit(&board, 0, 9, 10);
    ok &= Check(board.rows == 0 && board.cols == 0 && board.mine_count == 0,
                "reject zero rows");
    BoardInit(&board, 9, 0, 10);
    ok &= Check(board.rows == 0 && board.cols == 0, "reject zero cols");
    BoardInit(&board, MINEFIELD_MAX_ROWS + 1, 9, 10);
    ok &= Check(board.rows == 0 && board.cols == 0, "reject too many rows");
    BoardInit(&board, 9, MINEFIELD_MAX_COLS + 1, 10);
    ok &= Check(board.rows == 0 && board.cols == 0, "reject too many cols");
    BoardInit(&board, 9, 9, -1);
    ok &= Check(board.rows == 0 && board.mine_count == 0, "reject negative mine count");
    BoardInit(&board, 9, 9, 81);
    ok &= Check(board.rows == 0 && board.mine_count == 0, "reject mines occupying every cell");
    ok &= Check(IsEmptyBoard(&board), "invalid init clears every cell");
    ok &= Check(!BoardIsInside(&board, 0, 0), "invalid board has no inside cells");

    /* 边界判断 */
    BoardInit(&board, 9, 9, 10);
    ok &= Check(BoardIsInside(&board, 0, 0), "top-left corner is inside");
    ok &= Check(BoardIsInside(&board, 8, 8), "bottom-right corner is inside");
    ok &= Check(!BoardIsInside(&board, -1, 0), "negative row is outside");
    ok &= Check(!BoardIsInside(&board, 0, -1), "negative col is outside");
    ok &= Check(!BoardIsInside(&board, 9, 0), "row == rows is outside");
    ok &= Check(!BoardIsInside(&board, 0, 9), "col == cols is outside");
    ok &= Check(!BoardIsInside(NULL, 0, 0), "null board is never inside");

    /* 相邻雷计数：3×3 棋盘，手动摆放 3 颗雷 (0,0) (0,2) (2,2) */
    BoardInit(&board, 3, 3, 3);
    board.cells[0][0].has_mine = true;
    board.cells[0][2].has_mine = true;
    board.cells[2][2].has_mine = true;
    ok &= Check(BoardAdjacentMines(&board, 1, 1) == 3, "center sees three mines");
    ok &= Check(BoardAdjacentMines(&board, 0, 1) == 2, "top edge sees two mines");
    ok &= Check(BoardAdjacentMines(&board, 1, 0) == 1, "left edge sees one mine");
    ok &= Check(BoardAdjacentMines(&board, 1, 2) == 2, "right edge sees two mines");
    ok &= Check(BoardAdjacentMines(&board, 2, 1) == 1, "bottom edge sees one mine");
    ok &= Check(BoardAdjacentMines(&board, 2, 0) == 0, "bottom-left corner sees zero mines");
    ok &= Check(BoardAdjacentMines(&board, 0, 0) == 0, "mine cell does not count itself");
    ok &= Check(BoardAdjacentMines(&board, -1, 1) == 0, "count above board is zero");
    ok &= Check(BoardAdjacentMines(&board, 3, 1) == 0, "count below board is zero");
    ok &= Check(BoardAdjacentMines(&board, 1, -1) == 0, "count left of board is zero");
    ok &= Check(BoardAdjacentMines(&board, 1, 3) == 0, "count right of board is zero");
    ok &= Check(BoardAdjacentMines(NULL, 0, 0) == 0, "count on null board is zero");

    /* 2×2 全雷：每个格子周围恰好有 3 颗雷 */
    BoardInit(&board, 2, 2, 1);
    for (r = 0; r < 2; r++) {
        for (c = 0; c < 2; c++) {
            board.cells[r][c].has_mine = true;
        }
    }
    ok &= Check(BoardAdjacentMines(&board, 0, 0) == 3, "2x2 top-left sees three mines");
    ok &= Check(BoardAdjacentMines(&board, 1, 1) == 3, "2x2 bottom-right sees three mines");
    ok &= Check(BoardAdjacentMines(&board, 0, 1) == 3, "2x2 top-right sees three mines");

    return ok ? 0 : 1;
}
