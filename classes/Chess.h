#pragma once

#include "Game.h"
#include "Grid.h"
#include "Bitboard.h"
#include "Evaluate.h"
#include <vector>

constexpr int pieceSize = 80;
constexpr int AI_SEARCH_DEPTH = 4;

class Chess : public Game
{
public:
    Chess();
    ~Chess();

    void setUpBoard() override;

    bool canBitMoveFrom(Bit &bit, BitHolder &src) override;
    bool canBitMoveFromTo(Bit &bit, BitHolder &src, BitHolder &dst) override;
    bool actionForEmptyHolder(BitHolder &holder) override;

    void stopGame() override;

    Player *checkForWinner() override;
    bool checkForDraw() override;

    std::string initialStateString() override;
    std::string stateString() override;
    void setStateString(const std::string &s) override;

    Grid* getGrid() override { return _grid; }

    // AI support
    bool gameHasAI() override { return true; }
    void updateAI() override;

private:
    Bit* PieceForPlayer(const int playerNumber, ChessPiece piece);
    Player* ownerAt(int x, int y) const;
    void FENtoBoard(const std::string& fen);
    char pieceNotation(int x, int y) const;

    uint64_t buildOccupancy() const;

    bool canPawnMove(ChessSquare &src, ChessSquare &dst, int player);
    bool canKnightMove(ChessSquare &src, ChessSquare &dst);
    bool canBishopMove(ChessSquare &src, ChessSquare &dst);
    bool canRookMove(ChessSquare &src, ChessSquare &dst);
    bool canQueenMove(ChessSquare &src, ChessSquare &dst);
    bool canKingMove(ChessSquare &src, ChessSquare &dst);

    BitboardElement knightMoves(int square);
    BitboardElement kingMoves(int square);

    std::vector<BitMove> generateAllMoves(int player);

    // ---------- AI / Negamax internals ----------
    // Lightweight board for search (no GUI objects)
    void boardFromGrid(int board[64]) const;
    uint64_t buildOccupancyFromBoard(const int board[64]) const;
    std::vector<BitMove> generateMovesForBoard(const int board[64], int player) const;
    bool isKingAlive(const int board[64], int player) const;

    // Negamax with alpha-beta pruning
    int negamax(int board[64], int depth, int alpha, int beta, int player);

    Grid* _grid;
};
