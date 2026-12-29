#ifndef COURSE_MINEFIELD_H
#define COURSE_MINEFIELD_H

#include <stdbool.h>

/* 扫雷棋盘的最大容量：Expert 难度为 16 行 × 30 列。 */
#define MINEFIELD_MAX_ROWS 16
#define MINEFIELD_MAX_COLS 30

/* 一个格子的状态。 */
typedef struct Cell {
    bool has_mine;                 /* 是否是地雷 */
    bool revealed;                 /* 是否已翻开 */
    bool flagged;                  /* 是否已插旗 */
    unsigned char adjacent_mines;  /* 周围 8 格的地雷数：0–8 */
} Cell;

/* 一整块棋盘：固定容量的二维数组，实际生效范围由 rows × cols 决定。 */
typedef struct Board {
    int rows;
    int cols;
    int mine_count;      /* 总雷数 */
    int flagged_count;   /* 当前已插旗数 */
    int revealed_count;  /* 已翻开的非雷格数 */
    bool mines_placed;   /* 是否已经完成布雷（首次点击后才布雷） */
    Cell cells[MINEFIELD_MAX_ROWS][MINEFIELD_MAX_COLS];
} Board;

/* 初始化一块 rows × cols、共 mine_count 颗雷的空棋盘（尚未布雷）。
 * 参数非法（尺寸越界、雷数为负或雷数 >= 格子总数）时，
 * 把棋盘清成无效状态（rows = cols = mine_count = 0）。 */
void BoardInit(Board *board, int rows, int cols, int mine_count);

/* 判断 (row, col) 是否在棋盘内。 */
bool BoardIsInside(const Board *board, int row, int col);

/* 统计 (row, col) 周围 8 格中的地雷数（只读 has_mine，不要求已经布雷）。
 * 坐标越界时返回 0。 */
int BoardAdjacentMines(const Board *board, int row, int col);

#endif
