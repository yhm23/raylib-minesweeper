#include "snake.h"

/* 判断两个方向是否相反。 */
static bool IsOpposite(SnakeDirection a, SnakeDirection b)
{
    return (a == DIR_UP && b == DIR_DOWN) ||
           (a == DIR_DOWN && b == DIR_UP) ||
           (a == DIR_LEFT && b == DIR_RIGHT) ||
           (a == DIR_RIGHT && b == DIR_LEFT);
}

/* 按方向计算第 i 节身体相对蛇头的位置。 */
static Point BodyOffset(Point head, SnakeDirection dir, int i)
{
    Point p = head;
    switch (dir) {
    case DIR_UP:    p.y += i; break;
    case DIR_DOWN:  p.y -= i; break;
    case DIR_LEFT:  p.x += i; break;
    case DIR_RIGHT: p.x -= i; break;
    }
    return p;
}

void SnakeInit(Snake *snake, Point head, int length, SnakeDirection dir)
{
    if (length < 1) length = 1;
    if (length > SNAKE_MAX_LENGTH) length = SNAKE_MAX_LENGTH;

    snake->length = length;
    snake->direction = dir;
    snake->next_direction = dir;
    for (int i = 0; i < length; i++) {
        snake->body[i] = BodyOffset(head, dir, i);
    }
}

bool SnakeSetDirection(Snake *snake, SnakeDirection dir)
{
    if (IsOpposite(snake->direction, dir)) return false;
    snake->next_direction = dir;
    return true;
}

Point SnakeNextHead(const Snake *snake)
{
    Point head = snake->body[0];
    switch (snake->next_direction) {
    case DIR_UP:    head.y--; break;
    case DIR_DOWN:  head.y++; break;
    case DIR_LEFT:  head.x--; break;
    case DIR_RIGHT: head.x++; break;
    }
    return head;
}

bool SnakeWillHitWall(Point head, int cols, int rows)
{
    return head.x < 0 || head.y < 0 || head.x >= cols || head.y >= rows;
}

bool SnakeWillHitSelf(const Snake *snake, Point head, bool grow)
{
    /* 不增长时尾巴会移开，因此可以进入当前尾巴所在的格子。 */
    int limit = snake->length - (grow ? 0 : 1);
    for (int i = 0; i < limit; i++) {
        if (snake->body[i].x == head.x && snake->body[i].y == head.y) return true;
    }
    return false;
}

bool SnakeOccupies(const Snake *snake, Point p)
{
    for (int i = 0; i < snake->length; i++) {
        if (snake->body[i].x == p.x && snake->body[i].y == p.y) return true;
    }
    return false;
}

void SnakeMove(Snake *snake, Point head, bool grow)
{
    snake->direction = snake->next_direction;
    if (grow && snake->length < SNAKE_MAX_LENGTH) snake->length++;

    for (int i = snake->length - 1; i > 0; i--) {
        snake->body[i] = snake->body[i - 1];
    }
    snake->body[0] = head;
}
