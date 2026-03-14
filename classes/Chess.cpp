#include "Chess.h"
#include "MagicBitboards.h"
#include <cmath>
#include <limits>

Chess::Chess() {
  _grid = new Grid(8, 8);
  initMagicBitboards();
}

Chess::~Chess() {
  delete _grid;
  cleanupMagicBitboards();
}

char Chess::pieceNotation(int x, int y) const {
  const char *wpieces = {"0PNBRQK"};
  const char *bpieces = {"0pnbrqk"};
  Bit *bit = _grid->getSquare(x, y)->bit();
  char notation = '0';
  if (bit) {
    notation = bit->gameTag() < 128 ? wpieces[bit->gameTag()]
                                    : bpieces[bit->gameTag() - 128];
  }
  return notation;
}

Bit *Chess::PieceForPlayer(const int playerNumber, ChessPiece piece) {
  const char *pieces[] = {"pawn.png", "knight.png", "bishop.png",
                          "rook.png", "queen.png",  "king.png"};

  Bit *bit = new Bit();
  const char *pieceName = pieces[piece - 1];
  std::string spritePath =
      std::string("") + (playerNumber == 0 ? "w_" : "b_") + pieceName;
  bit->LoadTextureFromFile(spritePath.c_str());
  bit->setOwner(getPlayerAt(playerNumber));
  bit->setSize(pieceSize, pieceSize);
  bit->setGameTag(piece + playerNumber * 128);

  return bit;
}

void Chess::setUpBoard() {
  setNumberOfPlayers(2);
  _gameOptions.rowX = 8;
  _gameOptions.rowY = 8;

  _grid->initializeChessSquares(pieceSize, "boardsquare.png");
  FENtoBoard("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR");

  // Set up AI - black (player 1) is the AI
  if (gameHasAI()) {
    setAIPlayer(1);
  }

  startGame();
}

void Chess::FENtoBoard(const std::string &fen) {
  std::string placement = fen.substr(0, fen.find(' '));

  int row = 7;
  int col = 0;

  for (char c : placement) {
    if (c == '/') {
      row--;
      col = 0;
    } else if (c >= '1' && c <= '8') {
      col += c - '0';
    } else {
      int player = islower(c) ? 1 : 0;
      ChessPiece piece = NoPiece;

      switch (tolower(c)) {
      case 'p':
        piece = Pawn;
        break;
      case 'n':
        piece = Knight;
        break;
      case 'b':
        piece = Bishop;
        break;
      case 'r':
        piece = Rook;
        break;
      case 'q':
        piece = Queen;
        break;
      case 'k':
        piece = King;
        break;
      }

      if (piece != NoPiece) {
        Bit *bit = PieceForPlayer(player, piece);
        bit->setPosition(_grid->getSquare(col, row)->getPosition());
        _grid->getSquare(col, row)->setBit(bit);
      }
      col++;
    }
  }
}

bool Chess::actionForEmptyHolder(BitHolder &holder) { return false; }

bool Chess::canBitMoveFrom(Bit &bit, BitHolder &src) {
  int currentPlayer = getCurrentPlayer()->playerNumber() * 128;
  int pieceColor = bit.gameTag() & 128;
  if (pieceColor == currentPlayer)
    return true;
  return false;
}

bool Chess::canBitMoveFromTo(Bit &bit, BitHolder &src, BitHolder &dst) {
  ChessSquare &srcSquare = static_cast<ChessSquare &>(src);
  ChessSquare &dstSquare = static_cast<ChessSquare &>(dst);

  int pieceType = bit.gameTag() & 127;
  int player = (bit.gameTag() & 128) ? 1 : 0;

  Bit *dstBit = dstSquare.bit();
  if (dstBit) {
    int dstPlayer = (dstBit->gameTag() & 128) ? 1 : 0;
    if (dstPlayer == player)
      return false;
  }

  switch (pieceType) {
  case Pawn:
    return canPawnMove(srcSquare, dstSquare, player);
  case Knight:
    return canKnightMove(srcSquare, dstSquare);
  case Bishop:
    return canBishopMove(srcSquare, dstSquare);
  case Rook:
    return canRookMove(srcSquare, dstSquare);
  case Queen:
    return canQueenMove(srcSquare, dstSquare);
  case King:
    return canKingMove(srcSquare, dstSquare);
  default:
    return false;
  }
}

