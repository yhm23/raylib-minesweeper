# 扫雷（Minesweeper）· 需求与模块设计

> 课程：C 语言程序设计基础 · 期末大作业
> 技术栈：C99 · raylib 6.0 · CMake · MinGW-w64（GCC）· CTest · Git
> 说明：本文档最初对应课程要求的「阶段 2：需求与模块设计」，并随实现同步更新；当前内容覆盖 M1–M13 的最终实现状态。

## 1. 项目目标

从零实现一个完整的**图形化扫雷游戏**。工程上沿用课程要求的规范：C99、CMake 多文件配置、CTest 单元测试、raylib 固定 6.0；模板自带的贪吃蛇示例和课程模块已全部移除，仓库只包含扫雷自己的代码与文档。

项目重点在于 C 语言基础：结构体、数组、指针参数、多文件模块化、标准 C 文件读写，以及使用 raylib 完成基本图形界面与鼠标 / 键盘交互。

界面文字统一使用英文：raylib 默认字体只包含 ASCII 字符；同时不引入额外的字体、图片和音频素材，画面全部用色块与几何图形绘制。

## 2. 功能需求

| 编号 | 功能 | 说明 |
| --- | --- | --- |
| F1 | 三档经典难度 | Beginner 9×9 / 10 雷；Intermediate 16×16 / 40 雷；Expert 16×30 / 99 雷；顶部三个难度按钮可点击，当前难度高亮 |
| F2 | 首次点击安全 | 第一次成功翻开的格子及其周围 8 格不放雷，保证第一下不会踩雷 |
| F3 | 翻开与数字提示 | 左键按住未翻开格、仍在同一格松开才翻开；按住时格子缩小变暗，拖出后松手取消；数字表示该格周围 8 格内的地雷数（1–8） |
| F4 | 空白区自动展开与涟漪动画 | 翻开的格子相邻雷数为 0 时，自动展开相邻的 0 格和边界上的数字格（显式栈实现，不使用递归）；界面层对新翻开的格子按到触发格的距离设置递增延迟（每格 0.018 秒）并做约 0.16 秒的缩放 / 淡入动画，不改变纯 C 展开结果 |
| F5 | 插旗标记与回弹 | 右键在未翻开的格子上插旗 / 取消旗，插旗时播放 0.12 秒放大回弹；界面显示「总雷数 − 已插旗数」与已插旗数；当插旗数超过总雷数使剩余雷数为负时，`MINES` 数字变为红色提醒 |
| F6 | 胜负判定与终局反馈 | 翻开所有非雷格即胜利；翻到雷即失败并显示全部地雷位置；失败时点炸雷用红底和扩散圆环标出、插错旗格显示叉号，并给棋盘 0.2 秒轻微抖动；终局中央通过约 0.18 秒淡入 + 轻微放大（0.92 → 1.0）弹出半透明圆角卡片，显示本局用时或刷新纪录时的金色 `NEW BEST!`，并带可点击 `PLAY AGAIN` 按钮，仍可看清完整雷图 |
| F7 | 计时 | 第一次成功翻开格子时开始计时，胜利时停止；界面显示到 0.1 秒；主循环将单帧间隔裁剪到 0.1 秒以内，减少切后台或卡顿跳秒 |
| F8 | 最佳用时持久化 | 每个难度各自记录最佳用时；胜利且刷新纪录时写入 `data/best_times.txt`，程序启动时读回；刷新纪录的一局在终局卡片显示金色 `NEW BEST!`，并把 HUD 的 `BEST` 数字染成金色 |
| F9 | 重开与切换难度 | `R` 以当前难度重开；顶部 `RESTART` 按钮与终局卡片 `PLAY AGAIN` 按钮提供鼠标重开；`1` / `2` / `3` 切换难度并重开；`Esc` 退出 |
| F10 | 英文色块界面 | 标题、HUD（MINES / FLAGS / TIME / BEST）、难度按钮、RESTART 按钮、操作提示与终局卡片全部为英文；画面只用色块与几何图形 |
| F11 | 悬停与和弦翻开 | 可操作的未翻开格悬停时显示金色边框；已翻开数字格在周围旗数等于数字时，可用左键点击（按住时预览邻格）或中键点击进行和弦翻开 |
| F12 | 界面视觉打磨 | 已翻开格微弱交替底纹、未翻开格柔和细描边、地雷 45° 斜刺、圆润旗座、数字 1 px 暗色阴影与清晰字号、半透明圆角终局卡片 |
| F13 | 动态鼠标光标 | 悬停在顶部难度按钮、`RESTART`、终局卡片 `PLAY AGAIN`、可翻开的未翻开格或可和弦翻开的数字格上时显示手型光标，其他位置恢复默认箭头 |

