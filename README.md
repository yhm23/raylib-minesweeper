# 扫雷 Minesweeper（C99 + raylib 6.0）

C 语言程序设计基础 · 期末项目：使用 **C99** 和 **raylib 6.0** 实现的图形化扫雷游戏。

> **开发中**：本项目按真实开发顺序分多次提交。目前已完成需求与模块设计、`minefield` 棋盘模块、`game` 模块、raylib 完整交互界面（难度标签、居中自适应棋盘、HUD、左键翻开、右键插旗、`R` 重开、`1–3` 切换难度、胜负提示层和操作提示），以及 `score` 最佳用时存档（启动时读取 `data/best_times.txt`，胜利且刷新纪录时写回，文件缺失或损坏时按「暂无纪录」处理），并配有纯 C 单元测试。后续提交将完成文档收尾。详细设计见 [`docs/DESIGN.md`](docs/DESIGN.md)。

## 构建与测试

环境：Windows 11 · GCC（MinGW-w64）· CMake ≥ 3.24 · mingw32-make · Git。在仓库根目录的 PowerShell 中执行：

```powershell
# 配置（首次会从 GitHub 下载 raylib 6.0；也可把官方 6.0 源码放到 third_party/raylib/ 走离线路径）
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_C_COMPILER=gcc -DCMAKE_BUILD_TYPE=Debug

# 编译
cmake --build build --parallel 4

# 单元测试（纯 C，不打开窗口）
ctest --test-dir build --output-on-failure

# 运行（需在仓库根目录执行，保证 data/ 等相对路径正确）
.\build\c_final_project.exe
```

## 当前目录结构

```text
├─ CMakeLists.txt          # C99、raylib 6.0、源文件列表与 CTest 配置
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

## 外部资源

- [raylib](https://www.raylib.com/) 6.0（zlib/libpng 许可证）：通过 CMake FetchContent 获取，或使用本地 `third_party/raylib/` 离线源码。
