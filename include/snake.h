#ifndef COURSE_SNAKE_H
#define COURSE_SNAKE_H

#include <stdbool.h>

/* 蛇身最大长度。棋盘远小于这个值时不会触发上限。 */
#define SNAKE_MAX_LENGTH 512

/* 棋盘坐标：左上角为 (0,0)，x 向右，y 向下。 */
typedef struct Point {
    int x;
    int y;
} Point;

typedef enum SnakeDirection {
    DIR_UP = 0,
    DIR_RIGHT = 1,
    DIR_DOWN = 2,
    DIR_LEFT = 3
} SnakeDirection;

typedef struct Snake {
    Point body[SNAKE_MAX_LENGTH];   /* body[0] 是蛇头，最后一个是蛇尾 */
    int length;
    SnakeDirection direction;       /* 当前实际移动方向 */
    SnakeDirection next_direction;  /* 下一步要切换到的方向 */
} Snake;

/* 初始化一条长度至少为 1 的蛇，身体沿 dir 的反方向排开。 */
void SnakeInit(Snake *snake, Point head, int length, SnakeDirection dir);

/* 请求转向；拒绝直接 180 度反向。成功返回 true。 */
bool SnakeSetDirection(Snake *snake, SnakeDirection dir);

/* 根据 next_direction 计算下一步蛇头位置。 */
Point SnakeNextHead(const Snake *snake);

/* 判断坐标是否越出 cols x rows 的棋盘。 */
bool SnakeWillHitWall(Point head, int cols, int rows);

/* 判断下一步蛇头是否会撞到身体；不增长时蛇尾会让开。 */
bool SnakeWillHitSelf(const Snake *snake, Point head, bool grow);

/* 判断某个格子是否被蛇占用。 */
bool SnakeOccupies(const Snake *snake, Point p);

/* 把蛇头移动到 head；grow 为 true 时保留蛇尾，长度 +1。 */
void SnakeMove(Snake *snake, Point head, bool grow);

#endif
