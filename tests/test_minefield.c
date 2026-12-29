/* minefield 模块测试：初始化、边界、相邻雷计数、布雷、翻开、插旗与胜负判定。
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

static int CountMines(const Board *board)
{
    int r, c;
    int count = 0;
    for (r = 0; r < board->rows; r++) {
        for (c = 0; c < board->cols; c++) {
            if (board->cells[r][c].has_mine) {
                count++;
            }
        }
    }
    return count;
}

static int CountRevealed(const Board *board)
{
    int r, c;
    int count = 0;
    for (r = 0; r < board->rows; r++) {
        for (c = 0; c < board->cols; c++) {
            if (board->cells[r][c].revealed) {
                count++;
            }
        }
    }
    return count;
}

static int CountRevealedMines(const Board *board)
{
    int r, c;
    int count = 0;
    for (r = 0; r < board->rows; r++) {
        for (c = 0; c < board->cols; c++) {
            if (board->cells[r][c].has_mine && board->cells[r][c].revealed) {
                count++;
            }
        }
    }
    return count;
}

/* 首次点击安全区（裁剪到棋盘内）应当没有地雷。 */
static int IsSafeZoneMineFree(const Board *board, int safe_row, int safe_col)
{
    int r, c;
    for (r = safe_row - 1; r <= safe_row + 1; r++) {
        for (c = safe_col - 1; c <= safe_col + 1; c++) {
            if (BoardIsInside(board, r, c) && board->cells[r][c].has_mine) {
                return 0;
            }
        }
    }
    return 1;
}

/* 每个格子里缓存的 adjacent_mines 应与 BoardAdjacentMines 一致。 */
static int AdjacentCountsMatch(const Board *board)
{
    int r, c;
    for (r = 0; r < board->rows; r++) {
        for (c = 0; c < board->cols; c++) {
            if (board->cells[r][c].adjacent_mines !=
                (unsigned char)BoardAdjacentMines(board, r, c)) {
                return 0;
            }
        }
    }
    return 1;
}

static int SameMineLayout(const Board *first, const Board *second)
{
    int r, c;
    if (!first->mines_placed || !second->mines_placed ||
        first->rows != second->rows || first->cols != second->cols) {
        return 0;
    }
    for (r = 0; r < first->rows; r++) {
        for (c = 0; c < first->cols; c++) {
            if (first->cells[r][c].has_mine != second->cells[r][c].has_mine) {
                return 0;
            }
        }
    }
    return 1;
}

static void SetAdjacentCounts(Board *board)
{
    int r, c;
    for (r = 0; r < board->rows; r++) {
        for (c = 0; c < board->cols; c++) {
            board->cells[r][c].adjacent_mines =
                (unsigned char)BoardAdjacentMines(board, r, c);
        }
    }
}

/* 5×5 手工棋盘：第 2 列全是雷，用来验证扩散边界和胜负计数。 */
static void PrepareMineColumnBoard(Board *board)
{
    int r;
    BoardInit(board, 5, 5, 5);
    for (r = 0; r < 5; r++) {
        board->cells[r][2].has_mine = true;
    }
    SetAdjacentCounts(board);
    board->mines_placed = true;
}

