/**
    @file main.c
    @brief Standalone entry point. The playable loop lives in chess_core.c
           under the name chess_standalone_main so the lobby library does not
           export a second main.

    Contributors:
        - Maxime CHAUVEAU:
            - v1.1 Bugfix Patch: Add a standalone entry point that delegates to chess_standalone_main().
*/
extern int chess_standalone_main(int argc, char** argv);

int main(int argc, char** argv) {
    return chess_standalone_main(argc, argv);
}
