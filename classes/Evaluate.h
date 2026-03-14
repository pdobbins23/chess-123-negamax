#pragma once

#include "Bitboard.h"

//
// Piece values (centipawns)
//
constexpr int PAWN_VALUE   = 100;
constexpr int KNIGHT_VALUE = 320;
constexpr int BISHOP_VALUE = 330;
constexpr int ROOK_VALUE   = 500;
constexpr int QUEEN_VALUE  = 900;
constexpr int KING_VALUE   = 20000;

inline int pieceValue(ChessPiece piece) {
    switch (piece) {
        case Pawn:   return PAWN_VALUE;
        case Knight: return KNIGHT_VALUE;
        case Bishop: return BISHOP_VALUE;
        case Rook:   return ROOK_VALUE;
        case Queen:  return QUEEN_VALUE;
        case King:   return KING_VALUE;
        default:     return 0;
    }
}

//
// Piece-Square Tables
// Indexed from white's perspective (a1=0, h8=63).
// For black, we mirror vertically: index = square ^ 56.
//

// Pawn PST - encourages central pawns and advancement
constexpr int PawnTable[64] = {
     0,  0,  0,  0,  0,  0,  0,  0,
    50, 50, 50, 50, 50, 50, 50, 50,
    10, 10, 20, 30, 30, 20, 10, 10,
     5,  5, 10, 25, 25, 10,  5,  5,
     0,  0,  0, 20, 20,  0,  0,  0,
     5, -5,-10,  0,  0,-10, -5,  5,
     5, 10, 10,-20,-20, 10, 10,  5,
     0,  0,  0,  0,  0,  0,  0,  0
};

// Knight PST - encourages central knights, penalizes edges
constexpr int KnightTable[64] = {
    -50,-40,-30,-30,-30,-30,-40,-50,
    -40,-20,  0,  0,  0,  0,-20,-40,
    -30,  0, 10, 15, 15, 10,  0,-30,
    -30,  5, 15, 20, 20, 15,  5,-30,
    -30,  0, 15, 20, 20, 15,  0,-30,
    -30,  5, 10, 15, 15, 10,  5,-30,
    -40,-20,  0,  5,  5,  0,-20,-40,
    -50,-40,-30,-30,-30,-30,-40,-50
};

// Bishop PST - encourages long diagonals
constexpr int BishopTable[64] = {
    -20,-10,-10,-10,-10,-10,-10,-20,
    -10,  0,  0,  0,  0,  0,  0,-10,
    -10,  0,  5, 10, 10,  5,  0,-10,
    -10,  5,  5, 10, 10,  5,  5,-10,
    -10,  0, 10, 10, 10, 10,  0,-10,
    -10, 10, 10, 10, 10, 10, 10,-10,
    -10,  5,  0,  0,  0,  0,  5,-10,
    -20,-10,-10,-10,-10,-10,-10,-20
};

// Rook PST - encourages 7th rank and open files
constexpr int RookTable[64] = {
     0,  0,  0,  0,  0,  0,  0,  0,
     5, 10, 10, 10, 10, 10, 10,  5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
     0,  0,  0,  5,  5,  0,  0,  0
};

// Queen PST - slight central preference
constexpr int QueenTable[64] = {
    -20,-10,-10, -5, -5,-10,-10,-20,
    -10,  0,  0,  0,  0,  0,  0,-10,
    -10,  0,  5,  5,  5,  5,  0,-10,
     -5,  0,  5,  5,  5,  5,  0, -5,
      0,  0,  5,  5,  5,  5,  0, -5,
    -10,  5,  5,  5,  5,  5,  0,-10,
    -10,  0,  5,  0,  0,  0,  0,-10,
    -20,-10,-10, -5, -5,-10,-10,-20
};

// King PST (middlegame) - encourages castled king position
constexpr int KingTable[64] = {
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -20,-30,-30,-40,-40,-30,-30,-20,
    -10,-20,-20,-20,-20,-20,-20,-10,
     20, 20,  0,  0,  0,  0, 20, 20,
     20, 30, 10,  0,  0, 10, 30, 20
};

//
// Get piece-square bonus for a given piece type at a given square.
// Square is from white's perspective (0=a1, 63=h8).
//
inline int getPST(ChessPiece piece, int square) {
    switch (piece) {
        case Pawn:   return PawnTable[square];
        case Knight: return KnightTable[square];
        case Bishop: return BishopTable[square];
        case Rook:   return RookTable[square];
        case Queen:  return QueenTable[square];
        case King:   return KingTable[square];
        default:     return 0;
    }
}

//
// Evaluate a board position from the perspective of the given player.
// board[64] contains gameTag values: piece + player*128, or 0 for empty.
// Returns a positive score if 'player' is winning.
//
inline int evaluateBoard(const int board[64], int player) {
    int score = 0;

    for (int sq = 0; sq < 64; sq++) {
        if (board[sq] == 0)
            continue;

        int tag = board[sq];
        int piecePlayer = (tag & 128) ? 1 : 0;
        ChessPiece piece = static_cast<ChessPiece>(tag & 127);
        int val = pieceValue(piece);

        // PST index: for white use the table directly (rank 0 = row 0 at bottom,
        // but PST is stored with rank 8 at index 0). We mirror: pstIndex = sq ^ 56 for white.
        // For black, use sq directly (since black's perspective is already flipped).
        int pstIndex = (piecePlayer == 0) ? (sq ^ 56) : sq;
        int pst = getPST(piece, pstIndex);

        if (piecePlayer == player) {
            score += val + pst;
        } else {
            score -= val + pst;
        }
    }

    return score;
}