### 非功能需求

- 只使用 C99 标准库和 raylib 6.0，不引入其他第三方库，不新增图片、字体、音频资源。
- 业务逻辑（`minefield` / `game` / `score`）不依赖 raylib，可以不开窗口、由 CTest 单独编译运行。
- 悬停、按下、涟漪、插旗回弹、踩雷抖动、爆炸标记、终局卡片动画计时、是否刷新纪录标记与光标状态等交互和界面状态只保存在 `src/main.c` 界面层，不改变纯 C 业务模块。
- 主循环将单帧时间间隔裁剪到最多 0.1 秒，避免拖动窗口或切后台回来时计时突然跳变。
- 编译开启 `-Wall -Wextra -Wpedantic`，目标是零警告。
- 任一次推送后的提交都保持可配置、可编译、测试通过。
- 不提交 `build/`、`*.exe`、`data/best_times.txt`、`third_party/raylib/`。

## 3. 模块划分

```text
                 ┌────────────────────────────────┐
                 │            src/main.c           │
                 │   raylib 窗口、输入、绘制（界面层）  │
                 └───────┬────────────────┬────────┘
                         │                │
            ┌────────────▼──────────┐  ┌──▼─────────────────┐
            │       game 模块        │  │    score 模块       │
            │   src/game.c / .h     │  │  src/score.c / .h   │
            │ 难度配置、状态机、计时、 │  │ 最佳用时的文件读写   │
            │ 最佳用时比较            │  └──┬─────────────────┘
            └────────────┬──────────┘     │
                         │ Board 结构体     │ data/best_times.txt
            ┌────────────▼──────────┐      │
            │     minefield 模块     │◄─────┘（仅 main 调用 score）
            │ src/minefield.c / .h  │
            │ 棋盘数据、布雷、翻开、   │
            │ 扩散、插旗、胜负判断     │
            └───────────────────────┘
```

| 文件 | 职责 | 依赖 |
| --- | --- | --- |
| `include/minefield.h`、`src/minefield.c` | 棋盘与格子的数据结构；初始化、安全布雷、相邻雷计数、翻开与空白区扩散、插旗、胜负判断 | 仅标准库，不依赖 raylib |
| `include/game.h`、`src/game.c` | 难度配置表；游戏状态机（READY / PLAYING / WON / LOST）；计时；首次翻开触发布雷；胜利时比较并更新最佳用时 | `minefield` |
| `include/score.h`、`src/score.c` | `data/best_times.txt` 的读取与保存；处理文件不存在、格式非法、写入失败 | 标准 C 文件 I/O |
| `src/main.c` | raylib 初始化、主循环、鼠标 / 键盘输入、顶部难度按钮与 `RESTART`、终局卡片 `PLAY AGAIN`、悬停 / 和弦 / 界面动画、终局卡片淡入缩放、动态鼠标光标、绘制棋盘与 HUD、半透明圆角终局卡片、调用 `game` 与 `score` | raylib、`game`、`score` |
| `tests/test_minefield.c` | 不开窗口，测试 `minefield` 模块 | `minefield` |
| `tests/test_game.c` | 不开窗口，测试 `game` 模块 | `game`、`minefield` |
| `tests/test_score.c` | 不开窗口，测试最佳用时读写与容错 | `score` |

> 模板自带的贪吃蛇代码（`snake.c/h`、旧 `game.c/h`、旧 `score.c/h`、`tests/test_game.c`、`tests/test_score.c`）以及课程说明文档、`tools/` 工具脚本均已删除，`CMakeLists.txt` 的 `add_executable` 与测试目标已改为扫雷自己的源文件列表。

## 4. 核心数据结构