bool Chess::canPawnMove(ChessSquare &src, ChessSquare &dst, int player) {
  int srcCol = src.getColumn();
  int srcRow = src.getRow();
  int dstCol = dst.getColumn();
  int dstRow = dst.getRow();

  int direction = (player == 0) ? 1 : -1;
  int startRank = (player == 0) ? 1 : 6;

  if (dstCol == srcCol && dst.bit() == nullptr) {
    if (dstRow == srcRow + direction)
      return true;
    if (srcRow == startRank && dstRow == srcRow + 2 * direction) {
      ChessSquare *between = _grid->getSquare(srcCol, srcRow + direction);
      if (between && between->bit() == nullptr)
        return true;
    }
  }

  if (abs(dstCol - srcCol) == 1 && dstRow == srcRow + direction) {
    if (dst.bit() != nullptr)
      return true;
  }

  return false;
}

BitboardElement Chess::knightMoves(int square) {
  BitboardElement board;
  int col = square % 8;
  int row = square / 8;

  const int offsets[8][2] = {
      {-2, -1}, {-2, 1}, {-1, -2}, {-1, 2},
      {1, -2},  {1, 2},  {2, -1},  {2, 1}};

  for (auto &offset : offsets) {
    int newCol = col + offset[0];
    int newRow = row + offset[1];
    if (newCol >= 0 && newCol < 8 && newRow >= 0 && newRow < 8)
      board |= (1ULL << (newRow * 8 + newCol));
  }

  return board;
}

bool Chess::canKnightMove(ChessSquare &src, ChessSquare &dst) {
  int srcIndex = src.getSquareIndex();
  int dstIndex = dst.getSquareIndex();

  BitboardElement moves = knightMoves(srcIndex);
  return moves.getData() & (1ULL << dstIndex);
}

BitboardElement Chess::kingMoves(int square) {
  BitboardElement board;
  int col = square % 8;
  int row = square / 8;

  for (int dr = -1; dr <= 1; dr++) {
    for (int dc = -1; dc <= 1; dc++) {
      if (dr == 0 && dc == 0)
        continue;
      int newCol = col + dc;
      int newRow = row + dr;
      if (newCol >= 0 && newCol < 8 && newRow >= 0 && newRow < 8)
        board |= (1ULL << (newRow * 8 + newCol));
    }
  }

  return board;
}

bool Chess::canKingMove(ChessSquare &src, ChessSquare &dst) {
  int srcIndex = src.getSquareIndex();
  int dstIndex = dst.getSquareIndex();

  BitboardElement moves = kingMoves(srcIndex);
  return moves.getData() & (1ULL << dstIndex);
}

uint64_t Chess::buildOccupancy() const {
  uint64_t occ = 0ULL;
  for (int i = 0; i < 64; i++) {
    int x = i % 8;
    int y = i / 8;
    if (_grid->getSquare(x, y)->bit())
      occ |= (1ULL << i);
  }
  return occ;
}

bool Chess::canRookMove(ChessSquare &src, ChessSquare &dst) {
  uint64_t attacks = getRookAttacks(src.getSquareIndex(), buildOccupancy());
  return attacks & (1ULL << dst.getSquareIndex());
}

bool Chess::canBishopMove(ChessSquare &src, ChessSquare &dst) {
  uint64_t attacks = getBishopAttacks(src.getSquareIndex(), buildOccupancy());
  return attacks & (1ULL << dst.getSquareIndex());
}

bool Chess::canQueenMove(ChessSquare &src, ChessSquare &dst) {
  uint64_t attacks = getQueenAttacks(src.getSquareIndex(), buildOccupancy());
  return attacks & (1ULL << dst.getSquareIndex());
}

