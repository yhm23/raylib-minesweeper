# 扫雷 Minesweeper（C99 + raylib 6.0）

C 语言程序设计基础 · 期末项目：使用 **C99** 和 **raylib 6.0** 从零实现的图形化扫雷游戏。

项目按真实开发顺序，以 M1–M9 共 9 个里程碑小步提交完成：需求与模块设计 → `minefield` 棋盘模块 → `game` 状态机 → raylib 界面与交互 → `score` 最佳用时存档 → 文档收尾。每次提交都保持可配置、可编译、测试通过；目前计划内的功能、单元测试与文档均已完成。详细的需求、模块划分、数据结构与关键流程见 [`docs/DESIGN.md`](docs/DESIGN.md)。

## 功能

- **三档经典难度**：Beginner 9×9 / 10 雷，Intermediate 16×16 / 40 雷，Expert 16×30 / 99 雷。可点击窗口顶部的难度标签，或按 `1` / `2` / `3` 切换。
- **首次点击安全**：第一次左键翻开的格子及其周围 8 格（棋盘边缘自动裁剪）不放雷，保证第一下不会踩雷。
- **翻开与数字提示**：左键翻开格子；数字 1–8 表示该格周围 8 格内的地雷数，并按经典配色显示。
- **空白区自动展开**：翻到相邻雷数为 0 的格子时，用显式栈自动展开整片空白区域（不使用递归），直到边界上的数字格。
- **插旗标记**：右键在未翻开的格子上插旗 / 取消旗；HUD 的 `MINES` 显示「总雷数 − 已插旗数」。
- **胜负判定**：翻开所有非雷格即胜利；翻到地雷即失败，并显示全部地雷的位置；终局后棋盘中央显示 `YOU WIN!` 或 `BOOM! GAME OVER` 提示层。
- **计时**：第一次成功翻开格子时开始计时，胜利时停止，界面显示到 0.1 秒。
- **最佳用时持久化**：三个难度各自记录最佳用时，胜利且刷新纪录时写入 `data/best_times.txt`，下次启动自动读回；文件缺失或损坏时按「暂无纪录」（`--`）处理。
- **重开与退出**：`R` 以当前难度重开，`Esc` 退出。
- **英文色块界面**：窗口 1000×760；标题、难度标签、HUD（`MINES` / `FLAGS` / `TIME` / `BEST`）、底部操作提示和胜负提示层全部为英文。画面只用色块与几何图形绘制，不使用图片、自定义字体和音频。

## 操作说明

| 操作 | 作用 |
| --- | --- |
| 鼠标左键点击格子 | 翻开格子（第一次翻开时布雷并开始计时） |
| 鼠标右键点击格子 | 在未翻开的格子上插旗 / 取消插旗 |
| 鼠标左键点击顶部难度标签 | 切换到该难度并开始新的一局 |
| `R` | 以当前难度重新开始 |
| `1` / `2` / `3` | 切换到 Beginner / Intermediate / Expert 并开始新的一局 |
| `Esc` | 退出程序 |

## 环境要求

- Windows 11（本项目的开发与验证环境）
- GCC（MinGW-w64，`gcc` 在 PATH 中）与 `mingw32-make`
- CMake ≥ 3.24
- Git（仅联网首次配置、下载 raylib 6.0 时需要）

## 构建、运行与测试

在仓库根目录的 PowerShell 中执行：

```powershell
# 1. 配置：生成 MinGW Makefiles 工程（首次会通过 FetchContent 下载固定标签 raylib 6.0 到 build/_deps/）
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_C_COMPILER=gcc -DCMAKE_BUILD_TYPE=Debug

# 2. 编译（开启 -Wall -Wextra -Wpedantic，目标零警告）
cmake --build build --parallel 4

# 3. 单元测试：纯 C、不依赖 raylib、不打开窗口
ctest --test-dir build --output-on-failure

# 4. 运行：请在仓库根目录执行，程序用相对路径 data/best_times.txt 读写存档
.\build\c_final_project.exe
```

**离线配置**：把官方 raylib 6.0 源码放到 `third_party/raylib/`（让 raylib 的 `CMakeLists.txt` 直接位于该目录下），`CMakeLists.txt` 会自动改用本地源码而不再联网下载。`third_party/raylib/` 已被 `.gitignore` 忽略，不会提交到仓库。

## 源码职责与目录结构