```c
/* ---------- minefield.h ---------- */
#define MINEFIELD_MAX_ROWS 16
#define MINEFIELD_MAX_COLS 30

typedef struct Cell {
    bool has_mine;                 /* 是否是地雷 */
    bool revealed;                 /* 是否已翻开 */
    bool flagged;                  /* 是否已插旗 */
    unsigned char adjacent_mines;  /* 周围 8 格的地雷数：0–8 */
} Cell;

typedef struct Board {
    int rows;
    int cols;
    int mine_count;                /* 总雷数 */
    int flagged_count;             /* 当前已插旗数 */
    int revealed_count;            /* 已翻开的非雷格数 */
    bool mines_placed;             /* 是否已完成布雷（首次点击后才布雷） */
    Cell cells[MINEFIELD_MAX_ROWS][MINEFIELD_MAX_COLS]; /* 固定容量数组，实际使用 rows × cols */
} Board;

typedef enum RevealOutcome {
    REVEAL_OUTCOME_NONE = 0,  /* 无效操作：越界、已翻开或已插旗 */
    REVEAL_OUTCOME_SAFE,      /* 翻开了安全格 */
    REVEAL_OUTCOME_MINE       /* 翻到了地雷 */
} RevealOutcome;

/* ---------- game.h ---------- */
typedef enum Difficulty {
    DIFFICULTY_BEGINNER = 0,
    DIFFICULTY_INTERMEDIATE,
    DIFFICULTY_EXPERT,
    DIFFICULTY_COUNT
} Difficulty;

typedef enum GameStatus {
    GAME_STATUS_READY = 0,  /* 尚未第一次翻开，等待点击 */
    GAME_STATUS_PLAYING,    /* 对局进行中，计时累加 */
    GAME_STATUS_WON,        /* 胜利 */
    GAME_STATUS_LOST        /* 失败 */
} GameStatus;

typedef struct DifficultyConfig {
    const char *name;       /* 英文名，用于界面显示 */
    int rows;
    int cols;
    int mines;
} DifficultyConfig;

typedef struct Game {
    Board board;                          /* 棋盘（结构体嵌套） */
    Difficulty difficulty;                /* 当前难度 */
    GameStatus status;                    /* 当前状态 */
    double elapsed_seconds;               /* 本局已用时间（秒） */
    double best_seconds[DIFFICULTY_COUNT];/* 三个难度的最佳用时，0 表示暂无记录（数组） */
    unsigned int seed;                    /* 本局布雷用的随机种子 */
} Game;
```

**C 语言基础要素的对应关系（课程要求）**

| 要求 | 本项目的体现 |
| --- | --- |
| 结构体组织实体数据 | `Cell`、`Board`、`Game`、`DifficultyConfig` |
| 数组保存数据或状态 | `Board.cells[16][30]` 保存整个棋盘；`Game.best_seconds[3]` 保存三个难度的纪录；空白区扩散用数组当栈 |
| 指针参数修改数据 | `BoardInit(Board *board, ...)`、`BoardReveal(Board *board, ...)`、`GameRevealCell(Game *game, ...)` 等都通过指针直接修改调用者的对象 |

## 5. 关键流程

### 5.1 游戏状态机

```text
                         左键翻开普通格
     READY ───────────────────────────────► PLAYING ──翻开所有非雷格──► WON
       │                                     │
       │ 右键插旗 / 取消旗（允许）              └──────翻到地雷────────► LOST
       │
       └── R / 1 / 2 / 3 ──► READY（新的一局）

     WON / LOST ── R / 1 / 2 / 3 / PLAY AGAIN / RESTART / 难度按钮 ──► READY（新的一局）
```

- `READY`：棋盘尺寸已确定，但还没有布雷；此时允许插旗。
- `PLAYING`：第一次左键翻开安全格后进入，计时开始累加。
- `WON` / `LOST`：终局状态，不再接受翻开和插旗操作；仍可用 `R`、`1` / `2` / `3`、顶部难度按钮、`RESTART` 或终局卡片中的 `PLAY AGAIN` 按钮重开 / 切换难度。
- 对局中，顶部三个难度按钮提供与 `1` / `2` / `3` 等价的鼠标切换；`RESTART` 按钮提供与 `R` 等价的鼠标重开。

### 5.2 首次点击安全布雷

