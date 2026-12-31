/* score 模块测试：最佳用时文件的读写、格式校验与失败处理。
 * 纯 C 测试，不依赖 raylib，也不会打开窗口。
 * 临时文件都建在当前工作目录（CTest 运行时为 build/），结束时删除，
 * 不会碰仓库里真实的 data/best_times.txt。 */
#include "score.h"

#include <stdio.h>
#include <string.h>

static int Check(int condition, const char *description)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", description);
        return 0;
    }
    printf("PASS: %s\n", description);
    return 1;
}

static int NearlyEqual(double first, double second)
{
    double difference = first - second;

    if (difference < 0.0) {
        difference = -difference;
    }
    return difference < 1e-9;
}

static void SetAll(double values[DIFFICULTY_COUNT], double value)
{
    int i;

    for (i = 0; i < (int)DIFFICULTY_COUNT; i++) {
        values[i] = value;
    }
}

static int AllZero(const double values[DIFFICULTY_COUNT])
{
    int i;

    for (i = 0; i < (int)DIFFICULTY_COUNT; i++) {
        if (values[i] != 0.0) {
            return 0;
        }
    }
    return 1;
}

/* 往临时文件里写入一段原始文本，用来构造各种合法 / 非法存档。 */
static int WriteTextFile(const char *path, const char *text)
{
    FILE *file = fopen(path, "w");
    int ok;

    if (file == NULL) {
        return 0;
    }
    ok = fputs(text, file) >= 0;
    if (fclose(file) != 0) {
        ok = 0;
    }
    return ok;
}

/* 读回整个文件，用来检查保存出来的格式是不是预期的样子。 */
static int ReadTextFile(const char *path, char *buffer, size_t buffer_size)
{
    FILE *file = fopen(path, "r");
    size_t count;

    if (file == NULL) {
        return 0;
    }
    count = fread(buffer, 1, buffer_size - 1, file);
    buffer[count] = '\0';
    if (fclose(file) != 0) {
        return 0;
    }
    return 1;
}

int main(void)
{
    const char *missing_path = "test_score_missing.tmp";
    const char *data_path = "test_score_data.tmp";
    const char *missing_dir_path = "test_score_no_such_dir/best_times.txt";
    static const struct {
        const char *text;
        const char *label;
    } INVALID_CASES[] = {
        { "", "empty file" },
        { "12.345 20.500\n", "missing third value" },
        { "-1 20.5 30.25\n", "negative value" },
        { "fast 20.5 30.25\n", "non numeric first value" },
        { "12.345 nan 30.25\n", "nan value" },
        { "12.345 inf 30.25\n", "infinite value" },
        { "12.345 20.5 30.25 40.0\n", "extra trailing value" },
        { "12.345 20.5 30.25 tail\n", "trailing garbage" }
    };
    double saved[DIFFICULTY_COUNT];
    double loaded[DIFFICULTY_COUNT];
    char buffer[96];
    char description[128];
    int ok = 1;
    size_t i;

    remove(missing_path);
    remove(data_path);

    /* 1. 文件不存在：返回 0，输出数组清零。 */
    SetAll(loaded, 9.0);
    ok &= Check(LoadBestTimes(missing_path, loaded) == 0,
                "missing file reports failure");
    ok &= Check(AllZero(loaded),
                "missing file clears output to zero");

    /* 空指针：安全返回失败，不崩溃。 */
    SetAll(loaded, 9.0);
    ok &= Check(LoadBestTimes(NULL, loaded) == 0 && AllZero(loaded),
                "null path reports failure and clears output");
    ok &= Check(SaveBestTimes(NULL, saved) == 0 &&
                    SaveBestTimes(data_path, NULL) == 0,
                "save rejects null arguments");

    /* 2. 正常保存 / 读取往返。 */
    saved[0] = 12.345;
    saved[1] = 21.5;
    saved[2] = 61.2;
    ok &= Check(SaveBestTimes(data_path, saved) == 1,
                "save writes best times file");
    ok &= Check(ReadTextFile(data_path, buffer, sizeof(buffer)) &&
                    strcmp(buffer, "12.345 21.500 61.200\n") == 0,
                "saved file keeps fixed order and three decimals");
    SetAll(loaded, -1.0);
    ok &= Check(LoadBestTimes(data_path, loaded) == 1,
                "load accepts the saved file");
    ok &= Check(NearlyEqual(loaded[0], 12.345) &&
                    NearlyEqual(loaded[1], 21.5) &&
                    NearlyEqual(loaded[2], 61.2),
                "load restores saved best times");

    /* 3. 非法数值不允许写入，也不会破坏已有存档。 */
    saved[2] = -0.5;
    ok &= Check(SaveBestTimes(data_path, saved) == 0,
                "save rejects negative best time");
    ok &= Check(ReadTextFile(data_path, buffer, sizeof(buffer)) &&
                    strcmp(buffer, "12.345 21.500 61.200\n") == 0,
                "rejected save leaves previous file untouched");

    /* 4. 全 0 与首尾空白都是合法格式。 */
    SetAll(loaded, 5.0);
    ok &= Check(WriteTextFile(data_path, "0 0 0\n") &&
                    LoadBestTimes(data_path, loaded) == 1 &&
                    AllZero(loaded),
                "all zero file is valid and means no records");
    SetAll(loaded, 5.0);
    ok &= Check(WriteTextFile(data_path, "  1.5\t2.5 3.5 \n\n") &&
                    LoadBestTimes(data_path, loaded) == 1 &&
                    NearlyEqual(loaded[0], 1.5) &&
                    NearlyEqual(loaded[1], 2.5) &&
                    NearlyEqual(loaded[2], 3.5),
                "load tolerates surrounding whitespace");

    /* 5. 非法内容：返回 0，并且输出数组必须全部清零。 */
    for (i = 0; i < sizeof(INVALID_CASES) / sizeof(INVALID_CASES[0]); i++) {
        SetAll(loaded, 7.0);
        snprintf(description, sizeof(description),
                 "invalid content is rejected: %s", INVALID_CASES[i].label);
        ok &= Check(WriteTextFile(data_path, INVALID_CASES[i].text) &&
                        LoadBestTimes(data_path, loaded) == 0 &&
                        AllZero(loaded),
                    description);
    }

    /* 6. 写入不存在的目录：失败但不崩溃。 */
    saved[0] = 12.345;
    saved[1] = 0.0;
    saved[2] = 61.2;
    ok &= Check(SaveBestTimes(missing_dir_path, saved) == 0,
                "save to a missing directory reports failure");

    remove(data_path);
    remove(missing_path);
    return ok ? 0 : 1;
}
