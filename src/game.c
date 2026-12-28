#include "game.h"
#include <stdlib.h>

bool GameSpawnFood(Game *game)
{
    if (game->cols <= 0 || game->rows <= 0) {
        game->food = (Point){-1, -1};
        return false;
    }

    int total = game->cols * game->rows;
    if (game->snake.length >= total) {
        game->food = (Point){-1, -1};
        return false;
    }

    /* 随机尝试若干次；棋盘快满时命中率会下降。 */
    for (int attempt = 0; attempt < total * 2; attempt++) {
        Point p;
        p.x = rand() % game->cols;
        p.y = rand() % game->rows;
        if (!SnakeOccupies(&game->snake, p)) {
            game->food = p;
            return true;
        }
    }

    /* 随机尝试失败时线性扫描，保证有空位就一定能找到。 */
    for (int y = 0; y < game->rows; y++) {
        for (int x = 0; x < game->cols; x++) {
            Point p = {x, y};
            if (!SnakeOccupies(&game->snake, p)) {
                game->food = p;
                return true;
            }
        }
    }

    game->food = (Point){-1, -1};
    return false;
}

void GameInit(Game *game, int cols, int rows, int best_score)
{
    game->cols = cols;
    game->rows = rows;
    game->best_score = best_score;
    GameReset(game);
}

void GameReset(Game *game)
{
    Point head = {game->cols / 2, game->rows / 2};
    SnakeInit(&game->snake, head, 4, DIR_RIGHT);
    game->score = 0;
    game->state = GAME_STATE_READY;
    (void)GameSpawnFood(game);
}

void GameStart(Game *game)
{
    if (game->state == GAME_STATE_READY || game->state == GAME_STATE_PAUSED) {
        game->state = GAME_STATE_PLAYING;
    }
}

void GameTogglePause(Game *game)
{
    if (game->state == GAME_STATE_PLAYING) {
        game->state = GAME_STATE_PAUSED;
    } else if (game->state == GAME_STATE_PAUSED) {
        game->state = GAME_STATE_PLAYING;
    }
}

bool GameSetDirection(Game *game, SnakeDirection dir)
{
    if (game->state != GAME_STATE_READY && game->state != GAME_STATE_PLAYING) {
        return false;
    }
    return SnakeSetDirection(&game->snake, dir);
}

bool GameStep(Game *game)
{
    if (game->state != GAME_STATE_PLAYING) return false;

    Point head = SnakeNextHead(&game->snake);
    bool grow = (head.x == game->food.x && head.y == game->food.y);

    if (SnakeWillHitWall(head, game->cols, game->rows) ||
        SnakeWillHitSelf(&game->snake, head, grow)) {
        game->state = GAME_STATE_OVER;
        return false;
    }

    SnakeMove(&game->snake, head, grow);
    if (!grow) return false;

    game->score++;
    if (!GameSpawnFood(game)) {
        game->state = GAME_STATE_WON;
    }
    return true;
}

int GameLevel(const Game *game)
{
    return 1 + game->score / 5;
}

float GameStepInterval(const Game *game)
{
    float interval = 0.18f - 0.012f * (float)(GameLevel(game) - 1);
    return interval < 0.07f ? 0.07f : interval;
}