std::vector<BitMove> Chess::generateAllMoves(int player) {
  std::vector<BitMove> moves;
  int colorTag = player * 128;

  _grid->forEachSquare([&](ChessSquare *srcSquare, int x, int y) {
    Bit *bit = srcSquare->bit();
    if (!bit)
      return;
    if ((bit->gameTag() & 128) != colorTag)
      return;

    int pieceType = bit->gameTag() & 127;
    ChessPiece piece = static_cast<ChessPiece>(pieceType);

    _grid->forEachSquare([&](ChessSquare *dstSquare, int dx, int dy) {
      if (srcSquare == dstSquare)
        return;

      Bit *dstBit = dstSquare->bit();
      if (dstBit && ((dstBit->gameTag() & 128) == colorTag))
        return;

      bool valid = false;
      switch (piece) {
      case Pawn:
        valid = canPawnMove(*srcSquare, *dstSquare, player);
        break;
      case Knight:
        valid = canKnightMove(*srcSquare, *dstSquare);
        break;
      case Bishop:
        valid = canBishopMove(*srcSquare, *dstSquare);
        break;
      case Rook:
        valid = canRookMove(*srcSquare, *dstSquare);
        break;
      case Queen:
        valid = canQueenMove(*srcSquare, *dstSquare);
        break;
      case King:
        valid = canKingMove(*srcSquare, *dstSquare);
        break;
      default:
        break;
      }

      if (valid)
        moves.push_back(BitMove(srcSquare->getSquareIndex(),
                                dstSquare->getSquareIndex(), piece));
    });
  });

  return moves;
}

// ============================================================
// AI Board Representation (lightweight int[64] for search)
// ============================================================

void Chess::boardFromGrid(int board[64]) const {
  for (int sq = 0; sq < 64; sq++) {
    int x = sq % 8;
    int y = sq / 8;
    Bit *bit = _grid->getSquare(x, y)->bit();
    board[sq] = bit ? bit->gameTag() : 0;
  }
}

uint64_t Chess::buildOccupancyFromBoard(const int board[64]) const {
  uint64_t occ = 0ULL;
  for (int i = 0; i < 64; i++) {
    if (board[i] != 0)
      occ |= (1ULL << i);
  }
  return occ;
}

bool Chess::isKingAlive(const int board[64], int player) const {
  int kingTag = King + player * 128;
  for (int i = 0; i < 64; i++) {
    if (board[i] == kingTag)
      return true;
  }
  return false;
}

// Generate all pseudo-legal moves for a player on the lightweight board
std::vector<BitMove> Chess::generateMovesForBoard(const int board[64], int player) const {
  std::vector<BitMove> moves;
  moves.reserve(40);
  int colorTag = player * 128;
  uint64_t occ = buildOccupancyFromBoard(board);

  for (int sq = 0; sq < 64; sq++) {
    if (board[sq] == 0)
      continue;
    if ((board[sq] & 128) != colorTag)
      continue;

    int pieceType = board[sq] & 127;
    ChessPiece piece = static_cast<ChessPiece>(pieceType);
    int col = sq % 8;
    int row = sq / 8;

    switch (piece) {
    case Pawn: {
      int direction = (player == 0) ? 1 : -1;
      int startRank = (player == 0) ? 1 : 6;

      // Forward one
      int fwd = sq + direction * 8;
      if (fwd >= 0 && fwd < 64 && board[fwd] == 0) {
        moves.push_back(BitMove(sq, fwd, Pawn));
        // Forward two from start
        int fwd2 = sq + direction * 16;
        if (row == startRank && fwd2 >= 0 && fwd2 < 64 && board[fwd2] == 0) {
          moves.push_back(BitMove(sq, fwd2, Pawn));
        }
      }
      // Captures
      for (int dc = -1; dc <= 1; dc += 2) {
        int newCol = col + dc;
        int newRow = row + direction;
        if (newCol >= 0 && newCol < 8 && newRow >= 0 && newRow < 8) {
          int dst = newRow * 8 + newCol;
          if (board[dst] != 0 && ((board[dst] & 128) != colorTag)) {
            moves.push_back(BitMove(sq, dst, Pawn));
          }
        }
      }
      break;
    }
    case Knight: {
      const int offsets[8][2] = {
          {-2, -1}, {-2, 1}, {-1, -2}, {-1, 2},
          {1, -2},  {1, 2},  {2, -1},  {2, 1}};
      for (auto &offset : offsets) {
        int newCol = col + offset[0];
        int newRow = row + offset[1];
        if (newCol >= 0 && newCol < 8 && newRow >= 0 && newRow < 8) {
          int dst = newRow * 8 + newCol;
          if (board[dst] == 0 || ((board[dst] & 128) != colorTag)) {
            moves.push_back(BitMove(sq, dst, Knight));
          }
        }
      }
      break;
    }
    case Bishop: {
      uint64_t attacks = getBishopAttacks(sq, occ);
      while (attacks) {
        int dst = __builtin_ctzll(attacks);
        if (board[dst] == 0 || ((board[dst] & 128) != colorTag)) {
          moves.push_back(BitMove(sq, dst, Bishop));
        }
        attacks &= attacks - 1;
      }
      break;
    }
    case Rook: {
      uint64_t attacks = getRookAttacks(sq, occ);
      while (attacks) {
        int dst = __builtin_ctzll(attacks);
        if (board[dst] == 0 || ((board[dst] & 128) != colorTag)) {
          moves.push_back(BitMove(sq, dst, Rook));
        }
        attacks &= attacks - 1;
      }
      break;
    }
    case Queen: {
      uint64_t attacks = getQueenAttacks(sq, occ);
      while (attacks) {
        int dst = __builtin_ctzll(attacks);
        if (board[dst] == 0 || ((board[dst] & 128) != colorTag)) {
          moves.push_back(BitMove(sq, dst, Queen));
        }
        attacks &= attacks - 1;
      }
      break;
    }
    case King: {
      for (int dr = -1; dr <= 1; dr++) {
        for (int dc = -1; dc <= 1; dc++) {
          if (dr == 0 && dc == 0)
            continue;
          int newCol = col + dc;
          int newRow = row + dr;
          if (newCol >= 0 && newCol < 8 && newRow >= 0 && newRow < 8) {
            int dst = newRow * 8 + newCol;
            if (board[dst] == 0 || ((board[dst] & 128) != colorTag)) {
              moves.push_back(BitMove(sq, dst, King));
            }
          }
        }
      }
      break;
    }
    default:
      break;
    }
  }

  return moves;
}

