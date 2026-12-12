/**
    @file main.c
    @author Fshimi-Hawlk
    @date 2026-02-06
    @date 2026-04-14
    @brief Main entry point for the Tetromino Fall game, handling the game loop, input, and rendering.

    The previous main still called the pre-rename API (randomShape, mouvement,
    tetris_initBoard, …) and no longer linked. Play goes through the same
    client interface the lobby uses.

    Contributors:
        - Maxime CHAUVEAU:
            - v1.1 Bugfix Patch: Replace the outdated standalone main by one using the client interface.
*/
#include "raylib.h"
#include "utils/configs.h"

void tetrominoFall_init(void);
void tetrominoFall_update(float dt);
void tetrominoFall_draw(void);
void tetrominoFall_destroy(void);

int main(void) {
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, WINDOW_NAME);
    SetTargetFPS(60);

    tetrominoFall_init();

    while (!WindowShouldClose()) {
        tetrominoFall_update(GetFrameTime());
        BeginDrawing();
        tetrominoFall_draw();
        EndDrawing();
    }

    tetrominoFall_destroy();
    CloseWindow();
    return 0;
}