int main(void)
{
    Board board;
    Board same;
    Board other;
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

    /* 布雷：首次点击安全区、总雷数、缓存计数 */
    BoardInit(&board, 9, 9, 10);
    ok &= Check(!BoardPlaceMines(NULL, 4, 4, 1u), "placement rejects null board");
    ok &= Check(!BoardPlaceMines(&board, -1, 4, 1u), "placement rejects outside click");
    ok &= Check(!board.mines_placed, "invalid placement leaves board unplaced");
    ok &= Check(BoardPlaceMines(&board, 4, 4, 0x12345678u),
                "beginner placement succeeds");
    ok &= Check(board.mines_placed, "placement marks mines_placed");
    ok &= Check(CountMines(&board) == 10, "placement creates exact mine count");
    ok &= Check(IsSafeZoneMineFree(&board, 4, 4), "first click 3x3 zone is mine-free");
    ok &= Check(AdjacentCountsMatch(&board), "placement caches adjacent mine counts");
    ok &= Check(!BoardPlaceMines(&board, 0, 0, 99u), "second placement is rejected");
    ok &= Check(CountMines(&board) == 10, "rejected second placement keeps mines");

    /* 角落安全区会裁剪到棋盘内，且种子 0 也可用 */
    BoardInit(&board, 9, 9, 10);
    ok &= Check(BoardPlaceMines(&board, 0, 0, 7u), "corner placement succeeds");
    ok &= Check(CountMines(&board) == 10 && IsSafeZoneMineFree(&board, 0, 0),
                "corner safe zone is clipped and mine-free");
    ok &= Check(AdjacentCountsMatch(&board), "corner placement counts are consistent");

    BoardInit(&board, MINEFIELD_MAX_ROWS, MINEFIELD_MAX_COLS, 99);
    ok &= Check(BoardPlaceMines(&board, MINEFIELD_MAX_ROWS - 1,
                                MINEFIELD_MAX_COLS - 1, 0u),
                "expert placement accepts seed zero");
    ok &= Check(CountMines(&board) == 99,
                "expert placement creates 99 mines");
    ok &= Check(IsSafeZoneMineFree(&board, MINEFIELD_MAX_ROWS - 1,
                                   MINEFIELD_MAX_COLS - 1),
                "expert corner safe zone is mine-free");
    ok &= Check(AdjacentCountsMatch(&board), "expert adjacent counts are consistent");

    /* 安全区外候选格不足时，布雷必须失败且不修改棋盘 */
    BoardInit(&board, 3, 3, 3);
    ok &= Check(!BoardPlaceMines(&board, 1, 1, 5u),
                "placement fails when safe zone leaves too few candidates");
    ok &= Check(!board.mines_placed && CountMines(&board) == 0,
                "failed placement leaves board unchanged");

    /* 相同种子得到相同雷图，不同种子改变雷图 */
    BoardInit(&board, 9, 9, 10);
    BoardInit(&same, 9, 9, 10);
    BoardInit(&other, 9, 9, 10);
    ok &= Check(BoardPlaceMines(&board, 4, 4, 42u), "determinism first board places");
    ok &= Check(BoardPlaceMines(&same, 4, 4, 42u), "determinism second board places");
    ok &= Check(BoardPlaceMines(&other, 4, 4, 43u), "determinism third board places");
    ok &= Check(SameMineLayout(&board, &same), "same seed gives same mine layout");
    ok &= Check(!SameMineLayout(&board, &other), "different seed gives different layout");

    /* 插旗与取消插旗：布雷之前也允许，且维护计数 */
    BoardInit(&board, 9, 9, 10);
    ok &= Check(BoardRemainingMines(&board) == 10, "remaining mines starts at total");
    ok &= Check(BoardRemainingMines(NULL) == 0, "remaining mines on null is zero");
    ok &= Check(BoardToggleFlag(&board, 0, 0), "flag toggle succeeds before placement");
    ok &= Check(board.cells[0][0].flagged && board.flagged_count == 1,
                "flag sets cell and increments count");
    ok &= Check(BoardRemainingMines(&board) == 9, "remaining mines subtracts flags");
    ok &= Check(!BoardToggleFlag(&board, -1, 0), "flag rejects outside cell");
    ok &= Check(!BoardToggleFlag(NULL, 0, 0), "flag rejects null board");
    ok &= Check(BoardToggleFlag(&board, 0, 0), "unflag toggle succeeds");
    ok &= Check(!board.cells[0][0].flagged && board.flagged_count == 0,
                "unflag clears cell and decrements count");

    /* 未布雷时开局前翻开是无效操作 */
    BoardInit(&board, 9, 9, 10);
    ok &= Check(BoardReveal(&board, 0, 0) == REVEAL_OUTCOME_NONE,
                "reveal before placement returns none");
    ok &= Check(BoardReveal(NULL, 0, 0) == REVEAL_OUTCOME_NONE,
                "reveal on null returns none");
    ok &= Check(!BoardIsWon(&board), "unplaced board is not won");

    /* 空白区扩散：第 2 列雷墙挡住向右扩散，只翻开左侧 10 格 */
    PrepareMineColumnBoard(&board);
    ok &= Check(!BoardIsWon(&board), "fresh prepared board is not won");
    ok &= Check(BoardReveal(&board, 0, 0) == REVEAL_OUTCOME_SAFE,
                "reveal zero cell returns safe");
    ok &= Check(board.revealed_count == 10 && CountRevealed(&board) == 10,
                "zero flood reveals exactly the left region");
    ok &= Check(!board.cells[0][3].revealed && !board.cells[4][4].revealed,
                "flood does not cross the mine column");
    ok &= Check(BoardReveal(&board, 0, 0) == REVEAL_OUTCOME_NONE,
                "revealed cell cannot be revealed again");

    /* 数字格只翻开自己，不触发扩散 */
    PrepareMineColumnBoard(&board);
    ok &= Check(BoardReveal(&board, 0, 1) == REVEAL_OUTCOME_SAFE,
                "reveal numbered cell returns safe");
    ok &= Check(board.revealed_count == 1 && CountRevealed(&board) == 1,
                "numbered cell does not expand");
    ok &= Check(!board.cells[0][0].revealed, "numbered reveal leaves neighbor closed");

    /* 已插旗的格子不会被翻开，也会阻止扩散进入 */
    PrepareMineColumnBoard(&board);
    ok &= Check(BoardToggleFlag(&board, 0, 1), "flag blocks flood test setup");
    ok &= Check(BoardReveal(&board, 0, 0) == REVEAL_OUTCOME_SAFE,
                "reveal zero with flagged neighbor returns safe");
    ok &= Check(board.cells[0][1].flagged && !board.cells[0][1].revealed,
                "flagged cell stays unrevealed");
    ok &= Check(board.revealed_count == 9,
                "flagged cell blocks expansion and is not counted");
    ok &= Check(BoardReveal(&board, 0, 1) == REVEAL_OUTCOME_NONE,
                "flagged cell reveal returns none");
    ok &= Check(!BoardToggleFlag(&board, 0, 0), "revealed cell cannot be flagged");

    /* 越界与已经翻开的格子都不能再翻开 */
    ok &= Check(BoardReveal(&board, -1, 0) == REVEAL_OUTCOME_NONE,
                "reveal rejects outside row");
    ok &= Check(BoardReveal(&board, 0, 5) == REVEAL_OUTCOME_NONE,
                "reveal rejects outside col");

    /* 踩雷：只翻开该雷格，不增加非雷格计数；随后显示全部雷 */
    PrepareMineColumnBoard(&board);
    ok &= Check(BoardReveal(&board, 2, 2) == REVEAL_OUTCOME_MINE,
                "reveal mine returns mine outcome");
    ok &= Check(board.cells[2][2].revealed && board.revealed_count == 0,
                "mine reveal does not increment safe reveal count");
    ok &= Check(!BoardIsWon(&board), "mine reveal does not win");
    BoardRevealAllMines(&board);
    ok &= Check(CountRevealedMines(&board) == 5, "reveal all mines shows every mine");
    ok &= Check(CountRevealed(&board) == 5, "reveal all mines touches only mines");

    /* 翻开最后一个非雷格即获胜 */
    PrepareMineColumnBoard(&board);
    for (r = 0; r < 5; r++) {
        for (c = 0; c < 5; c++) {
            if (c != 2) {
                BoardReveal(&board, r, c);
            }
        }
    }
    ok &= Check(board.revealed_count == 20 && CountRevealed(&board) == 20,
                "all safe cells are revealed");
    ok &= Check(CountRevealedMines(&board) == 0, "winning board has no revealed mine");
    ok &= Check(BoardIsWon(&board), "revealing all safe cells wins");
    ok &= Check(!BoardIsWon(NULL), "null board is not won");

    return ok ? 0 : 1;
}