// ============================================================
// Negamax with Alpha-Beta Pruning
// ============================================================

int Chess::negamax(int board[64], int depth, int alpha, int beta, int player) {
  // If the opponent's king is gone, this is a winning position
  int opponent = 1 - player;
  if (!isKingAlive(board, opponent)) {
    return KING_VALUE + depth; // prefer faster checkmates
  }
  if (!isKingAlive(board, player)) {
    return -(KING_VALUE + depth); // we lost our king
  }

  // Leaf node: evaluate
  if (depth == 0) {
    return evaluateBoard(board, player);
  }

  std::vector<BitMove> moves = generateMovesForBoard(board, player);

  // No moves = stalemate (simplified: treat as draw)
  if (moves.empty()) {
    return 0;
  }

  int bestScore = -100000;

  for (const BitMove &move : moves) {
    // Make move
    int captured = board[move.to];
    board[move.to] = board[move.from];
    board[move.from] = 0;

    // Simple pawn promotion: auto-promote to queen
    int movedPiece = board[move.to] & 127;
    int movedPlayer = (board[move.to] & 128) ? 1 : 0;
    bool promoted = false;
    int oldTag = board[move.to];
    if (movedPiece == Pawn) {
      int dstRow = move.to / 8;
      if ((movedPlayer == 0 && dstRow == 7) || (movedPlayer == 1 && dstRow == 0)) {
        board[move.to] = Queen + movedPlayer * 128;
        promoted = true;
      }
    }

    int score = -negamax(board, depth - 1, -beta, -alpha, opponent);

    // Unmake move
    if (promoted) {
      board[move.from] = oldTag; // restore original pawn tag
    } else {
      board[move.from] = board[move.to];
    }
    board[move.to] = captured;

    if (score > bestScore) {
      bestScore = score;
    }
    if (score > alpha) {
      alpha = score;
    }
    if (alpha >= beta) {
      break; // beta cutoff
    }
  }

  return bestScore;
}

// ============================================================
// AI Entry Point
// ============================================================

