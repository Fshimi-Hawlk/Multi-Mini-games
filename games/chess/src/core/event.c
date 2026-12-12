/**
    @file event.c
    @author Léandre BAUDET
    @date 2024-01-01
    @date 2026-04-14
    @brief Event handling for Chess.

    Contributors:
        - Maxime CHAUVEAU:
            - v1.1 Bugfix Patch: Fix the king looked up for the current player.
*/
#include "event.h"
#include "globals.h"
#include "algo.h"
#include "utils.h"
#include "board.h"
#include "audio.h"

/**
    @brief Handle all input events for the current frame.
    @param[in,out] board The game board
*/
void handleEvents(Board_t board) {
    IVec2_st mousePos;

    if (WindowShouldClose()) {
        running = false;
        return;
    }
    
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (finished || moveSimulationRendering) {
            return;
        }
        
        if (waitingForPromotion) {
            if (promotionChoice(board)) {
                if (isCheckmate(board)) {
                    finished = true;
                } 
                else {
                    Player_st* currentPlayer = (playerTurn == COLOR_PIECE_WHITE) ? whitePlayer : blackPlayer;
                    Piece_st* king = currentPlayer->pieces[PIECE_ORDER_KING];

                    if (isInCheck(board, king, king->pos.x, king->pos.y, playerTurn)) {
                        PlaySound(sound_check);
                    } 
                    else {
                        PlaySound(sound_promotion);
                    }
                }
            }
            return;
        }
        
        mousePos = getBoardPosition();

        if (isOOB(mousePos.y, mousePos.x)) {
            return;
        }

        if (board[mousePos.y][mousePos.x] && (board[mousePos.y][mousePos.x]->color == playerTurn)) {
            selectPiece(board, mousePos);
        }
        else if (selectionnedPiece) {
            if (!movement(board, selectionnedPiece, mousePos)) {
                return;
            }
            selectionnedPiece = NULL;
            playerTurn = !playerTurn;


            if (isCheckmate(board)) {
                finished = true; 
            }
            else {
                Player_st* currentPlayer = (playerTurn == COLOR_PIECE_WHITE) ? whitePlayer : blackPlayer;
                Piece_st* king = currentPlayer->pieces[PIECE_ORDER_KING];

                if (isInCheck(board, king, king->pos.x, king->pos.y, playerTurn)) {
                    PlaySound(sound_check);
                }
                else {
                    PlaySound(sound_move);
                }
            }

        }
    }
}
