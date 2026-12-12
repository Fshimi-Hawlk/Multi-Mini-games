/**
    @file clientInterface.c
    @brief Tetromino Fall client interface.

    Contributors:
        - Maxime CHAUVEAU:
            - v1.1 Bugfix Patch: Stop at game over so the standalone binary works on its own.
*/
#include "core/board.h"
#include "core/game.h"
#include "core/shape.h"

#include "ui/board.h"
#include "ui/game.h"
#include "ui/shape.h"

#include "utils/configs.h"
#include "utils/types.h"

#include "networkInterface.h"
#include "paramsMenu.h"
#include "APIs/generalAPI.h"

static const int SCORE_TABLE[5] = { 0, 40, 100, 300, 1200 };

// Global params menu state for tetris
static ParamsMenu_St tetrominoFall_paramsMenu = {0};

static TetrominoFallGame_St tetrominoFall_game = {0};
static bool seeded = false;
static bool tetrominoFall_gameOver = false;

void tetrominoFall_destroy(void);

void tetrominoFall_init(void) {
    if (!seeded) {
        srand(time(NULL));
        seeded = true;
    }

    memset(&tetrominoFall_game, 0, sizeof(tetrominoFall_game));

    tetrominoFall_game.speed.duration = 1.0f;

    tetrominoFall_randomShape(&tetrominoFall_game.boardShape);
    tetrominoFall_randomShape(&tetrominoFall_game.nextBoardShape);

    tetrominoFall_readHighScore(&tetrominoFall_game.highScore);
    tetrominoFall_initBoard(tetrominoFall_game.board);
    tetrominoFall_gameOver = false;

    // Initialize params menu (settings button)
    paramsMenu_init(&tetrominoFall_paramsMenu);

}

void tetrominoFall_update(float dt) {
    if (tetrominoFall_gameOver) {
        if (IsKeyPressed(KEY_R) || IsKeyPressed(KEY_ENTER)) {
            tetrominoFall_destroy();
            tetrominoFall_init();
        }
        return;
    }

    paramsMenu_update(&tetrominoFall_paramsMenu);

    tetrominoFall_mouvement(tetrominoFall_game.board, &tetrominoFall_game.boardShape, dt);
    tetrominoFall_automaticDrop(&tetrominoFall_game.speed, &tetrominoFall_game.boardShape, dt);

    bool toppedOut = false;
    if (tetrominoFall_isOOB(tetrominoFall_game.boardShape) || tetrominoFall_isColliding(tetrominoFall_game.board, tetrominoFall_game.boardShape)) {
        tetrominoFall_game.boardShape.position.y--;
        tetrominoFall_putShapeInBoard(tetrominoFall_game.board, tetrominoFall_game.boardShape);

        tetrominoFall_game.boardShape = tetrominoFall_game.nextBoardShape;
        tetrominoFall_randomShape(&tetrominoFall_game.nextBoardShape);

        if (tetrominoFall_isColliding(tetrominoFall_game.board, tetrominoFall_game.boardShape)) {
            if (tetrominoFall_game.score > tetrominoFall_game.highScore) {
                tetrominoFall_writeHighScore(tetrominoFall_game.highScore, tetrominoFall_game.score);
                tetrominoFall_game.highScore = tetrominoFall_game.score;
            }
            toppedOut = true;
        }
    }

    int clearedCount = 0;
    tetrominoFall_handleLineClears(tetrominoFall_game.board, tetrominoFall_game.clearedLines, &clearedCount);

    tetrominoFall_game.clearedLineAmount += clearedCount;
    tetrominoFall_game.difficultyMultiplier = (int) fminf(29, tetrominoFall_game.clearedLineAmount / 10.0f);

    if (clearedCount > 0 && clearedCount <= 4) {
        tetrominoFall_game.score += SCORE_TABLE[clearedCount] * (tetrominoFall_game.difficultyMultiplier + 1);
    }

    if (clearedCount > 0 && tetrominoFall_game.clearedLineAmount % 10 == 0) {
        tetrominoFall_game.speed.duration = fmaxf(0.3f, 1.0f - 0.025f * tetrominoFall_game.difficultyMultiplier);
    }

    if (toppedOut) tetrominoFall_gameOver = true;
}

void tetrominoFall_draw(void) {
    ClearBackground(BACKGROUND_COLOR);
    DrawFPS(10, 10);

    tetrominoFall_drawBoard(tetrominoFall_game.board);
    tetrominoFall_drawPreview(tetrominoFall_game.board, tetrominoFall_game.boardShape);
    tetrominoFall_drawShape(tetrominoFall_game.boardShape);
    tetrominoFall_drawNextShape(tetrominoFall_game.nextBoardShape);

    tetrominoFall_drawInformations(
        tetrominoFall_game.score, 
        tetrominoFall_game.difficultyMultiplier,
        tetrominoFall_game.clearedLineAmount, 
        tetrominoFall_game.highScore
    );

    paramsMenu_draw(&tetrominoFall_paramsMenu);

    if (tetrominoFall_gameOver) {
        int sw = GetScreenWidth();
        int sh = GetScreenHeight();
        DrawRectangle(0, 0, sw, sh, (Color){0, 0, 0, 160});
        const char* title = "GAME OVER";
        DrawText(title, sw / 2 - MeasureText(title, 40) / 2, sh / 2 - 40, 40, RED);
        const char* hint = "R ou Entree pour rejouer";
        DrawText(hint, sw / 2 - MeasureText(hint, 20) / 2, sh / 2 + 20, 20, WHITE);
    }
}

void tetrominoFall_destroy(void) {
    paramsMenu_free(&tetrominoFall_paramsMenu);
}

GameClientInterface_St tetrominoFall_clientInterface = {
    .id = MINI_GAME_ID_TETROMINO_FALL,
    .name = "Tetromino Fall",
    .init = tetrominoFall_init,
    .onData = NULL,
    .update = tetrominoFall_update,
    .draw = tetrominoFall_draw,
    .destroy = tetrominoFall_destroy
};