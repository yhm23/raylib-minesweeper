#include "game.h"

#include <stddef.h>

static const DifficultyConfig DIFFICULTY_CONFIGS[DIFFICULTY_COUNT] = {
    { "Beginner", 9, 9, 10 },
    { "Intermediate", 16, 16, 40 },
    { "Expert", 16, 30, 99 }
};

const DifficultyConfig *GameDifficultyConfig(Difficulty difficulty)
{
    int index = (int)difficulty;

    if (index < 0 || index >= (int)DIFFICULTY_COUNT) {
        return NULL;
    }
    return &DIFFICULTY_CONFIGS[index];
}

/* 只重置本局数据，不改 difficulty、seed 和 best_seconds。 */
static void PrepareRound(Game *game)
{
    const DifficultyConfig *config = GameDifficultyConfig(game->difficulty);

    if (config == NULL) {
        BoardInit(&game->board, 0, 0, 0);
    } else {
        BoardInit(&game->board, config->rows, config->cols, config->mines);
    }
    game->status = GAME_STATUS_READY;
    game->elapsed_seconds = 0.0;
}

static void UpdateBestTime(Game *game)
{
    int index = (int)game->difficulty;
    double *best;

    if (index < 0 || index >= (int)DIFFICULTY_COUNT) {
        return;
    }

    best = &game->best_seconds[index];
    if (*best == 0.0 || game->elapsed_seconds < *best) {
        *best = game->elapsed_seconds;
    }
}

void GameInit(Game *game, Difficulty difficulty, unsigned int seed)
{
    int i;

    if (game == NULL || GameDifficultyConfig(difficulty) == NULL) {
        return;
    }

    game->difficulty = difficulty;
    game->seed = seed;
    for (i = 0; i < (int)DIFFICULTY_COUNT; i++) {
        game->best_seconds[i] = 0.0;
    }
    PrepareRound(game);
}

void GameRestart(Game *game)
{
    if (game == NULL) {
        return;
    }

    game->seed += 1u;
    PrepareRound(game);
}

bool GameSetDifficulty(Game *game, Difficulty difficulty)
{
    if (game == NULL || GameDifficultyConfig(difficulty) == NULL) {
        return false;
    }

    game->difficulty = difficulty;
    game->seed += 1u;
    PrepareRound(game);
    return true;
}

RevealOutcome GameRevealCell(Game *game, int row, int col)
{
    RevealOutcome outcome;

    if (game == NULL) {
        return REVEAL_OUTCOME_NONE;
    }
    if (game->status != GAME_STATUS_READY &&
        game->status != GAME_STATUS_PLAYING) {
        return REVEAL_OUTCOME_NONE;
    }
    if (!BoardIsInside(&game->board, row, col)) {
        return REVEAL_OUTCOME_NONE;
    }

    if (game->status == GAME_STATUS_READY) {
        const Cell *cell = &game->board.cells[row][col];

        /* 点到已插旗格是无操作，不能因此布雷或开始计时。 */
        if (cell->revealed || cell->flagged) {
            return REVEAL_OUTCOME_NONE;
        }
        if (!BoardPlaceMines(&game->board, row, col, game->seed)) {
            return REVEAL_OUTCOME_NONE;
        }
        game->status = GAME_STATUS_PLAYING;
        game->elapsed_seconds = 0.0;
    }

    outcome = BoardReveal(&game->board, row, col);
    if (outcome == REVEAL_OUTCOME_NONE) {
        return REVEAL_OUTCOME_NONE;
    }
    if (outcome == REVEAL_OUTCOME_MINE) {
        game->status = GAME_STATUS_LOST;
        BoardRevealAllMines(&game->board);
        return REVEAL_OUTCOME_MINE;
    }

    if (BoardIsWon(&game->board)) {
        game->status = GAME_STATUS_WON;
        UpdateBestTime(game);
    }
    return REVEAL_OUTCOME_SAFE;
}

bool GameToggleFlag(Game *game, int row, int col)
{
    if (game == NULL ||
        (game->status != GAME_STATUS_READY &&
         game->status != GAME_STATUS_PLAYING)) {
        return false;
    }
    return BoardToggleFlag(&game->board, row, col);
}

void GameUpdate(Game *game, double delta_seconds)
{
    if (game != NULL && game->status == GAME_STATUS_PLAYING &&
        delta_seconds > 0.0) {
        game->elapsed_seconds += delta_seconds;
    }
}
