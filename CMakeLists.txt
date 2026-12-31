# ============================================================================
# 扫雷 Minesweeper · 期末项目
# C99 + raylib 6.0 + CMake + MinGW Makefiles（GCC / mingw32-make）
# ============================================================================
cmake_minimum_required(VERSION 3.24)
project(CFinalProject LANGUAGES C)

# 课程统一使用 C99；C_STANDARD_REQUIRED 防止编译器回退到旧标准。
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
# 生成 compile_commands.json，供 VS Code 的 C/C++ 扩展做代码补全。
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# raylib 以静态库方式链接：最终只生成 .exe，不需要额外携带 raylib.dll。
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build shared libraries" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "Build raylib examples" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "Build raylib games" FORCE)

# raylib 来源二选一，下面的 if 会自动判断：
#   A. 离线：把官方 raylib 6.0 源码放到 third_party/raylib/
#      （raylib 的 CMakeLists.txt 必须直接位于该目录）。
#   B. 联网：首次配置时由 FetchContent 下载固定标签 6.0 到 build/_deps/。
# 注意：GIT_TAG 固定为 raylib 6.0，不要改成其他版本。
if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/raylib/CMakeLists.txt")
    message(STATUS "raylib source: third_party/raylib (offline)")
    add_subdirectory(third_party/raylib "${CMAKE_BINARY_DIR}/raylib-local-build")
else()
    include(FetchContent)
    # 下载成功一次后不再检查远端更新，避免每次配置都访问网络。
    set(FETCHCONTENT_UPDATES_DISCONNECTED ON CACHE BOOL "Offline after initial download")
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 6.0
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
    )
    message(STATUS "raylib source: fixed Git tag 6.0 (initial download requires network)")
    FetchContent_MakeAvailable(raylib)
endif()

# 游戏可执行程序：所有参与编译的 .c 源文件都要列在这里（头文件 .h 不用加）。
add_executable(c_final_project
    src/main.c
    src/minefield.c
    src/game.c
    src/score.c
)

# include/ 加入头文件搜索路径，main.c 才能写 #include "minefield.h"。
target_include_directories(c_final_project PRIVATE "${CMAKE_SOURCE_DIR}/include")
# raylib 静态库由上面的 add_subdirectory / FetchContent 提供。
target_link_libraries(c_final_project PRIVATE raylib)

# 打开常见警告，尽早发现未初始化变量、类型不匹配等问题。
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(c_final_project PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ----------------------------------------------------------------------------
# 纯 C 单元测试：不依赖 raylib，也不会打开窗口。
# 运行方式：ctest --test-dir build --output-on-failure
# ----------------------------------------------------------------------------
include(CTest)
if(BUILD_TESTING)
    # minefield 核心逻辑测试（不链接 raylib）。
    add_executable(minefield_tests tests/test_minefield.c src/minefield.c)
    target_include_directories(minefield_tests PRIVATE "${CMAKE_SOURCE_DIR}/include")
    if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
        target_compile_options(minefield_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME minefield_logic COMMAND minefield_tests)

    # game 状态机测试（链接纯 C 的 game 与 minefield，不依赖 raylib）。
    add_executable(game_tests tests/test_game.c src/game.c src/minefield.c)
    target_include_directories(game_tests PRIVATE "${CMAKE_SOURCE_DIR}/include")
    if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
        target_compile_options(game_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME game_logic COMMAND game_tests)

    # score 存档读写测试（只链接纯 C 的 score，不依赖 raylib）。
    add_executable(score_tests tests/test_score.c src/score.c)
    target_include_directories(score_tests PRIVATE "${CMAKE_SOURCE_DIR}/include")
    if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
        target_compile_options(score_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME score_storage COMMAND score_tests)
endif()
