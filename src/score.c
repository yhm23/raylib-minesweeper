#include "score.h"

#include <ctype.h>
#include <float.h>
#include <stddef.h>
#include <stdio.h>

/* 合法的用时：不是 NaN、不是无穷大、并且不为负。
 * NaN 与任何数比较都为假，所以第一个条件就能把它挡掉；
 * +Inf 会被第二个条件挡住，-Inf 会被第一个条件挡住。 */
static int IsValidTime(double seconds)
{
    return seconds >= 0.0 && seconds <= DBL_MAX;
}

/* 把输出数组清零；指针为空时什么也不做。 */
static void ClearBestTimes(double best_seconds[DIFFICULTY_COUNT])
{
    int i;

    if (best_seconds == NULL) {
        return;
    }
    for (i = 0; i < (int)DIFFICULTY_COUNT; i++) {
        best_seconds[i] = 0.0;
    }
}

int LoadBestTimes(const char *file_path, double best_seconds[DIFFICULTY_COUNT])
{
    double values[DIFFICULTY_COUNT];
    FILE *file;
    int i;
    int ch;
    int valid;

    ClearBestTimes(best_seconds);
    if (file_path == NULL || best_seconds == NULL) {
        return 0;
    }

    file = fopen(file_path, "r");
    if (file == NULL) {
        return 0;
    }

    /* 先读到局部数组，全部检查通过后才复制给调用者，
     * 这样非法文件不会留下“读了一半”的结果。 */
    valid = 1;
    for (i = 0; i < (int)DIFFICULTY_COUNT; i++) {
        values[i] = 0.0;
        if (fscanf(file, "%lf", &values[i]) != 1 ||
            !IsValidTime(values[i])) {
            valid = 0;
            break;
        }
    }

    /* 三个数之后只允许出现空白字符；任何多余内容都判为非法。 */
    if (valid) {
        while ((ch = fgetc(file)) != EOF) {
            if (!isspace((unsigned char)ch)) {
                valid = 0;
                break;
            }
        }
        if (ferror(file)) {
            valid = 0;
        }
    }
    if (fclose(file) != 0) {
        valid = 0;
    }
    if (!valid) {
        return 0;
    }

    for (i = 0; i < (int)DIFFICULTY_COUNT; i++) {
        best_seconds[i] = values[i];
    }
    return 1;
}

int SaveBestTimes(const char *file_path,
                  const double best_seconds[DIFFICULTY_COUNT])
{
    FILE *file;
    int i;
    int ok;

    if (file_path == NULL || best_seconds == NULL) {
        return 0;
    }
    for (i = 0; i < (int)DIFFICULTY_COUNT; i++) {
        if (!IsValidTime(best_seconds[i])) {
            return 0;
        }
    }

    file = fopen(file_path, "w");
    if (file == NULL) {
        return 0;
    }

    ok = 1;
    for (i = 0; i < (int)DIFFICULTY_COUNT; i++) {
        const char *separator = (i == 0) ? "" : " ";

        if (fprintf(file, "%s%.3f", separator, best_seconds[i]) < 0) {
            ok = 0;
            break;
        }
    }
    if (ok && fputc('\n', file) == EOF) {
        ok = 0;
    }
    /* 关闭文件时也可能失败（例如磁盘已满），所以 fclose 的返回值也算数。 */
    if (fclose(file) != 0) {
        ok = 0;
    }
    return ok ? 1 : 0;
}
