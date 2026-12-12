/**
    @file main.c
    @brief Standalone entry point. The playable loop lives in cube_core.c
           under the name cube_standalone_main so the lobby library does not
           export a second main.

    Contributors:
        - Maxime CHAUVEAU:
            - v1.1 Bugfix Patch: Add a standalone entry point that delegates to cube_standalone_main().
*/
extern int cube_standalone_main(void);

int main(void) {
    return cube_standalone_main();
}