1. `READY` 状态下第一次成功翻开（左键按住并在同一格松开确认）`(row, col)` 时，把该格及其周围 8 格（棋盘内）划为安全区；
2. 把安全区以外的格子下标收集到候选数组，用 xorshift32 伪随机数对候选数组做部分 Fisher–Yates 洗牌，取前 `mine_count` 个格子放雷；
3. 遍历每个格子，统计其周围 8 格中的地雷数，写入 `adjacent_mines`；
4. 状态 `READY → PLAYING`，`elapsed_seconds = 0`，随后按正常流程翻开这次点击的格子。

三档难度下候选格数量分别为 72 / 247 / 471，都大于各自的雷数（10 / 40 / 99），因此安全区一定放得下。布雷使用的随机数由 `game->seed` 驱动，便于单元测试得到确定结果。

### 5.3 翻开与空白区扩散

- 越界、已翻开、已插旗的格子：忽略，返回 `REVEAL_OUTCOME_NONE`。
- 是地雷：翻开该格，返回 `REVEAL_OUTCOME_MINE`。
- 不是地雷：从该格开始用**显式栈**（`int stack[MINEFIELD_MAX_ROWS * MINEFIELD_MAX_COLS]`）做扩散：
  1. 入栈时立即把格子标记为已翻开并让 `revealed_count` 加 1，保证每个格子最多入栈一次；
  2. 弹出格子；如果它的 `adjacent_mines == 0`，把周围 8 个未翻开、未插旗的格子入栈；
  3. 栈空时结束，返回 `REVEAL_OUTCOME_SAFE`。
- 每次成功翻开后检查：`revealed_count == rows * cols - mine_count` 即翻开全部非雷格，判定胜利。

### 5.4 胜负与最佳用时

- 翻开地雷：`status = GAME_STATUS_LOST`，并调用 `BoardRevealAllMines` 显示所有地雷。
- 翻开最后一个非雷格：`status = GAME_STATUS_WON`，停止计时；若 `best_seconds[difficulty] == 0` 或 `elapsed_seconds < best_seconds[difficulty]`，则更新最佳用时并提示保存纪录。界面层在翻开或和弦后检测到这一局刷新了最佳用时，就把 `UiState.is_new_best` 置为 `true`，胜利卡片显示金色 `NEW BEST! 12.3s`，HUD 的 `BEST` 数字也染成金色；未刷新纪录或失败时卡片显示 `TIME 12.3s`。
- 计时由主循环每帧调用 `GameUpdate(Game *game, double delta_seconds)` 累加，只对 `PLAYING` 状态生效；传入前将单帧间隔裁剪到 `[0, 0.1]` 秒，降低拖动窗口或切后台回来时的跳秒。
- 失败时界面层记录点炸的雷坐标，并在终局绘制红底与扩散圆环；插错旗的格子绘制叉号，同时触发 0.2 秒棋盘抖动。终局卡片采用半透明圆角样式，不铺满棋盘，让完整雷图保持可见；终局出现时卡片在约 0.18 秒内淡入并从 0.92 轻微放大到 1.0，底部 `PLAY AGAIN` 按钮按下时轻微下沉，仍在按钮内松开才以当前难度重开。

## 6. 文件持久化设计

- 文件路径：`data/best_times.txt`（相对仓库根目录；`data/` 已在 `.gitignore` 中忽略个人数据）。
- 文件格式：一行三个非负数，以空格分隔，依次为 Beginner、Intermediate、Expert 的最佳用时（秒）：

```text
12.345 0 61.200
```

- `0` 表示该难度暂无记录；写入时保留三位小数（`%.3f`）。
- 读取 `LoadBestTimes(const char *file_path, double best_seconds[DIFFICULTY_COUNT])`：
  - 文件不存在或无法打开：输出数组全部置 0，返回 0；
  - 用 `fscanf` 读取三个 `double`，并检查是否有非数字输入、负数、缺少数据或多余的尾随内容；
  - 只有格式完全合法才写入输出数组并返回 1，否则输出数组保持全 0。
- 保存 `SaveBestTimes(const char *file_path, const double best_seconds[DIFFICULTY_COUNT])`：检查 `fopen`、`fprintf`、`fclose` 的返回值，成功返回 1，失败返回 0。
- 保存失败（例如目录不存在）只影响纪录落盘，不会让程序崩溃，内存中的最佳用时仍在本局有效。

