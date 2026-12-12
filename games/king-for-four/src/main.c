/**
    @file main.c
    @author i-Charlys
    @date 2026-03-11
    @date 2026-04-14
    @brief Standalone entry point for testing the King-for-Four game.

    The previous main called kingforfour_initGame(), which is not defined.
    Local play uses the solo client interface.

    Contributors:
        - Maxime CHAUVEAU:
            - v1.1 Bugfix Patch: Rewrite the standalone entry point on top of the solo client interface.
*/
#include "raylib.h"

void kingForFour_soloInit(void);
void kingForFour_soloUpdate(float dt);
void kingForFour_soloDraw(void);
void kingForFour_soloDestroy(void);

/**
 * @brief Main function for the standalone King-for-Four test application.
 * @return 0 on successful exit, 1 on initialization error.
 */
int main(void) {
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(1280, 720, "King For Four");
    SetTargetFPS(60);

    kingForFour_soloInit();

    while (!WindowShouldClose()) {
        kingForFour_soloUpdate(GetFrameTime());
        BeginDrawing();
        kingForFour_soloDraw();
        EndDrawing();
    }

    kingForFour_soloDestroy();
    CloseWindow();
    return 0;
}
