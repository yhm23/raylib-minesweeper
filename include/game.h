#ifndef COURSE_GAME_H
#define COURSE_GAME_H

#include "minefield.h"

#include <stdbool.h>

/* 三档经典扫雷难度。 */
typedef enum Difficulty {
    DIFFICULTY_BEGINNER = 0,
    DIFFICULTY_INTERMEDIATE,
    DIFFICULTY_EXPERT,
    DIFFICULTY_COUNT
} Difficulty;

/* 游戏状态机。 */
typedef enum GameStatus {
    GAME_STATUS_READY = 0,  /* 已选难度，等待第一次左键翻开 */
    GAME_STATUS_PLAYING,    /* 对局进行中，计时累加 */
    GAME_STATUS_WON,        /* 已翻开全部非雷格 */
    GAME_STATUS_LOST        /* 已翻到地雷 */
} GameStatus;

/* 一个难度对应的棋盘尺寸和雷数；name 用于英文界面显示。 */
typedef struct DifficultyConfig {
    const char *name;
    int rows;
    int cols;
    int mines;
} DifficultyConfig;

/* 一整局游戏：嵌套棋盘、状态、计时、各难度最佳用时和本局布雷种子。 */
typedef struct Game {
    Board board;
    Difficulty difficulty;
    GameStatus status;
    double elapsed_seconds;
    double best_seconds[DIFFICULTY_COUNT]; /* 0 表示该难度暂无纪录 */
    unsigned int seed;
} Game;

/* 返回难度配置表项；难度非法时返回 NULL。 */
const DifficultyConfig *GameDifficultyConfig(Difficulty difficulty);

/* 初始化整局游戏：棋盘清空且尚未布雷，状态为 READY，计时清零，
 * 三个难度的最佳用时全部清零，并保存本局随机种子。
 * game 为空或 difficulty 非法时不做修改。 */
void GameInit(Game *game, Difficulty difficulty, unsigned int seed);

/* 以当前难度重开：保留 best_seconds，计时与棋盘清零，状态回到 READY，
 * 并把 seed 增加 1，让下一局得到不同的可复现雷图。 */
void GameRestart(Game *game);

/* 切换难度并开始新的一局，保留三个难度的最佳用时。
 * 难度非法或 game 为空时返回 false，且不修改当前对局。 */
bool GameSetDifficulty(Game *game, Difficulty difficulty);

/* 翻开 (row, col)。
 * READY 状态下首次翻开先在该格周围 3×3 安全区外布雷，再进入 PLAYING；
 * 踩雷进入 LOST 并显示全部地雷；翻开最后一个非雷格进入 WON，
 * 并在更快时更新当前难度的最佳用时。终局或无效点击返回 NONE。 */
RevealOutcome GameRevealCell(Game *game, int row, int col);

/* 在 READY / PLAYING 状态切换插旗；终局、越界或已翻开格返回 false。 */
bool GameToggleFlag(Game *game, int row, int col);

/* 主循环每帧调用：只有 PLAYING 状态且 delta_seconds > 0 时累加计时。 */
void GameUpdate(Game *game, double delta_seconds);

#endif
