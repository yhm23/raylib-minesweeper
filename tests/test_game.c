#include "game.h"
#include <stdio.h>
#include <stdlib.h>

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

int main(void)
{
    int ok = 1;
    srand(12345);

    /* 初始化与转向 */
    Snake snake;
    SnakeInit(&snake, (Point){5, 5}, 4, DIR_RIGHT);
    ok &= Check(snake.length == 4, "snake initial length");
    ok &= Check(snake.body[0].x == 5 && snake.body[0].y == 5, "snake head position");
    ok &= Check(!SnakeSetDirection(&snake, DIR_LEFT), "reject reverse direction");
    ok &= Check(SnakeSetDirection(&snake, DIR_UP), "accept perpendicular direction");

    Point next = SnakeNextHead(&snake);
    ok &= Check(next.x == 5 && next.y == 4, "next head follows queued direction");

    /* 移动与增长 */
    Snake moving;
    SnakeInit(&moving, (Point){5, 5}, 4, DIR_RIGHT);
    SnakeMove(&moving, (Point){6, 5}, false);
    ok &= Check(moving.length == 4, "move without growth keeps length");
    ok &= Check(moving.body[0].x == 6 && moving.body[1].x == 5, "body follows head");

    Snake growing;
    SnakeInit(&growing, (Point){5, 5}, 4, DIR_RIGHT);
    SnakeMove(&growing, (Point){6, 5}, true);
    ok &= Check(growing.length == 5, "eating grows snake");

    /* 撞墙与撞自己 */
    ok &= Check(SnakeWillHitWall((Point){-1, 0}, 10, 10), "left wall collision");
    ok &= Check(!SnakeWillHitWall((Point){0, 0}, 10, 10), "inside board is safe");

    Snake body;
    SnakeInit(&body, (Point){5, 5}, 4, DIR_RIGHT);
    ok &= Check(SnakeWillHitSelf(&body, (Point){4, 5}, false), "body collision");
    ok &= Check(!SnakeWillHitSelf(&body, (Point){2, 5}, false), "tail moves away");
    ok &= Check(SnakeWillHitSelf(&body, (Point){2, 5}, true), "tail stays when growing");

    /* 游戏初始化与食物 */
    Game game;
    GameInit(&game, 20, 15, 7);
    ok &= Check(game.state == GAME_STATE_READY, "game starts ready");
    ok &= Check(game.score == 0 && game.best_score == 7, "initial score and best");
    ok &= Check(!SnakeOccupies(&game.snake, game.food), "food not on snake");

    /* 吃到食物：加分并变长 */
    game.state = GAME_STATE_PLAYING;
    game.food = SnakeNextHead(&game.snake);
    int old_length = game.snake.length;
    GameStep(&game);
    ok &= Check(game.score == 1, "eating increases score");
    ok &= Check(game.snake.length == old_length + 1, "eating grows snake");
    ok &= Check(game.state == GAME_STATE_PLAYING || game.state == GAME_STATE_WON,
                "game continues after eating");

    /* 撞墙结束 */
    Game wall;
    GameInit(&wall, 10, 10, 0);
    wall.state = GAME_STATE_PLAYING;
    SnakeInit(&wall.snake, (Point){9, 5}, 3, DIR_RIGHT);
    GameStep(&wall);
    ok &= Check(wall.state == GAME_STATE_OVER, "wall collision ends game");

    /* 重开保留最高分 */
    GameReset(&game);
    ok &= Check(game.state == GAME_STATE_READY && game.score == 0,
                "reset clears current round");
    ok &= Check(game.best_score == 7, "reset keeps best score");

    /* 难度随分数提高 */
    game.score = 5;
    ok &= Check(GameLevel(&game) == 2, "level increases with score");
    ok &= Check(GameStepInterval(&game) < 0.18f, "interval decreases with level");

    return ok ? 0 : 1;
}
