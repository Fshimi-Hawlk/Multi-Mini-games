/**
    @file game.c
    @author Léandre BAUDET
    @date 2026-04-07
    @date 2026-04-14
    @brief Implementation of core gameplay logic for the Snake mini-game.

    Contributors:
        - Maxime CHAUVEAU:
            - v1.1 Bugfix Patch: Fix tail collision and the full-board case.
*/
#include "core/game.h"
#include "utils/common.h"

bool snake_isOOB(iVector2 coord) {
    return coord.x < 0 || coord.x >= SIZE_BOARD || coord.y < 0 || coord.y >= SIZE_BOARD;
}

bool snake_selfCollision(const Snake_St* const snake, iVector2 nextHeadPos) {
    /* The list head is the tail of the snake. It vacates its cell on this
     * tick unless the move eats, and a cell cannot be both the tail and an
     * apple, so stepping onto the tail is legal. */
    SnakeBodyPart_St* temp = (snake->head != NULL) ? snake->head->suivant : NULL;
    for (int i = 1; i < snake->bodyLength && temp != NULL; i++) {
        if (nextHeadPos.x == temp->coord.x && nextHeadPos.y == temp->coord.y) {
            return true;
        }
        temp = temp->suivant;
    }
    return false;
}

int snake_initBoard(Board_t board, const Snake_St* const snake) {
    for (int i = 0; i < SIZE_BOARD; i++) {
        for (int j = 0; j < SIZE_BOARD; j++) {
            board[i][j] = GAME_TILE_GRASS;
        }
    }

    SnakeBodyPart_St* temp = snake->head;
    for (int i = 0; i < snake->bodyLength - 1 && temp != NULL; i++) {
        board[temp->coord.y][temp->coord.x] = GAME_TILE_BODY;
        temp = temp->suivant;
    }
    
    board[snake->tail->coord.y][snake->tail->coord.x] = GAME_TILE_HEAD;

    return 0;
}

void snake_updateBoard(Board_t board, const Snake_St* const snake) {
    SnakeBodyPart_St* temp = snake->head;
    for (int i = 0; i < snake->bodyLength && temp != NULL; i++) {
        board[temp->coord.y][temp->coord.x] = GAME_TILE_BODY;
        temp = temp->suivant;
    }
}

static bool snake_cellOccupied(const Board_t board, int x, int y) {
    int tile = board[y][x];
    return tile == GAME_TILE_HEAD || tile == GAME_TILE_BODY || tile == GAME_TILE_APPLE;
}

bool snake_spawnApple(Board_t board) {
    int freeCells = 0;
    for (int y = 0; y < SIZE_BOARD; y++) {
        for (int x = 0; x < SIZE_BOARD; x++) {
            if (!snake_cellOccupied(board, x, y)) freeCells++;
        }
    }
    if (freeCells == 0) return false;

    int pick = rand() % freeCells;
    for (int y = 0; y < SIZE_BOARD; y++) {
        for (int x = 0; x < SIZE_BOARD; x++) {
            if (snake_cellOccupied(board, x, y)) continue;
            if (pick == 0) {
                board[y][x] = GAME_TILE_APPLE;
                return true;
            }
            pick--;
        }
    }
    return false;
}

void snake_writeRecord(int highScore) {
    FILE *fd = fopen(ASSET_PATH "highScore.txt", "w");
    if (!fd) {
        return;
    }

    fprintf(fd, "%d", highScore);
    fclose(fd);
}

int snake_readRecord(void) {
    int highScore = 0;

    FILE *fd = fopen(ASSET_PATH "highScore.txt", "r");
    if (!fd) {
        return highScore;
    }

    if (fscanf(fd, "%d", &highScore) != 1) {
        highScore = 0;
    }
    fclose(fd);

    return highScore;
}

bool snake_mouvement(iVector2* direction) {
    if (IsKeyDown(KEY_W) && !direction->y) { // Lettre Z
        *direction = (iVector2) {.x = 0, .y = -1};
        return true;
    }
    if (IsKeyDown(KEY_S) && !direction->y) {
        *direction = (iVector2) {.x = 0, .y = 1};
        return true;
    }
    if (IsKeyDown(KEY_A) && !direction->x) { // Lettre Q
        *direction = (iVector2) {.x = -1, .y = 0};
        return true;
    }
    if (IsKeyDown(KEY_D) && !direction->x) {
        *direction = (iVector2) {.x = 1, .y = 0};
        return true;
    }
    return false;
}

void snake_initSnake(Snake_St* snake) {
    memset(snake, 0, sizeof(*snake));
}

bool snake_isSnakeEmpty(Snake_St* snake) {
    return snake->head == NULL && snake->bodyLength == 0;
}

void snake_snakeAppend(Snake_St* snake, iVector2 pos) {
    SnakeBodyPart_St* newPart;

    newPart = malloc(sizeof(SnakeBodyPart_St));
    newPart->coord = pos;
    newPart->renderPos.x = (float)pos.x;
    newPart->renderPos.y = (float)pos.y;
    newPart->suivant = NULL;

    if(snake_isSnakeEmpty(snake)) {
        snake->head = newPart;
    } else {
        snake->tail->suivant = newPart;
    }

    snake->tail = newPart;

    snake->bodyLength++;
}

void snake_snakeRemove(Snake_St* snake, iVector2* pos) {
    SnakeBodyPart_St* head;

    if (!snake_isSnakeEmpty(snake)){
        head = snake->head;

        if (pos != NULL) {
            *pos = head->coord;
        }

        snake->head = head->suivant;
        free(head);

        snake->bodyLength--;
    }
}

void snake_freeSnake(Snake_St* snake) {
    while (!snake_isSnakeEmpty(snake)) {
        snake_snakeRemove(snake, NULL);
    }
}
