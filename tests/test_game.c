/* game 模块测试：难度配置、状态机、首点安全、计时与最佳用时。
 * 纯 C 测试，不依赖 raylib，也不会打开窗口。 */
#include "game.h"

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

static int CountMines(const Board *board)
{
    int row, col;
    int count = 0;

    for (row = 0; row < board->rows; row++) {
        for (col = 0; col < board->cols; col++) {
            if (board->cells[row][col].has_mine) {
                count++;
            }
        }
    }
    return count;
}

static int CountRevealedMines(const Board *board)
{
    int row, col;
    int count = 0;

    for (row = 0; row < board->rows; row++) {
        for (col = 0; col < board->cols; col++) {
            if (board->cells[row][col].has_mine &&
                board->cells[row][col].revealed) {
                count++;
            }
        }
    }
    return count;
}

static int IsSafeZoneMineFree(const Board *board, int safe_row, int safe_col)
{
    int row, col;

    for (row = safe_row - 1; row <= safe_row + 1; row++) {
        for (col = safe_col - 1; col <= safe_col + 1; col++) {
            if (BoardIsInside(board, row, col) &&
                board->cells[row][col].has_mine) {
                return 0;
            }
        }
    }
    return 1;
}

static int SameMineLayout(const Board *first, const Board *second)
{
    int row, col;

    if (!first->mines_placed || !second->mines_placed ||
        first->rows != second->rows || first->cols != second->cols) {
        return 0;
    }
    for (row = 0; row < first->rows; row++) {
        for (col = 0; col < first->cols; col++) {
            if (first->cells[row][col].has_mine !=
                second->cells[row][col].has_mine) {
                return 0;
            }
        }
    }
    return 1;
}

static int IsFreshBoard(const Board *board)
{
    int row, col;

    if (board->mines_placed || board->flagged_count != 0 ||
        board->revealed_count != 0) {
        return 0;
    }
    for (row = 0; row < board->rows; row++) {
        for (col = 0; col < board->cols; col++) {
            const Cell *cell = &board->cells[row][col];
            if (cell->has_mine || cell->revealed || cell->flagged ||
                cell->adjacent_mines != 0) {
                return 0;
            }
        }
    }
    return 1;
}

static int FindFirstMine(const Board *board, int *mine_row, int *mine_col)
{
    int row, col;

    for (row = 0; row < board->rows; row++) {
        for (col = 0; col < board->cols; col++) {
            if (board->cells[row][col].has_mine) {
                *mine_row = row;
                *mine_col = col;
                return 1;
            }
        }
    }
    return 0;
}

static RevealOutcome RevealCenter(Game *game)
{
    int row = game->board.rows / 2;
    int col = game->board.cols / 2;
    return GameRevealCell(game, row, col);
}

