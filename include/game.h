#ifndef COURSE_GAME_H
#define COURSE_GAME_H

#include <stdbool.h>
#include "snake.h"

typedef enum GameState {
    GAME_STATE_READY = 0,
    GAME_STATE_PLAYING,
    GAME_STATE_PAUSED,
    GAME_STATE_OVER,
    GAME_STATE_WON
} GameState;

typedef struct Game {
    Snake snake;
    Point food;
    int cols;
    int rows;
    int score;
    int best_score;
    GameState state;
} Game;

/* 初始化游戏；best_score 通常来自存档。 */
void GameInit(Game *game, int cols, int rows, int best_score);

/* 重开一局，保留最高分。 */
void GameReset(Game *game);

/* READY / PAUSED -> PLAYING。 */
void GameStart(Game *game);

/* 在 PLAYING 和 PAUSED 之间切换。 */
void GameTogglePause(Game *game);

/* 请求转向；READY 和 PLAYING 状态有效。 */
bool GameSetDirection(Game *game, SnakeDirection dir);

/* 随机放置食物；棋盘已满时返回 false。 */
bool GameSpawnFood(Game *game);

/* 前进一步；吃到食物时返回 true。 */
bool GameStep(Game *game);

/* 当前等级和每步间隔（秒）。 */
int GameLevel(const Game *game);
float GameStepInterval(const Game *game);

#endif