```text
├─ CMakeLists.txt          # C99、raylib 6.0、源文件列表、警告选项与 CTest 配置
├─ include/minefield.h     # 棋盘与格子的数据结构、完整棋盘接口
├─ include/game.h          # 难度配置、游戏状态机、计时与最佳用时结构
├─ include/score.h         # 最佳用时文件读写接口
├─ src/minefield.c         # 初始化、安全布雷、翻开扩散、插旗与胜负判定
├─ src/game.c              # 难度配置、状态机、首点布雷接线、计时和最佳用时比较
├─ src/score.c             # 最佳用时存档读取、格式校验与写回
├─ src/main.c              # raylib 窗口、难度标签、HUD、鼠标/键盘交互、胜负提示与最佳用时存档接入
├─ tests/test_minefield.c  # minefield 模块单元测试
├─ tests/test_game.c       # game 模块单元测试
├─ tests/test_score.c      # score 模块单元测试
├─ docs/DESIGN.md          # 需求与模块设计文档
├─ data/                   # 运行时数据目录（最佳用时存档，不入库）
└─ assets/                 # 资源目录（当前不使用图片 / 音频）
```

| 模块 | 文件 | 职责 |
| --- | --- | --- |
| `minefield` | `include/minefield.h`、`src/minefield.c` | 棋盘与格子的数据结构；初始化；首次点击 3×3 安全区布雷；相邻雷计数；翻开与空白区显式栈扩散；插旗；胜负判断。只依赖 C 标准库，不依赖 raylib |
| `game` | `include/game.h`、`src/game.c` | 三档难度配置；`READY` / `PLAYING` / `WON` / `LOST` 状态机；计时；首次翻开触发布雷；胜利时比较并更新最佳用时。依赖 `minefield`，不依赖 raylib |
| `score` | `include/score.h`、`src/score.c` | `data/best_times.txt` 的读取、格式校验与写回；处理文件缺失、内容非法与写入失败。只用标准 C 文件 I/O |
| 界面层 | `src/main.c` | raylib 窗口与主循环；鼠标 / 键盘输入；绘制棋盘、难度标签、HUD、操作提示与胜负提示层；调用 `game` 与 `score` |

## 单元测试

`ctest --test-dir build --output-on-failure` 运行 3 个测试程序，全部为纯 C、不依赖 raylib、不会打开窗口：

| 测试程序 | CTest 名称 | 覆盖内容 |
| --- | --- | --- |
| `tests/test_minefield.c` | `minefield_logic` | 初始化后的尺寸与计数；安全区 3×3 内无雷且总雷数正确；相邻雷计数；空白区扩散后的翻开数量；已翻开 / 已插旗 / 越界格不能重复翻开；插旗与取消旗的计数；翻开地雷的返回值；`BoardIsWon` 判定；失败后全部地雷可见 |
| `tests/test_game.c` | `game_logic` | 三档难度配置；初始状态为 `READY`；首次翻开后进入 `PLAYING` 且首格安全；计时只在 `PLAYING` 时累加；踩雷进入 `LOST`；翻开全部非雷格进入 `WON` 并刷新最佳用时；更慢的成绩不覆盖纪录；重开后回到 `READY` 且保留最佳用时；切换难度后棋盘尺寸与雷数正确 |
| `tests/test_score.c` | `score_storage` | 文件不存在时返回失败且输出全 0；空指针安全返回；正常保存 / 读取往返；保存格式固定为三位小数；负数、非数字、`nan` / `inf`、缺项、多余尾随内容均判为非法；写入不存在的目录返回失败 |

## 最佳用时存档

- **路径**：`data/best_times.txt`，相对仓库根目录（因此请在仓库根目录启动程序）；`data/` 下的运行数据已被 `.gitignore` 忽略，不会提交到仓库。
- **格式**：一行三个非负数，空格分隔，依次为 Beginner、Intermediate、Expert 的最佳用时（秒），保留三位小数；`0` 表示该难度暂无纪录：

```text
12.345 0 61.200
```

- **读取**：程序启动时调用 `LoadBestTimes` 读回三个纪录并显示在 HUD 的 `BEST` 一栏。文件不存在、无法打开，或内容不是「恰好三个有限的非负数」时，全部按暂无纪录处理（显示 `--`），游戏照常运行。
- **写回**：只有胜利且成绩快于已有纪录（或该难度还没有纪录）时，才更新内存中的最佳用时并调用 `SaveBestTimes` 覆盖写回文件。
- **容错**：写盘失败（例如 `data/` 目录不存在）不会让程序崩溃，新纪录在本局内仍然生效，只是不会保存到下次启动。

## 已知问题与限制

- 界面只使用英文和几何色块，不使用中文点阵字体、自定义字体、图片和音效。
- 不实现「和弦翻开」（在数字格上左右键同时按）、自定义雷数、排行榜、存档续玩等功能。
- 计时基于主循环的帧间隔累加，切换窗口或系统卡顿时可能有轻微误差，属于可接受范围。
- 首次点击安全区固定为 3×3（棋盘边缘处自动裁剪），属于经典扫雷的常见规则。
- 存档路径是相对路径：如果在仓库根目录以外启动程序，会读不到已有纪录（`BEST` 显示 `--`），刷新纪录也无法写回 `data/best_times.txt`；程序不会崩溃，其余功能正常。