## 7. 界面与操作

- 窗口 1000×760，标题 `C Programming Final Project - Minesweeper`。
- 顶部左侧为标题 `MINESWEEPER`，右侧依次是三个可点击难度按钮（`1 Beginner`、`2 Intermediate`、`3 Expert`，附尺寸 / 雷数信息，当前难度高亮）和 `RESTART` 按钮；按钮按下时也有轻微位移反馈。
- 标题下方为四张 HUD 卡片：`MINES`（剩余雷数 = 总雷数 − 已插旗数）、`FLAGS`（已插旗数）、`TIME`（本局用时）、`BEST`（当前难度最佳用时，暂无显示 `--`）。当 `MINES` 为负数时，数字使用 `COLOR_FLAG` 红色提醒。
- 中部为居中的棋盘，格子大小根据难度和窗口大小自动计算。未翻开格为浅灰色圆角方块并带柔和细描边；悬停时显示金色边框，按下时缩小变暗；已翻开格带极其轻微的交替底纹，数字 1–8 使用经典配色并带 1 px 暗色阴影；旗子为红色三角配圆润旗座；地雷为带横竖与 45° 斜刺的深色圆形。
- 对局中，满足条件的已翻开数字格按住左键时会显示邻格和弦预览；翻开空白区时，新翻开的格子按与触发格的距离依次缩放 / 淡入。插旗有 0.12 秒放大回弹；踩雷有 0.2 秒棋盘抖动，点炸雷显示红底与扩散圆环，插错旗格显示叉号。
- 动态鼠标光标：悬停在顶部难度按钮、`RESTART`、终局卡片 `PLAY AGAIN`、可翻开的未翻开格或可和弦翻开的数字格上时显示手型光标（`MOUSE_CURSOR_POINTING_HAND`），其他位置恢复默认箭头（`MOUSE_CURSOR_DEFAULT`）；界面只在目标状态变化时调用 `SetMouseCursor`。
- 底部为操作提示：`Left: reveal / chord  |  Right: flag  |  R: restart  |  1-3: difficulty  |  Esc: quit`。
- 胜利 / 失败后，棋盘中央以约 0.18 秒淡入 + 轻微放大（0.92 → 1.0）弹出半透明圆角卡片：显示 `YOU WIN!` 或 `BOOM! GAME OVER` 以及本局用时 `TIME 12.3s`；若刷新最佳用时，胜利卡片显示金色 `NEW BEST! 12.3s`，HUD 的 `BEST` 数字也变金。卡片底部有 `PLAY AGAIN` 按钮（按住时轻微下沉，仍在按钮内松开才以当前难度重开）；卡片不铺满整块棋盘，透过它仍可看到完整雷图。

| 输入 | 作用 |
| --- | --- |
| 鼠标左键按住未翻开格，仍在同一格松开 | 翻开格子；按住时缩小凹陷，拖到别格松手取消；第一次翻开才会布雷并开始计时 |
| 鼠标左键点击已翻开的数字格（周围旗数匹配时） | 和弦翻开其余相邻未翻开格；按住左键时预览将被翻开的邻格 |
| 鼠标中键点击已翻开的数字格（周围旗数匹配时） | 执行和弦翻开 |
| 鼠标右键点击格子 | 插旗 / 取消插旗 |
| 鼠标左键点击顶部难度按钮 | 切换该难度并开始新的一局（终局时也可用） |
| 鼠标左键点击 `RESTART` | 以当前难度重新开始（终局时也可用） |
| 鼠标左键点击终局卡片中的 `PLAY AGAIN` | 以当前难度重新开始（按住后需在按钮内松开） |
| `R` | 以当前难度重新开始 |
| `1` / `2` / `3` | 切换 Beginner / Intermediate / Expert 并重新开始 |
| `Esc` | 退出程序 |

## 8. 测试计划

所有测试都用纯 C 编写、不依赖 raylib、不会打开窗口，通过 `ctest --test-dir build --output-on-failure` 运行。

