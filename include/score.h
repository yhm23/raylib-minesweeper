#ifndef COURSE_SCORE_H
#define COURSE_SCORE_H

#include "game.h"

/* score 模块：最佳用时的文件持久化（纯 C 标准库文件 I/O，不依赖 raylib）。
 *
 * 存档文件 data/best_times.txt 只有一行：三个非负数，用空格分隔，
 * 依次是 Beginner / Intermediate / Expert 的最佳用时（秒），0 表示暂无纪录：
 *
 *     12.345 0 61.200
 *
 * 写入时固定保留三位小数（%.3f）。 */

/* 从 file_path 读取三个最佳用时并写入 best_seconds。
 * 文件不存在、无法打开，或内容不是“恰好三个有限的非负数”时，
 * 把 best_seconds 全部置 0 并返回 0；只有全部合法才写入输出并返回 1。
 * best_seconds 为空指针时什么也不做，直接返回 0。 */
int LoadBestTimes(const char *file_path, double best_seconds[DIFFICULTY_COUNT]);

/* 把三个最佳用时按 "%.3f %.3f %.3f\n" 的格式覆盖写入 file_path。
 * 依次检查 fopen、fprintf、fclose 的结果：全部成功返回 1，
 * 参数非法或任何一步失败返回 0。失败时不会修改 best_seconds。 */
int SaveBestTimes(const char *file_path,
                  const double best_seconds[DIFFICULTY_COUNT]);

#endif
