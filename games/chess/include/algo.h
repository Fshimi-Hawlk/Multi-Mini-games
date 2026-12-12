/**
    @file algo.h
    @author Léandre BAUDET
    @date 2024-01-01
    @date 2026-04-14
    @brief Game logic and algorithms for chess.

    Contributors:
        - Maxime CHAUVEAU:
            - v1.1 Bugfix Patch: Declare resolveEnPassant().
*/
#ifndef ALGO_H
#define ALGO_H

#include "types.h"

/**
    @brief Select a piece on the board.
    @param[in,out] board       The game board
    @param[in]     targetPos   The position of the piece to select
*/
void selectPiece(Board_t board, IVec2_st targetPos);

/**
    @brief Attempt to move a piece to a new position.
    @param[in,out] board              The game board
    @param[in,out] selectionnedPiece  The piece to move
    @param[in]     boardPos           The target position
    @return                           true if the move was successful, false otherwise
*/
bool movement(Board_t board, Piece_st* selectionnedPiece, IVec2_st boardPos);

/**
    @brief Apply an en-passant capture if this pawn move is one, then record
           the new en-passant target (the skipped square of a double step, or none).
*/
void resolveEnPassant(Board_t board, Piece_st* piece, int fromX, int fromY, int toX, int toY, bool targetWasEmpty);

/**
    @brief Check if a piece can be placed at a specific position.
    @param[in] board              The game board
    @param[in] selectionnedPiece  The piece to check
    @param[in] col                The target column
    @param[in] row                The target row
    @return                       true if the move is valid, false otherwise
*/
bool canBePlaced(Board_t board, Piece_st* selectionnedPiece, int col, int row);

/**
    @brief Check if a move would leave the king in check.
    @param[in] board              The game board
    @param[in] selectionnedPiece  The piece to move
    @param[in] col                The target column
    @param[in] lig                The target row
    @param[in] joueur             The player whose turn it is (0 for white, 1 for black)
    @return                       true if the move would result in check, false otherwise
*/
bool isInCheck(Board_t board, Piece_st* selectionnedPiece, int col, int lig, int joueur);

/**
    @brief Check if the current player is in checkmate.
    @param[in] board  The game board
    @return           true if checkmate, false otherwise
*/
bool isCheckmate(Board_t board);

/**
    @brief Check if the current player is in stalemate.
    @param[in] board  The game board
    @return           true if stalemate, false otherwise
*/
bool isStalemate(Board_t board);

/**
    @brief Check if a square is threatened by opponent pieces.
    @param[in] board    The game board
    @param[in] playerM  The player to check (0 for white, 1 for black)
    @param[in] xCase    The x coordinate of the square
    @param[in] yCase    The y coordinate of the square
    @return             true if the square is threatened, false otherwise
*/
bool isSquareThreatened(Board_t board, int playerM, int xCase, int yCase);

/**
    @brief Update the list of possible moves for the selected piece.
    @param[in,out] board  The game board
*/
void updatePossibleMoves(Board_t board);

/**
    @brief Handle pawn promotion choice.
    @param[in,out] board  The game board
    @return               true if a choice was made, false otherwise
*/
bool promotionChoice(Board_t board);

/**
    @brief Apply a series of predefined moves (for demo/simulation).
    @param[in,out] board            The game board
    @param[in]     coupPredefinis   Array of move strings in algebraic notation
    @param[in]     nCoup            Number of moves to apply
*/
void applyPredifinedMoves(Board_t board, char *coupPredefinis[], int nCoup);

#endif