| 测试程序 | CTest 名称 | 覆盖内容 |
| --- | --- | --- |
| `tests/test_minefield.c` | `minefield_logic` | 初始化后的尺寸与计数；安全区 3×3 内无雷且总雷数正确；相邻雷计数；空白区扩散后翻开数量正确；已翻开 / 已插旗 / 越界格不能重复翻开；插旗与取消旗的计数；翻开地雷的返回值；`BoardIsWon` 的判定；失败后全部地雷可见 |
| `tests/test_game.c` | `game_logic` | 三档难度配置；初始状态为 `READY`；首次翻开后进入 `PLAYING` 且首格安全；计时只在 `PLAYING` 时累加；踩雷进入 `LOST`；翻开全部非雷格进入 `WON` 并刷新最佳用时；更慢的成绩不覆盖纪录；重开后状态回到 `READY` 且保留最佳用时；切换难度后棋盘尺寸与雷数正确 |
| `tests/test_score.c` | `score_storage` | 文件不存在时返回 0 且输出全 0；正常保存 / 读取往返；负数、非数字、缺项、多余尾随内容均判为非法；写入不存在目录返回失败 |

## 9. 实施里程碑

按真实开发顺序分多次小步提交，每次提交都是当时已完成、可编译、测试通过的状态。

| 阶段 | 内容 | 状态 |
| --- | --- | --- |
| M1 | 导入课程模板，打通 CMake + GCC + CTest 基线 | 已完成 |
| M2 | 需求与模块设计文档（本文件） | 已完成 |
| M3 | `minefield` 数据结构与基础接口：初始化、边界判断、相邻雷计数，登记 CMake 与 CTest | 已完成 |
| M4 | `minefield` 完整逻辑：安全布雷、翻开与空白区扩散、插旗、胜负判断及单元测试 | 已完成 |
| M5 | `game` 模块：难度配置、状态机、计时、最佳用时比较；接入 `minefield` 并补充 CMake 多文件配置与单元测试 | 已完成 |
| M6 | raylib 界面：窗口、棋盘绘制、鼠标左键翻开、HUD 与操作提示 | 已完成 |
| M7 | 完整交互：右键插旗、R 重开、1 / 2 / 3 切换难度、胜负提示层、计时显示 | 已完成 |
| M8 | `score` 模块：最佳用时文件读写与容错，接入界面并补充测试 | 已完成 |
| M9 | 完善 README（功能、运行、源码职责、操作、测试、已知问题），干净目录复验并收尾 | 已完成 |
| M10 | 顶部难度按钮与 RESTART、悬停高亮、按下缩小与同格松手确认、拖出取消、左键 / 中键和弦及邻格预览、帧间隔上限 0.1 秒 | 已完成 |
| M11 | 翻开涟漪动画、插旗 0.12 秒回弹、踩雷 0.2 秒抖动与扩散圆环、点炸雷与错旗的终局区分 | 已完成 |
| M12 | 微弱交替底纹、柔和未翻开边缘、45° 斜刺地雷、圆润旗座、数字阴影与字号、半透明圆角终局卡片；同步 README 与设计文档 | 已完成 |
| M13 | 终局卡片用时 / `NEW BEST!` 与 `PLAY AGAIN` 按钮、负 `MINES` 红字提醒、动态手型光标、终局卡片 0.18 秒淡入缩放；同步 README 与设计文档 | 已完成 |

## 10. 取舍与已知限制

- 界面只使用英文和几何色块，不使用中文点阵字体、自定义字体、图片和音效；鼠标光标只使用 raylib 内置的默认箭头与手型两种形状。
- 已支持和弦翻开（数字格周围旗数匹配时，左键点击或中键点击；按住左键可预览邻格）；不实现自定义雷数、排行榜、存档续玩等功能。
- 计时基于主循环的帧间隔累加；主循环已将单帧间隔裁剪到最多 0.1 秒以减少切后台或卡顿跳秒，但仍可能有轻微误差，属于可接受范围。
- 所有动画均为 `src/main.c` 界面层的视觉反馈，不参与纯 C 模块的规则判定或单元测试；终局卡片动画计时、是否刷新纪录标记与光标状态也仅保存在界面层的 `UiState` 中。
- 首次点击安全区固定为 3×3（棋盘边缘处自动裁剪），属于经典扫雷的常见规则。