void Chess::updateAI() {
  int aiPlayer = getAIPlayer();
  int board[64];
  boardFromGrid(board);

  std::vector<BitMove> moves = generateMovesForBoard(board, aiPlayer);
  if (moves.empty())
    return;

  int bestScore = -100000;
  BitMove bestMove;

  for (const BitMove &move : moves) {
    // Make move on lightweight board
    int captured = board[move.to];
    board[move.to] = board[move.from];
    board[move.from] = 0;

    // Handle promotion in search
    int movedPiece = board[move.to] & 127;
    int movedPlayer = (board[move.to] & 128) ? 1 : 0;
    bool promoted = false;
    int oldTag = board[move.to];
    if (movedPiece == Pawn) {
      int dstRow = move.to / 8;
      if ((movedPlayer == 0 && dstRow == 7) || (movedPlayer == 1 && dstRow == 0)) {
        board[move.to] = Queen + movedPlayer * 128;
        promoted = true;
      }
    }

    int opponent = 1 - aiPlayer;
    int score = -negamax(board, AI_SEARCH_DEPTH - 1, -100000, 100000, opponent);

    // Unmake move
    if (promoted) {
      board[move.from] = oldTag;
    } else {
      board[move.from] = board[move.to];
    }
    board[move.to] = captured;

    if (score > bestScore) {
      bestScore = score;
      bestMove = move;
    }
  }

  // Apply the best move to the actual GUI board
  int fromX = bestMove.from % 8;
  int fromY = bestMove.from / 8;
  int toX = bestMove.to % 8;
  int toY = bestMove.to / 8;

  ChessSquare *srcSquare = _grid->getSquare(fromX, fromY);
  ChessSquare *dstSquare = _grid->getSquare(toX, toY);

  if (srcSquare && srcSquare->bit()) {
    // Detach piece from source WITHOUT deleting it
    Bit *bit = srcSquare->detachBit();

    // Handle capture: destroy the existing piece on the destination
    if (dstSquare->bit()) {
      dstSquare->destroyBit();
    }

    // Place the piece on the destination
    dstSquare->setBit(bit);
    bit->setPosition(dstSquare->getPosition());

    // Handle pawn promotion on the GUI board
    int pieceType = bit->gameTag() & 127;
    int player = (bit->gameTag() & 128) ? 1 : 0;
    if (pieceType == Pawn) {
      int dstRow = toY;
      if ((player == 0 && dstRow == 7) || (player == 1 && dstRow == 0)) {
        // Replace pawn with queen
        dstSquare->destroyBit();
        Bit *queen = PieceForPlayer(player, Queen);
        queen->setPosition(dstSquare->getPosition());
        dstSquare->setBit(queen);
      }
    }

    endTurn();
  }
}

// ============================================================
// Game State / Winner / Draw
// ============================================================

void Chess::stopGame() {
  _grid->forEachSquare(
      [](ChessSquare *square, int x, int y) { square->destroyBit(); });
}

Player *Chess::ownerAt(int x, int y) const {
  if (x < 0 || x >= 8 || y < 0 || y >= 8) {
    return nullptr;
  }

  auto square = _grid->getSquare(x, y);
  if (!square || !square->bit()) {
    return nullptr;
  }
  return square->bit()->getOwner();
}

Player *Chess::checkForWinner() {
  // Check if either king is missing from the board
  bool whiteKingAlive = false;
  bool blackKingAlive = false;

  _grid->forEachSquare([&](ChessSquare *square, int x, int y) {
    Bit *bit = square->bit();
    if (!bit)
      return;
    int tag = bit->gameTag();
    if (tag == King)
      whiteKingAlive = true;  // White king: gameTag == 6
    if (tag == (King + 128))
      blackKingAlive = true;  // Black king: gameTag == 134
  });

  if (!whiteKingAlive)
    return getPlayerAt(1); // Black wins
  if (!blackKingAlive)
    return getPlayerAt(0); // White wins

  // Check if the current player has no legal moves
  int currentPlayer = getCurrentPlayer()->playerNumber();
  std::vector<BitMove> moves = generateAllMoves(currentPlayer);
  if (moves.empty()) {
    // No legal moves = the other player wins (simplified; true stalemate is a draw)
    return getPlayerAt(1 - currentPlayer);
  }

  return nullptr;
}

bool Chess::checkForDraw() {
  // Simple draw detection: only two kings left
  int pieceCount = 0;
  _grid->forEachSquare([&](ChessSquare *square, int x, int y) {
    if (square->bit())
      pieceCount++;
  });

  return pieceCount <= 2; // Only kings remain
}

std::string Chess::initialStateString() { return stateString(); }

std::string Chess::stateString() {
  std::string s;
  s.reserve(64);
  _grid->forEachSquare(
      [&](ChessSquare *square, int x, int y) { s += pieceNotation(x, y); });
  return s;
}

void Chess::setStateString(const std::string &s) {
  _grid->forEachSquare([&](ChessSquare *square, int x, int y) {
    int index = y * 8 + x;
    char playerNumber = s[index] - '0';
    if (playerNumber) {
      square->setBit(PieceForPlayer(playerNumber - 1, Pawn));
    } else {
      square->setBit(nullptr);
    }
  });
}
