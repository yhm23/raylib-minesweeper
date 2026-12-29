# 扫雷 Minesweeper（C99 + raylib 6.0）

C 语言程序设计基础 · 期末项目：使用 **C99** 和 **raylib 6.0** 实现的图形化扫雷游戏。

> **开发中**：本项目按真实开发顺序分多次提交。目前已完成需求与模块设计，以及 `minefield` 棋盘模块的基础部分（初始化、边界判断、相邻雷计数）和对应单元测试；后续提交将完成布雷 / 翻开 / 插旗 / 胜负判定、`game` 状态机、raylib 界面和最佳用时存档。详细设计见 [`docs/DESIGN.md`](docs/DESIGN.md)。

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
├─ include/minefield.h     # 棋盘与格子的数据结构、基础接口
├─ src/minefield.c         # 棋盘初始化、边界判断、相邻雷计数
├─ src/main.c              # raylib 窗口入口（界面开发中，当前为占位画面）
├─ tests/test_minefield.c  # minefield 模块单元测试
├─ docs/DESIGN.md          # 需求与模块设计文档
├─ data/                   # 运行时数据目录（最佳用时存档，不入库）
└─ assets/                 # 资源目录（当前不使用图片 / 音频）
```

## 外部资源

- [raylib](https://www.raylib.com/) 6.0（zlib/libpng 许可证）：通过 CMake FetchContent 获取，或使用本地 `third_party/raylib/` 离线源码。