static int RevealAllSafeCells(Game *game)
{
    int row, col;

    for (row = 0; row < game->board.rows; row++) {
        for (col = 0; col < game->board.cols; col++) {
            const Cell *cell = &game->board.cells[row][col];
            if (!cell->has_mine && !cell->revealed && !cell->flagged) {
                if (GameRevealCell(game, row, col) != REVEAL_OUTCOME_SAFE) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

int main(void)
{
    Game game;
    Game other;
    Game third;
    const DifficultyConfig *config;
    RevealOutcome outcome;
    int ok = 1;
    int row, col;
    int center_row, center_col;
    unsigned int saved_seed;

    /* 三档难度配置与非法难度。 */
    config = GameDifficultyConfig(DIFFICULTY_BEGINNER);
    ok &= Check(config != NULL && strcmp(config->name, "Beginner") == 0 &&
                    config->rows == 9 && config->cols == 9 &&
                    config->mines == 10,
                "beginner config is 9x9 with 10 mines");
    config = GameDifficultyConfig(DIFFICULTY_INTERMEDIATE);
    ok &= Check(config != NULL && strcmp(config->name, "Intermediate") == 0 &&
                    config->rows == 16 && config->cols == 16 &&
                    config->mines == 40,
                "intermediate config is 16x16 with 40 mines");
    config = GameDifficultyConfig(DIFFICULTY_EXPERT);
    ok &= Check(config != NULL && strcmp(config->name, "Expert") == 0 &&
                    config->rows == 16 && config->cols == 30 &&
                    config->mines == 99,
                "expert config is 16x30 with 99 mines");
    ok &= Check(GameDifficultyConfig((Difficulty)-1) == NULL,
                "negative difficulty has no config");
    ok &= Check(GameDifficultyConfig(DIFFICULTY_COUNT) == NULL,
                "count sentinel has no config");

    /* GameInit：初始状态、棋盘与最佳用时清零。 */
    GameInit(&game, DIFFICULTY_INTERMEDIATE, 1234u);
    ok &= Check(game.status == GAME_STATUS_READY, "new game starts ready");
    ok &= Check(game.difficulty == DIFFICULTY_INTERMEDIATE,
                "init stores selected difficulty");
    ok &= Check(game.board.rows == 16 && game.board.cols == 16 &&
                    game.board.mine_count == 40,
                "init builds board from difficulty config");
    ok &= Check(IsFreshBoard(&game.board) && !game.board.mines_placed,
                "init leaves an unplaced empty board");
    ok &= Check(NearlyEqual(game.elapsed_seconds, 0.0),
                "init resets elapsed time");
    ok &= Check(NearlyEqual(game.best_seconds[DIFFICULTY_BEGINNER], 0.0) &&
                    NearlyEqual(game.best_seconds[DIFFICULTY_INTERMEDIATE], 0.0) &&
                    NearlyEqual(game.best_seconds[DIFFICULTY_EXPERT], 0.0),
                "init clears all best times");
    ok &= Check(game.seed == 1234u, "init stores round seed");
    GameInit(NULL, DIFFICULTY_BEGINNER, 1u);
    GameInit(&game, DIFFICULTY_COUNT, 999u);
    ok &= Check(game.difficulty == DIFFICULTY_INTERMEDIATE &&
                    game.board.rows == 16 && game.seed == 1234u,
                "init ignores invalid arguments without modifying game");

    /* 首次左键：安全布雷，开始 PLAYING，计时从 0 开始。 */
    GameInit(&game, DIFFICULTY_BEGINNER, 1234u);
    center_row = game.board.rows / 2;
    center_col = game.board.cols / 2;
    outcome = GameRevealCell(&game, center_row, center_col);
    ok &= Check(outcome == REVEAL_OUTCOME_SAFE,
                "first center click is always safe");
    ok &= Check(game.status == GAME_STATUS_PLAYING,
                "successful first reveal enters playing");
    ok &= Check(game.board.mines_placed &&
                    CountMines(&game.board) == game.board.mine_count,
                "first reveal places the configured mine count");
    ok &= Check(IsSafeZoneMineFree(&game.board, center_row, center_col),
                "first click keeps its 3x3 zone mine-free");
    ok &= Check(game.board.cells[center_row][center_col].revealed,
                "first clicked cell is revealed");
    ok &= Check(NearlyEqual(game.elapsed_seconds, 0.0),
                "first reveal starts elapsed time at zero");
    ok &= Check(NearlyEqual(game.best_seconds[DIFFICULTY_BEGINNER], 0.0),
                "in-progress game has not updated best time");

    /* 相同种子得到相同雷图，不同种子得到不同雷图。 */
    GameInit(&game, DIFFICULTY_BEGINNER, 777u);
    GameInit(&other, DIFFICULTY_BEGINNER, 777u);
    GameInit(&third, DIFFICULTY_BEGINNER, 778u);
    outcome = RevealCenter(&game);
    ok &= Check(outcome == REVEAL_OUTCOME_SAFE, "deterministic first game is safe");
    outcome = RevealCenter(&other);
    ok &= Check(outcome == REVEAL_OUTCOME_SAFE, "matching seed game is safe");
    outcome = RevealCenter(&third);
    ok &= Check(outcome == REVEAL_OUTCOME_SAFE, "different seed game is safe");
    ok &= Check(SameMineLayout(&game.board, &other.board),
                "same seed reproduces the same mine layout");
    ok &= Check(!SameMineLayout(&game.board, &third.board),
                "different seed produces a different mine layout");

    /* READY 状态允许插旗；点击已插旗格不能布雷或开始游戏。 */
    GameInit(&game, DIFFICULTY_BEGINNER, 42u);
    ok &= Check(GameToggleFlag(&game, 0, 0),
                "flag toggle is allowed while ready");
    ok &= Check(game.board.cells[0][0].flagged &&
                    game.board.flagged_count == 1 &&
                    BoardRemainingMines(&game.board) == 9,
                "ready-state flag updates cell and remaining count");
    outcome = GameRevealCell(&game, 0, 0);
    ok &= Check(outcome == REVEAL_OUTCOME_NONE,
                "revealing a flagged ready cell is rejected");
    ok &= Check(game.status == GAME_STATUS_READY && !game.board.mines_placed,
                "rejected first reveal neither starts game nor places mines");
    outcome = GameRevealCell(&game, -1, 0);
    ok &= Check(outcome == REVEAL_OUTCOME_NONE &&
                    game.status == GAME_STATUS_READY &&
                    !game.board.mines_placed,
                "out-of-bounds first reveal does not place mines");
    ok &= Check(!GameToggleFlag(&game, -1, 0),
                "flag toggle rejects an outside cell");
    ok &= Check(!GameToggleFlag(NULL, 0, 0),
                "flag toggle rejects a null game");
    ok &= Check(GameToggleFlag(&game, 0, 0) &&
                    !game.board.cells[0][0].flagged &&
                    game.board.flagged_count == 0,
                "ready-state flag can be removed");

    /* 计时只在 PLAYING 累加，零、负数和终局后的增量被忽略。 */
    GameInit(&game, DIFFICULTY_BEGINNER, 1234u);
    GameUpdate(&game, 5.0);
    ok &= Check(NearlyEqual(game.elapsed_seconds, 0.0),
                "ready state ignores elapsed time");
    outcome = RevealCenter(&game);
    ok &= Check(outcome == REVEAL_OUTCOME_SAFE &&
                    game.status == GAME_STATUS_PLAYING,
                "timer test enters playing state");
    GameUpdate(&game, 0.25);
    GameUpdate(&game, 0.5);
    GameUpdate(&game, 0.0);
    GameUpdate(&game, -3.0);
    GameUpdate(NULL, 1.0);
    ok &= Check(NearlyEqual(game.elapsed_seconds, 0.75),
                "playing state accumulates only positive deltas");

    /* 踩雷：进入 LOST，显示所有地雷，并停止计时与输入。 */
    GameInit(&game, DIFFICULTY_BEGINNER, 2468u);
    outcome = RevealCenter(&game);
    ok &= Check(outcome == REVEAL_OUTCOME_SAFE &&
                    game.status == GAME_STATUS_PLAYING,
                "loss test enters playing state");
    GameUpdate(&game, 3.5);
    ok &= Check(FindFirstMine(&game.board, &row, &col),
                "loss test finds a mine");
    outcome = GameRevealCell(&game, row, col);
    ok &= Check(outcome == REVEAL_OUTCOME_MINE,
                "revealing a mine reports mine outcome");
    ok &= Check(game.status == GAME_STATUS_LOST,
                "mine reveal enters lost state");
    ok &= Check(CountRevealedMines(&game.board) == game.board.mine_count,
                "loss reveals every mine on the board");
    ok &= Check(NearlyEqual(game.elapsed_seconds, 3.5),
                "loss keeps the time recorded before the mine");
    GameUpdate(&game, 10.0);
    ok &= Check(NearlyEqual(game.elapsed_seconds, 3.5),
                "lost state ignores further time");
    ok &= Check(GameRevealCell(&game, 0, 0) == REVEAL_OUTCOME_NONE,
                "lost state rejects further reveals");
    ok &= Check(!GameToggleFlag(&game, row, col),
                "lost state rejects flag toggles");

    /* 胜利：刷新空纪录，并将成绩与已用时固定下来。 */
    GameInit(&game, DIFFICULTY_BEGINNER, 31415u);
    GameUpdate(&game, 2.0);
    outcome = RevealCenter(&game);
    ok &= Check(outcome == REVEAL_OUTCOME_SAFE &&
                    game.status == GAME_STATUS_PLAYING,
                "win test enters playing state");
    GameUpdate(&game, 0.4);
    GameUpdate(&game, 12.1);
    ok &= Check(NearlyEqual(game.elapsed_seconds, 12.5),
                "win test accumulates twelve and a half seconds");
    ok &= Check(NearlyEqual(game.best_seconds[DIFFICULTY_BEGINNER], 0.0),
                "best remains unset until victory");
    ok &= Check(RevealAllSafeCells(&game),
                "every safe cell reveals without hitting a mine");
    ok &= Check(game.status == GAME_STATUS_WON && BoardIsWon(&game.board),
                "revealing all safe cells enters won state");
    ok &= Check(NearlyEqual(game.best_seconds[DIFFICULTY_BEGINNER], 12.5),
                "first win records its elapsed time as best");
    ok &= Check(NearlyEqual(game.best_seconds[DIFFICULTY_INTERMEDIATE], 0.0) &&
                    NearlyEqual(game.best_seconds[DIFFICULTY_EXPERT], 0.0),
                "beginner win leaves other best times unset");
    GameUpdate(&game, 5.0);
    ok &= Check(NearlyEqual(game.elapsed_seconds, 12.5) &&
                    NearlyEqual(game.best_seconds[DIFFICULTY_BEGINNER], 12.5),
                "won state freezes elapsed and best times");
    ok &= Check(GameRevealCell(&game, 0, 0) == REVEAL_OUTCOME_NONE,
                "won state rejects further reveals");
    ok &= Check(!GameToggleFlag(&game, 0, 0),
                "won state rejects flag toggles");

    /* 更慢的成绩不覆盖最佳用时，更快的成绩会覆盖。 */
    GameInit(&game, DIFFICULTY_BEGINNER, 111u);
    game.best_seconds[DIFFICULTY_BEGINNER] = 30.0;
    outcome = RevealCenter(&game);
    ok &= Check(outcome == REVEAL_OUTCOME_SAFE &&
                    game.status == GAME_STATUS_PLAYING,
                "slow-score game enters playing state");
    GameUpdate(&game, 45.0);
    ok &= Check(RevealAllSafeCells(&game) &&
                    game.status == GAME_STATUS_WON,
                "slow-score game reaches victory");
    ok &= Check(NearlyEqual(game.best_seconds[DIFFICULTY_BEGINNER], 30.0),
                "slower victory keeps the existing best time");

    GameInit(&game, DIFFICULTY_BEGINNER, 222u);
    game.best_seconds[DIFFICULTY_BEGINNER] = 30.0;
    outcome = RevealCenter(&game);
    ok &= Check(outcome == REVEAL_OUTCOME_SAFE &&
                    game.status == GAME_STATUS_PLAYING,
                "fast-score game enters playing state");
    GameUpdate(&game, 9.25);
    ok &= Check(RevealAllSafeCells(&game) &&
                    game.status == GAME_STATUS_WON,
                "fast-score game reaches victory");
    ok &= Check(NearlyEqual(game.best_seconds[DIFFICULTY_BEGINNER], 9.25),
                "faster victory replaces the existing best time");

    /* 每个难度只更新自己的纪录。 */
    GameInit(&game, DIFFICULTY_EXPERT, 678u);
    game.best_seconds[DIFFICULTY_BEGINNER] = 11.0;
    game.best_seconds[DIFFICULTY_INTERMEDIATE] = 22.0;
    outcome = RevealCenter(&game);
    ok &= Check(outcome == REVEAL_OUTCOME_SAFE &&
                    game.status == GAME_STATUS_PLAYING,
                "expert win test enters playing state");
    GameUpdate(&game, 7.5);
    ok &= Check(RevealAllSafeCells(&game) &&
                    game.status == GAME_STATUS_WON,
                "expert game reaches victory");
    ok &= Check(NearlyEqual(game.best_seconds[DIFFICULTY_EXPERT], 7.5),
                "expert victory records the expert best time");
    ok &= Check(NearlyEqual(game.best_seconds[DIFFICULTY_BEGINNER], 11.0) &&
                    NearlyEqual(game.best_seconds[DIFFICULTY_INTERMEDIATE], 22.0),
                "expert victory preserves other difficulty records");

    /* 切换难度：保留最佳用时，重置棋盘、状态和计时，并推进种子。 */
    GameInit(&game, DIFFICULTY_INTERMEDIATE, 5000u);
    game.best_seconds[DIFFICULTY_BEGINNER] = 11.5;
    game.best_seconds[DIFFICULTY_INTERMEDIATE] = 22.5;
    game.best_seconds[DIFFICULTY_EXPERT] = 33.5;
    outcome = RevealCenter(&game);
    ok &= Check(outcome == REVEAL_OUTCOME_SAFE &&
                    game.status == GAME_STATUS_PLAYING,
                "difficulty-switch setup starts a game");
    GameUpdate(&game, 2.0);
    for (row = 0; row < game.board.rows; row++) {
        for (col = 0; col < game.board.cols; col++) {
            if (!game.board.cells[row][col].revealed) {
                GameToggleFlag(&game, row, col);
                row = game.board.rows;
                break;
            }
        }
    }
    ok &= Check(game.board.flagged_count == 1,
                "difficulty-switch setup places a flag");
    ok &= Check(GameSetDifficulty(&game, DIFFICULTY_EXPERT),
                "switching to expert succeeds");
    ok &= Check(game.difficulty == DIFFICULTY_EXPERT &&
                    game.board.rows == 16 && game.board.cols == 30 &&
                    game.board.mine_count == 99,
                "difficulty switch builds the expert board");
    ok &= Check(game.status == GAME_STATUS_READY &&
                    NearlyEqual(game.elapsed_seconds, 0.0) &&
                    IsFreshBoard(&game.board) && !game.board.mines_placed,
                "difficulty switch resets the round");
    ok &= Check(game.seed == 5001u,
                "difficulty switch advances the deterministic seed");
    ok &= Check(NearlyEqual(game.best_seconds[DIFFICULTY_BEGINNER], 11.5) &&
                    NearlyEqual(game.best_seconds[DIFFICULTY_INTERMEDIATE], 22.5) &&
                    NearlyEqual(game.best_seconds[DIFFICULTY_EXPERT], 33.5),
                "difficulty switch preserves every best time");
    saved_seed = game.seed;
    ok &= Check(!GameSetDifficulty(&game, DIFFICULTY_COUNT),
                "invalid difficulty switch is rejected");
    ok &= Check(game.difficulty == DIFFICULTY_EXPERT &&
                    game.seed == saved_seed && game.board.rows == 16 &&
                    game.board.cols == 30,
                "rejected difficulty switch leaves game unchanged");
    ok &= Check(!GameSetDifficulty(NULL, DIFFICULTY_BEGINNER),
                "null game cannot switch difficulty");

    /* 重开：保留最佳用时，清空本局并换一个新种子。 */
    GameInit(&game, DIFFICULTY_BEGINNER, 500u);
    game.best_seconds[DIFFICULTY_BEGINNER] = 8.75;
    game.best_seconds[DIFFICULTY_INTERMEDIATE] = 21.5;
    outcome = RevealCenter(&game);
    ok &= Check(outcome == REVEAL_OUTCOME_SAFE &&
                    game.status == GAME_STATUS_PLAYING,
                "restart setup starts a game");
    GameUpdate(&game, 2.25);
    for (row = 0; row < game.board.rows; row++) {
        for (col = 0; col < game.board.cols; col++) {
            if (!game.board.cells[row][col].revealed) {
                GameToggleFlag(&game, row, col);
                row = game.board.rows;
                break;
            }
        }
    }
    ok &= Check(game.board.revealed_count > 0 &&
                    game.board.flagged_count == 1,
                "restart setup has revealed and flagged cells");
    {
        Board previous_board = game.board;
        GameRestart(&game);
        ok &= Check(game.status == GAME_STATUS_READY &&
                        IsFreshBoard(&game.board) && !game.board.mines_placed &&
                        NearlyEqual(game.elapsed_seconds, 0.0),
                    "restart clears round status, time, flags and reveals");
        ok &= Check(game.seed == 501u,
                    "restart advances the deterministic seed");
        ok &= Check(NearlyEqual(game.best_seconds[DIFFICULTY_BEGINNER], 8.75) &&
                        NearlyEqual(game.best_seconds[DIFFICULTY_INTERMEDIATE], 21.5) &&
                        NearlyEqual(game.best_seconds[DIFFICULTY_EXPERT], 0.0),
                    "restart preserves best times");
        outcome = RevealCenter(&game);
        ok &= Check(outcome == REVEAL_OUTCOME_SAFE &&
                        game.board.mines_placed &&
                        !SameMineLayout(&previous_board, &game.board),
                    "restart deals a newly seeded mine layout");
    }
    GameRestart(NULL);

    return ok ? 0 : 1;
}
