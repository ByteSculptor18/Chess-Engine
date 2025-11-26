#include <iostream>
#include <vector>
#include <map>
#include <unordered_map>
#include <set>
#include <string>
#include <algorithm>
#include <memory>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <limits.h>
#include <cmath> // For std::abs

// Added for cross-platform Unicode console compatibility
#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

// ==================== ENUMS ====================
enum class Color {
    WHITE, BLACK, NONE
};

enum class PieceType {
    KING, QUEEN, ROOK, BISHOP, KNIGHT, PAWN, NONE
};

enum class GameStatus {
    WAITING, IN_PROGRESS, COMPLETED, ABORTED
};

enum class MoveResult {
    SUCCESS,
    INVALID_PIECE,
    INVALID_DESTINATION,
    WOULD_CAUSE_CHECK,
    NOT_YOUR_TURN,
    GAME_NOT_IN_PROGRESS
};

enum class GameEndReason {
    CHECKMATE,
    STALEMATE,
    RESIGNATION,
    TIMEOUT,
    DRAW_AGREEMENT,
    INSUFFICIENT_MATERIAL
};

// Helper function
Color getOpponentColor(Color color) {
    return (color == Color::WHITE) ? Color::BLACK : Color::WHITE;
}

string colorToString(Color color) {
    switch (color) {
        case Color::WHITE: return "White";
        case Color::BLACK: return "Black";
        default: return "None";
    }
}

// ==================== FORWARD DECLARATIONS ====================
class Board;
class Piece;
class Match;
class User;
class GameObserver;

// ==================== POSITION CLASS ====================
class Position {
private:
    int row;
    int col;

public:
    Position() : row(0), col(0) {}
    Position(int r, int c) : row(r), col(c) {}
    
    int getRow() const { return row; }
    int getCol() const { return col; }
    
    bool isValid() const {
        return row >= 0 && row < 8 && col >= 0 && col < 8;
    }
    
    bool operator==(const Position& other) const {
        return row == other.row && col == other.col;
    }
    
    bool operator!=(const Position& other) const {
        return !(*this == other);
    }
    
    bool operator<(const Position& other) const {
        if (row != other.row) return row < other.row;
        return col < other.col;
    }
    
    string toString() const {
        return "(" + to_string(row) + "," + to_string(col) + ")";
    }
    
    string toChessNotation() const {
        if (!isValid()) return "invalid";
        char file = 'a' + col;
        char rank = '8' - row;
        return string(1, file) + string(1, rank);
    }
    
    static Position fromChessNotation(const string& notation) {
        if (notation.length() != 2) return Position(-1, -1);
        
        // Ensure notation is lowercase for files
        char file = tolower(notation[0]);
        char rank = notation[1];
        
        if (file < 'a' || file > 'h' || rank < '1' || rank > '8') {
             return Position(-1, -1);
        }

        int col = file - 'a';
        int row = '8' - rank;
        return Position(row, col);
    }
};

// Hash function for Position to use in unordered_map
namespace std {
    template <>
    struct hash<Position> {
        size_t operator()(const Position& pos) const {
            return hash<int>()(pos.getRow()) ^ (hash<int>()(pos.getCol()) << 1);
        }
    };
}

// ==================== MOVE CLASS ====================
class Move {
private:
    Position from;
    Position to;
    PieceType pieceType;
    PieceType capturedPieceType;
    Color color;
    
    // Special move flags and data
    bool isCastling;
    Position rookFrom;
    Position rookTo;
    
    bool isEnPassant;
    Position enPassantCapturedPos; 
    
    bool isPromotion;
    PieceType promotionPiece;

public:
    Move() : pieceType(PieceType::NONE), capturedPieceType(PieceType::NONE), 
             color(Color::NONE), isCastling(false), isEnPassant(false), 
             enPassantCapturedPos(-1,-1), isPromotion(false), promotionPiece(PieceType::NONE),
             rookFrom(-1,-1), rookTo(-1,-1) {}
    
    Move(Position f, Position t, PieceType pt, Color c) 
        : from(f), to(t), pieceType(pt), capturedPieceType(PieceType::NONE),
          color(c), isCastling(false), isEnPassant(false), 
          enPassantCapturedPos(-1,-1), isPromotion(false), promotionPiece(PieceType::NONE),
          rookFrom(-1,-1), rookTo(-1,-1) {}
    
    Position getFrom() const { return from; }
    Position getTo() const { return to; }
    PieceType getPieceType() const { return pieceType; }
    PieceType getCapturedPieceType() const { return capturedPieceType; }
    Color getColor() const { return color; }
    
    void setCapturedPiece(PieceType type) { capturedPieceType = type; }
    
    void setCastling(Position rFrom, Position rTo) { 
        isCastling = true; 
        rookFrom = rFrom;
        rookTo = rTo;
    }
    
    void setEnPassant(Position capturedPos) { 
        isEnPassant = true; 
        enPassantCapturedPos = capturedPos; 
    }
    
    void setPromotion(PieceType piece) { 
        isPromotion = true; 
        promotionPiece = piece; 
    }
    
    bool getIsCastling() const { return isCastling; }
    Position getRookFrom() const { return rookFrom; }
    Position getRookTo() const { return rookTo; }
    
    bool getIsEnPassant() const { return isEnPassant; }
    Position getEnPassantCapturedPos() const { return enPassantCapturedPos; }
    
    bool getIsPromotion() const { return isPromotion; }
    PieceType getPromotionPiece() const { return promotionPiece; }
    
    string toNotation() const {
        if (isCastling) {
            return (to.getCol() == 6) ? "O-O" : "O-O-O";
        }
        string notation = from.toChessNotation() + "-" + to.toChessNotation();
        if (isPromotion) {
            string promo;
            switch (promotionPiece) {
                case PieceType::QUEEN: promo = "=Q"; break;
                case PieceType::ROOK: promo = "=R"; break;
                case PieceType::BISHOP: promo = "=B"; break;
                case PieceType::KNIGHT: promo = "=N"; break;
                default: promo = "";
            }
            notation += promo;
        }
        return notation;
    }
};

// ==================== PIECE CLASSES ====================
class Piece {
protected:
    Color color;
    PieceType type;
    bool hasMoved;

public:
    Piece(Color c, PieceType t) : color(c), type(t), hasMoved(false) {}
    virtual ~Piece() {}
    
    Color getColor() const { return color; }
    PieceType getType() const { return type; }
    bool getHasMoved() const { return hasMoved; }
    void setMoved(bool moved) { hasMoved = moved; }
    
    virtual vector<Position> getPossibleMoves(Position currentPos, const Board* board) const = 0;
    virtual unique_ptr<Piece> clone() const = 0;
    virtual string getSymbol() const = 0;
    
    string toString() const {
        string colorStr = (color == Color::WHITE) ? "W" : "B";
        return colorStr + getSymbol();
    }
};

// Forward declaration of isSquareAttacked for use in King::getPossibleMoves
bool isSquareAttacked(const Position& pos, Color opponentColor, const Board* board);

class King : public Piece {
public:
    King(Color color) : Piece(color, PieceType::KING) {}
    vector<Position> getPossibleMoves(Position currentPos, const Board* board) const override;
    unique_ptr<Piece> clone() const override { 
        auto p = make_unique<King>(color); 
        p->setMoved(hasMoved);
        return p;
    }
    string getSymbol() const override { return "K"; }
};

class Queen : public Piece {
public:
    Queen(Color color) : Piece(color, PieceType::QUEEN) {}
    vector<Position> getPossibleMoves(Position currentPos, const Board* board) const override;
    unique_ptr<Piece> clone() const override { 
        auto p = make_unique<Queen>(color);
        p->setMoved(hasMoved);
        return p;
    }
    string getSymbol() const override { return "Q"; }
};

class Rook : public Piece {
public:
    Rook(Color color) : Piece(color, PieceType::ROOK) {}
    vector<Position> getPossibleMoves(Position currentPos, const Board* board) const override;
    unique_ptr<Piece> clone() const override { 
        auto p = make_unique<Rook>(color);
        p->setMoved(hasMoved);
        return p;
    }
    string getSymbol() const override { return "R"; }
};

class Bishop : public Piece {
public:
    Bishop(Color color) : Piece(color, PieceType::BISHOP) {}
    vector<Position> getPossibleMoves(Position currentPos, const Board* board) const override;
    unique_ptr<Piece> clone() const override { 
        auto p = make_unique<Bishop>(color);
        p->setMoved(hasMoved);
        return p;
    }
    string getSymbol() const override { return "B"; }
};

class Knight : public Piece {
public:
    Knight(Color color) : Piece(color, PieceType::KNIGHT) {}
    vector<Position> getPossibleMoves(Position currentPos, const Board* board) const override;
    unique_ptr<Piece> clone() const override { 
        auto p = make_unique<Knight>(color);
        p->setMoved(hasMoved);
        return p;
    }
    string getSymbol() const override { return "N"; }
};

class Pawn : public Piece {
public:
    Pawn(Color color) : Piece(color, PieceType::PAWN) {}
    vector<Position> getPossibleMoves(Position currentPos, const Board* board) const override;
    unique_ptr<Piece> clone() const override { 
        auto p = make_unique<Pawn>(color);
        p->setMoved(hasMoved);
        return p;
    }
    string getSymbol() const override { return "P"; }
};

// ==================== PIECE FACTORY ====================
class PieceFactory {
public:
    static unique_ptr<Piece> createPiece(PieceType type, Color color) {
        switch (type) {
            case PieceType::KING: return make_unique<King>(color);
            case PieceType::QUEEN: return make_unique<Queen>(color);
            case PieceType::ROOK: return make_unique<Rook>(color);
            case PieceType::BISHOP: return make_unique<Bishop>(color);
            case PieceType::KNIGHT: return make_unique<Knight>(color);
            case PieceType::PAWN: return make_unique<Pawn>(color);
            default: return nullptr;
        }
    }
};

// ==================== BOARD CLASS ====================
class Board {
private:
    unordered_map<Position, unique_ptr<Piece>> pieces;
    Position lastMoveFrom;
    Position lastMoveTo;
    
    // Castling Rights: {Color: {KingSide, QueenSide}}
    map<Color, pair<bool, bool>> castlingRights; 

public:
    Board() {
        lastMoveFrom = Position(-1, -1);
        lastMoveTo = Position(-1, -1);
        initializeBoard();
    }
    
    // Deep copy constructor
    Board(const Board& other) {
        for (const auto& pair : other.pieces) {
            pieces[pair.first] = pair.second->clone();
        }
        lastMoveFrom = other.lastMoveFrom;
        lastMoveTo = other.lastMoveTo;
        castlingRights = other.castlingRights; 
    }
    
    Board& operator=(const Board& other) {
        if (this != &other) {
            pieces.clear();
            for (const auto& pair : other.pieces) {
                pieces[pair.first] = pair.second->clone();
            }
            lastMoveFrom = other.lastMoveFrom;
            lastMoveTo = other.lastMoveTo;
            castlingRights = other.castlingRights; 
        }
        return *this;
    }
    
    void initializeBoard() {
        pieces.clear();
        
        // White pieces
        placePiece(Position(7, 0), PieceFactory::createPiece(PieceType::ROOK, Color::WHITE));
        placePiece(Position(7, 1), PieceFactory::createPiece(PieceType::KNIGHT, Color::WHITE));
        placePiece(Position(7, 2), PieceFactory::createPiece(PieceType::BISHOP, Color::WHITE));
        placePiece(Position(7, 3), PieceFactory::createPiece(PieceType::QUEEN, Color::WHITE));
        placePiece(Position(7, 4), PieceFactory::createPiece(PieceType::KING, Color::WHITE));
        placePiece(Position(7, 5), PieceFactory::createPiece(PieceType::BISHOP, Color::WHITE));
        placePiece(Position(7, 6), PieceFactory::createPiece(PieceType::KNIGHT, Color::WHITE));
        placePiece(Position(7, 7), PieceFactory::createPiece(PieceType::ROOK, Color::WHITE));
        
        for (int i = 0; i < 8; i++) {
            placePiece(Position(6, i), PieceFactory::createPiece(PieceType::PAWN, Color::WHITE));
        }
        
        // Black pieces
        placePiece(Position(0, 0), PieceFactory::createPiece(PieceType::ROOK, Color::BLACK));
        placePiece(Position(0, 1), PieceFactory::createPiece(PieceType::KNIGHT, Color::BLACK));
        placePiece(Position(0, 2), PieceFactory::createPiece(PieceType::BISHOP, Color::BLACK));
        placePiece(Position(0, 3), PieceFactory::createPiece(PieceType::QUEEN, Color::BLACK));
        placePiece(Position(0, 4), PieceFactory::createPiece(PieceType::KING, Color::BLACK));
        placePiece(Position(0, 5), PieceFactory::createPiece(PieceType::BISHOP, Color::BLACK));
        placePiece(Position(0, 6), PieceFactory::createPiece(PieceType::KNIGHT, Color::BLACK));
        placePiece(Position(0, 7), PieceFactory::createPiece(PieceType::ROOK, Color::BLACK));
        
        for (int i = 0; i < 8; i++) {
            placePiece(Position(1, i), PieceFactory::createPiece(PieceType::PAWN, Color::BLACK));
        }

        // Initialize Castling Rights (all true initially)
        castlingRights[Color::WHITE] = {true, true};
        castlingRights[Color::BLACK] = {true, true};
    }
    
    void placePiece(Position pos, unique_ptr<Piece> piece) {
        pieces[pos] = move(piece);
    }
    
    void removePiece(Position pos) {
        pieces.erase(pos);
    }
    
    Piece* getPiece(Position pos) const {
        auto it = pieces.find(pos);
        return (it != pieces.end()) ? it->second.get() : nullptr;
    }
    
    bool isOccupied(Position pos) const {
        return pieces.find(pos) != pieces.end();
    }
    
    bool isOccupiedBySameColor(Position pos, Color color) const {
        Piece* piece = getPiece(pos);
        return piece != nullptr && piece->getColor() == color;
    }
    
    bool movePiece(Position from, Position to) {
        auto it = pieces.find(from);
        if (it == pieces.end()) return false;
        
        // Remove captured piece if any
        pieces.erase(to);
        
        // Move the piece
        unique_ptr<Piece> piece = move(it->second);
        pieces.erase(from);
        piece->setMoved(true);
        pieces[to] = move(piece);
        
        // Store last move for en passant
        lastMoveFrom = from;
        lastMoveTo = to;
        
        return true;
    }
    
    Position findKing(Color color) const {
        for (const auto& pair : pieces) {
            if (pair.second->getType() == PieceType::KING && 
                pair.second->getColor() == color) {
                return pair.first;
            }
        }
        return Position(-1, -1);
    }
    
    vector<Position> getAllPiecesOfColor(Color color) const {
        vector<Position> result;
        for (const auto& pair : pieces) {
            if (pair.second->getColor() == color) {
                result.push_back(pair.first);
            }
        }
        return result;
    }
    
    Position getLastMoveFrom() const { return lastMoveFrom; }
    Position getLastMoveTo() const { return lastMoveTo; }
    
    // Castling Rights
    bool canCastleKingSide(Color color) const { return castlingRights.at(color).first; }
    bool canCastleQueenSide(Color color) const { return castlingRights.at(color).second; }

    void disableCastling(Color color, bool kingSide, bool queenSide) {
        if (castlingRights.find(color) == castlingRights.end()) return;
        if (kingSide) castlingRights[color].first = false;
        if (queenSide) castlingRights[color].second = false;
    }
    
    const map<Color, pair<bool, bool>>& getCastlingRights() const { return castlingRights; }
    map<Color, pair<bool, bool>>& getCastlingRightsMutable() { return castlingRights; }
    
    void display() const {
        // Display function uses standard ASCII output
        
        constexpr int cellW = 3;
        
        auto printBorder = [&]() {
            cout << "  +";
            for (int i = 0; i < 8; ++i)
                cout << string(cellW, '-') << "+";
            cout << "\n";
        };
        
        printBorder();
        
        for (int rank = 8; rank >= 1; --rank) {
            int row = 8 - rank;
            cout << rank << " |";
            
            for (int file = 0; file < 8; ++file) {
                Piece* p = getPiece(Position(row, file));
                
                // Use ASCII symbols (two characters for proper spacing)
                string s;
                if (p) {
                    char typeChar = p->getSymbol()[0];
                    Color c = p->getColor();
                    
                    if (c == Color::WHITE) {
                        if (typeChar == 'K') s = "WK";
                        else if (typeChar == 'Q') s = "WQ";
                        else if (typeChar == 'R') s = "WR";
                        else if (typeChar == 'B') s = "WB";
                        else if (typeChar == 'N') s = "WN";
                        else if (typeChar == 'P') s = "WP";
                    } else {
                        if (typeChar == 'K') s = "BK";
                        else if (typeChar == 'Q') s = "BQ";
                        else if (typeChar == 'R') s = "BR";
                        else if (typeChar == 'B') s = "BB";
                        else if (typeChar == 'N') s = "BN";
                        else if (typeChar == 'P') s = "BP";
                    }
                } else {
                    s = "  "; // Two spaces for empty square
                }
                
                // Since s is always 2 characters, we use simple padding logic
                int padLeft = (cellW - s.length()) / 2;
                int padRight = cellW - s.length() - padLeft;
                
                cout << string(padLeft, ' ') << s << string(padRight, ' ') << "|";
            }
            
            cout << " " << rank << "\n";
            printBorder();
        }
        
        cout << "  |";
        for (char f = 'a'; f <= 'h'; ++f) {
            int pad = (cellW - 1) / 2;
            cout << string(pad, ' ') << f << string(cellW - 1 - pad, ' ') << "|";
        }
        cout << "\n";
    }
};

// ==================== PIECE MOVEMENT IMPLEMENTATIONS ====================

// Helper function to check if a square is attacked
bool isSquareAttacked(const Position& pos, Color opponentColor, const Board* board) {
    vector<Position> opponentPieces = board->getAllPiecesOfColor(opponentColor);
    
    // Simulate opponent's attacks
    for (const Position& p : opponentPieces) {
        Piece* oppPiece = board->getPiece(p);
        
        // Create a temporary board where the piece at 'pos' is removed (if it exists)
        // to correctly check if 'pos' is attacked.
        Board tempBoard = *board;
        tempBoard.removePiece(pos);

        // Pawn special case: attacks only happen diagonally
        if (oppPiece->getType() == PieceType::PAWN) {
            int direction = (opponentColor == Color::WHITE) ? -1 : 1;
            
            Position leftAttack(p.getRow() + direction, p.getCol() - 1);
            Position rightAttack(p.getRow() + direction, p.getCol() + 1);

            if (leftAttack == pos || rightAttack == pos) return true;
        } else {
            // General piece attack check
            vector<Position> oppMoves = oppPiece->getPossibleMoves(p, &tempBoard);
            for (const Position& target : oppMoves) {
                if (target == pos) return true;
            }
        }
    }
    return false;
}

vector<Position> King::getPossibleMoves(Position currentPos, const Board* board) const {
    vector<Position> moves;
    int directions[8][2] = {{-1,-1}, {-1,0}, {-1,1}, {0,-1}, {0,1}, {1,-1}, {1,0}, {1,1}};
    int homeRow = (color == Color::WHITE) ? 7 : 0;
    Color opponentColor = getOpponentColor(color);
    
    // Standard 1-step moves
    for (int i = 0; i < 8; i++) {
        Position newPos(currentPos.getRow() + directions[i][0], 
                       currentPos.getCol() + directions[i][1]);
        if (newPos.isValid() && !board->isOccupiedBySameColor(newPos, color)) {
            moves.push_back(newPos);
        }
    }
    
    // Castling Logic
    if (!hasMoved && currentPos.getRow() == homeRow && currentPos.getCol() == 4) {
        
        // King-side Castling (Short)
        if (board->canCastleKingSide(color)) {
            // Squares f1/f8 (col 5) and g1/g8 (col 6) must be empty
            if (!board->isOccupied(Position(homeRow, 5)) && 
                !board->isOccupied(Position(homeRow, 6))) {
                
                // King must not be in, or move through, check
                if (!isSquareAttacked(currentPos, opponentColor, board) && 
                    !isSquareAttacked(Position(homeRow, 5), opponentColor, board) && 
                    !isSquareAttacked(Position(homeRow, 6), opponentColor, board)) {
                    
                    Piece* rook = board->getPiece(Position(homeRow, 7));
                    if (rook && rook->getType() == PieceType::ROOK && !rook->getHasMoved()) {
                         moves.push_back(Position(homeRow, 6)); // Target g1/g8
                    }
                }
            }
        }
        
        // Queen-side Castling (Long)
        if (board->canCastleQueenSide(color)) {
            // Squares d1/d8 (col 3), c1/c8 (col 2), b1/b8 (col 1) must be empty
            if (!board->isOccupied(Position(homeRow, 3)) && 
                !board->isOccupied(Position(homeRow, 2)) &&
                !board->isOccupied(Position(homeRow, 1))) {
                
                // King must not be in, or move through, check
                if (!isSquareAttacked(currentPos, opponentColor, board) && 
                    !isSquareAttacked(Position(homeRow, 3), opponentColor, board) && 
                    !isSquareAttacked(Position(homeRow, 2), opponentColor, board)) {
                    
                    Piece* rook = board->getPiece(Position(homeRow, 0));
                    if (rook && rook->getType() == PieceType::ROOK && !rook->getHasMoved()) {
                        moves.push_back(Position(homeRow, 2)); // Target c1/c8
                    }
                }
            }
        }
    }
    return moves;
}

vector<Position> Queen::getPossibleMoves(Position currentPos, const Board* board) const {
    vector<Position> moves;
    int directions[8][2] = {{-1,-1}, {-1,0}, {-1,1}, {0,-1}, {0,1}, {1,-1}, {1,0}, {1,1}};
    
    for (int d = 0; d < 8; d++) {
        for (int i = 1; i < 8; i++) {
            Position newPos(currentPos.getRow() + directions[d][0]*i, 
                          currentPos.getCol() + directions[d][1]*i);
            if (!newPos.isValid()) break;
            if (board->isOccupiedBySameColor(newPos, color)) break;
            
            moves.push_back(newPos);
            if (board->isOccupied(newPos)) break;
        }
    }
    return moves;
}

vector<Position> Rook::getPossibleMoves(Position currentPos, const Board* board) const {
    vector<Position> moves;
    int directions[4][2] = {{-1,0}, {1,0}, {0,-1}, {0,1}};
    
    for (int d = 0; d < 4; d++) {
        for (int i = 1; i < 8; i++) {
            Position newPos(currentPos.getRow() + directions[d][0]*i, 
                          currentPos.getCol() + directions[d][1]*i);
            if (!newPos.isValid()) break;
            if (board->isOccupiedBySameColor(newPos, color)) break;
            
            moves.push_back(newPos);
            if (board->isOccupied(newPos)) break;
        }
    }
    return moves;
}

vector<Position> Bishop::getPossibleMoves(Position currentPos, const Board* board) const {
    vector<Position> moves;
    // Corrected initialization: removed extra curly brace around {-1,1}
    int directions[4][2] = {{-1,-1}, {-1,1}, {1,-1}, {1,1}};
    
    for (int d = 0; d < 4; d++) {
        for (int i = 1; i < 8; i++) {
            Position newPos(currentPos.getRow() + directions[d][0]*i, 
                          currentPos.getCol() + directions[d][1]*i);
            if (!newPos.isValid()) break;
            if (board->isOccupiedBySameColor(newPos, color)) break;
            
            moves.push_back(newPos);
            if (board->isOccupied(newPos)) break;
        }
    }
    return moves;
}

vector<Position> Knight::getPossibleMoves(Position currentPos, const Board* board) const {
    vector<Position> moves;
    int knightMoves[8][2] = {{-2,-1}, {-2,1}, {-1,-2}, {-1,2}, {1,-2}, {1,2}, {2,-1}, {2,1}};
    
    for (int i = 0; i < 8; i++) {
        Position newPos(currentPos.getRow() + knightMoves[i][0], 
                       currentPos.getCol() + knightMoves[i][1]);
        if (newPos.isValid() && !board->isOccupiedBySameColor(newPos, color)) {
            moves.push_back(newPos);
        }
    }
    return moves;
}

vector<Position> Pawn::getPossibleMoves(Position currentPos, const Board* board) const {
    vector<Position> moves;
    int direction = (color == Color::WHITE) ? -1 : 1;
    
    // Forward move
    Position oneStep(currentPos.getRow() + direction, currentPos.getCol());
    if (oneStep.isValid() && !board->isOccupied(oneStep)) {
        moves.push_back(oneStep);
        
        // Double move from starting position
        if (!hasMoved) {
            Position twoStep(currentPos.getRow() + 2*direction, currentPos.getCol());
            if (twoStep.isValid() && !board->isOccupied(twoStep)) {
                moves.push_back(twoStep);
            }
        }
    }
    
    // Diagonal captures (standard)
    Position leftCapture(currentPos.getRow() + direction, currentPos.getCol() - 1);
    Position rightCapture(currentPos.getRow() + direction, currentPos.getCol() + 1);
    
    if (leftCapture.isValid() && board->isOccupied(leftCapture) && 
        !board->isOccupiedBySameColor(leftCapture, color)) {
        moves.push_back(leftCapture);
    }
    
    if (rightCapture.isValid() && board->isOccupied(rightCapture) && 
        !board->isOccupiedBySameColor(rightCapture, color)) {
        moves.push_back(rightCapture);
    }
    
    // En passant
    Position lastMoveTo = board->getLastMoveTo();
    Position lastMoveFrom = board->getLastMoveFrom();
    
    if (lastMoveTo.isValid()) {
        Piece* lastMovedPiece = board->getPiece(lastMoveTo);
        
        if (lastMovedPiece && lastMovedPiece->getType() == PieceType::PAWN && 
            lastMovedPiece->getColor() != color) {
            
            int rowDiff = abs(lastMoveTo.getRow() - lastMoveFrom.getRow());
            if (rowDiff == 2) {
                
                if (lastMoveTo.getRow() == currentPos.getRow()) {
                    
                    int colDiff = lastMoveTo.getCol() - currentPos.getCol();
                    if (colDiff == 1 || colDiff == -1) {
                        
                        Position enPassantTarget(currentPos.getRow() + direction, lastMoveTo.getCol());
                        
                        if (enPassantTarget.isValid() && !board->isOccupied(enPassantTarget)) {
                            moves.push_back(enPassantTarget);
                        }
                    }
                }
            }
        }
    }
    
    return moves;
}

// ==================== GAME STATE / RULES ====================
class ChessRules {
public:
    virtual ~ChessRules() {}
    
    virtual bool isValidMove(Move& move, const Board& board) const = 0; 
    virtual bool isInCheck(Color color, const Board& board) const = 0;
    virtual bool isCheckmate(Color color, const Board& board) const = 0;
    virtual bool isStalemate(Color color, const Board& board) const = 0;
    virtual bool wouldMoveCauseCheck(const Move& move, const Board& board, Color kingColor) const = 0;
};

class StandardChessRules : public ChessRules {
public:
    bool isValidMove(Move& move, const Board& board) const override {
        Piece* piece = board.getPiece(move.getFrom());
        if (!piece) return false;
        
        Color playerColor = piece->getColor();
        
        vector<Position> possibleMoves = piece->getPossibleMoves(move.getFrom(), &board);
        
        bool validDestination = false;
        for (const Position& pos : possibleMoves) {
            if (pos == move.getTo()) {
                validDestination = true;
                break;
            }
        }
        
        if (!validDestination) return false;
        
        // --- 2. Identify and Flag Special Moves ---
        
        // Castling Check (King moves two squares horizontally)
        if (piece->getType() == PieceType::KING && 
            abs(move.getFrom().getCol() - move.getTo().getCol()) == 2) {
            
            if (move.getTo().getCol() == 6) { // King-side
                move.setCastling(Position(move.getFrom().getRow(), 7), Position(move.getFrom().getRow(), 5));
            } else if (move.getTo().getCol() == 2) { // Queen-side
                move.setCastling(Position(move.getFrom().getRow(), 0), Position(move.getFrom().getRow(), 3));
            }
        }
        
        // En Passant Check (Pawn moves diagonally to an empty square)
        else if (piece->getType() == PieceType::PAWN && 
                 move.getTo().getCol() != move.getFrom().getCol() && // Diagonal
                 !board.isOccupied(move.getTo())) {                  // Empty destination
            
            // The captured pawn is on the same file as the destination, but on the current rank
            int capturedRow = move.getFrom().getRow();
            int capturedCol = move.getTo().getCol();
            move.setEnPassant(Position(capturedRow, capturedCol));
        }

        // Promotion check (Pawn reaches the last rank)
        if (piece->getType() == PieceType::PAWN) {
            int promotionRank = (playerColor == Color::WHITE) ? 0 : 7;
            if (move.getTo().getRow() == promotionRank) {
                // For the console game, promotion to Queen is assumed for simplicity.
                // In the interactive loop, we will prompt the user if needed.
                move.setPromotion(PieceType::QUEEN);
            }
        }
        
        // Normal Capture Check (Needed for Move object to record captured piece if not En Passant)
        if (!move.getIsEnPassant()) {
            Piece* captured = board.getPiece(move.getTo());
            if (captured) {
                move.setCapturedPiece(captured->getType());
            }
        } else {
            // For En Passant, set the captured piece type from the captured position
            Position capturedPos = move.getEnPassantCapturedPos();
            Piece* captured = board.getPiece(capturedPos);
            if (captured) {
                move.setCapturedPiece(captured->getType());
            }
        }

        // Check if move would put own king in check
        return !wouldMoveCauseCheck(move, board, playerColor);
    }
    
    bool wouldMoveCauseCheck(const Move& move, const Board& board, Color kingColor) const override {
        // Create a deep copy of the board to simulate the move
        Board tempBoard(board);
        
        // Execute the move on the copy (simulating MoveCommand::execute logic)
        if (move.getIsCastling()) {
            tempBoard.movePiece(move.getFrom(), move.getTo());
            tempBoard.movePiece(move.getRookFrom(), move.getRookTo());
        } 
        else if (move.getIsEnPassant()) {
            tempBoard.removePiece(move.getEnPassantCapturedPos());
            tempBoard.movePiece(move.getFrom(), move.getTo());
        }
        else if (move.getIsPromotion()) {
            tempBoard.removePiece(move.getFrom());
            tempBoard.placePiece(move.getTo(), PieceFactory::createPiece(move.getPromotionPiece(), kingColor));
        }
        else {
            tempBoard.movePiece(move.getFrom(), move.getTo());
        }
        
        // Check if king is in check after the move
        return isInCheck(kingColor, tempBoard);
    }
    
    bool isInCheck(Color color, const Board& board) const override {
        Position kingPos = board.findKing(color);
        if (!kingPos.isValid()) return false;
        
        Color opponentColor = getOpponentColor(color);
        // The check against isSquareAttacked is more accurate than iterating through all opponent pieces moves.
        return isSquareAttacked(kingPos, opponentColor, &board);
    }
    
    bool isCheckmate(Color color, const Board& board) const override {
        if (!isInCheck(color, board)) return false;
        return !hasAnyLegalMove(color, board);
    }
    
    bool isStalemate(Color color, const Board& board) const override {
        if (isInCheck(color, board)) return false;
        return !hasAnyLegalMove(color, board);
    }
    
private:
    bool hasAnyLegalMove(Color color, const Board& board) const {
        vector<Position> pieces = board.getAllPiecesOfColor(color);
        
        for (const Position& pos : pieces) {
            Piece* piece = board.getPiece(pos);
            vector<Position> moves = piece->getPossibleMoves(pos, &board);
            
            for (const Position& targetPos : moves) {
                Move testMove(pos, targetPos, piece->getType(), color);
                // We must pass the move by reference to allow it to be flagged
                if (isValidMove(testMove, board)) {
                    return true;
                }
            }
        }
        return false;
    }
};

// ==================== COMMAND PATTERN ====================
class Command {
public:
    virtual ~Command() {}
    virtual bool execute() = 0;
    virtual void undo() = 0;
    virtual string getDescription() const = 0;
};

class MoveCommand : public Command {
private:
    Board* board;
    Move move;
    unique_ptr<Piece> capturedPiece;
    Position originalCapturedPos;
    bool wasExecuted;
    bool originalHasMoved;
    map<Color, pair<bool, bool>> originalCastlingRights;

public:
    MoveCommand(Board* b, const Move& m) 
        : board(b), move(m), capturedPiece(nullptr), originalCapturedPos(-1,-1), wasExecuted(false) {
        
        Piece* piece = board->getPiece(move.getFrom());
        if (piece) originalHasMoved = piece->getHasMoved();
        else originalHasMoved = false;
        
        originalCastlingRights = board->getCastlingRights();
    }
    
    bool execute() override {
        // 1. Store captured position for undo (if any)
        originalCapturedPos = move.getIsEnPassant() ? move.getEnPassantCapturedPos() : move.getTo();

        // --- 2. Handle Capture ---
        if (move.getCapturedPieceType() != PieceType::NONE) {
            Piece* captured = board->getPiece(originalCapturedPos);
            if (captured) {
                capturedPiece = captured->clone();
                board->removePiece(originalCapturedPos);
            }
        }

        // --- 3. Move Pieces ---
        if (move.getIsCastling()) {
            board->movePiece(move.getFrom(), move.getTo()); 
            board->movePiece(move.getRookFrom(), move.getRookTo());
        } 
        else {
            board->movePiece(move.getFrom(), move.getTo());
            
            // Handle Promotion after moving the pawn to the final rank
            if (move.getIsPromotion()) {
                board->removePiece(move.getTo());
                board->placePiece(move.getTo(), 
                                  PieceFactory::createPiece(move.getPromotionPiece(), move.getColor()));
            }
        }
        
        // --- 4. Update Castling Rights ---
        Color color = move.getColor();
        if (move.getPieceType() == PieceType::KING) {
            board->disableCastling(color, true, true);
        } else if (move.getPieceType() == PieceType::ROOK) {
            int homeRow = (color == Color::WHITE) ? 7 : 0;
            if (move.getFrom().getRow() == homeRow) {
                if (move.getFrom().getCol() == 0) board->disableCastling(color, false, true); 
                if (move.getFrom().getCol() == 7) board->disableCastling(color, true, false); 
            }
        }
        
        wasExecuted = true;
        return wasExecuted;
    }
    
    void undo() override {
        if (!wasExecuted) return;
        
        // --- 1. Restore Castling Rights ---
        board->getCastlingRightsMutable() = originalCastlingRights;
        
        // --- 2. Handle Castling Undo ---
        if (move.getIsCastling()) {
            // Undo King move
            board->movePiece(move.getTo(), move.getFrom()); 
            board->getPiece(move.getFrom())->setMoved(originalHasMoved);
            
            // Undo Rook move
            board->movePiece(move.getRookTo(), move.getRookFrom());
            board->getPiece(move.getRookFrom())->setMoved(false);
        } 
        // --- 3. Handle Normal/En Passant/Promotion Undo ---
        else {
            // If promotion happened, remove promoted piece before moving pawn back
            if (move.getIsPromotion()) {
                 board->removePiece(move.getTo());
                 board->placePiece(move.getTo(), PieceFactory::createPiece(PieceType::PAWN, move.getColor()));
            }
            
            // Undo main piece move
            board->movePiece(move.getTo(), move.getFrom());
            board->getPiece(move.getFrom())->setMoved(originalHasMoved);
            
            // Restore captured piece if any
            if (capturedPiece) {
                board->placePiece(originalCapturedPos, capturedPiece->clone());
            }
        }
    }
    
    string getDescription() const override {
        return move.toNotation();
    }
    
    Move getMove() const { return move; }
};

// ==================== OBSERVER PATTERN ====================
class GameObserver {
public:
    virtual ~GameObserver() {}
    virtual void onBoardUpdate(const Board& board) = 0;
    virtual void onGameEnd(GameEndReason reason, const string& winner) = 0;
    virtual void onCheck(Color color) = 0;
    virtual void onInvalidMove(const string& reason) = 0;
};

class ConsoleObserver : public GameObserver {
public:
    void onBoardUpdate(const Board& board) override {
        cout << "\n====================================" << endl;
        cout << "           C++ CLI CHESS            " << endl;
        cout << "====================================" << endl;
        board.display();
    }
    
    void onGameEnd(GameEndReason reason, const string& winner) override {
        cout << "\n====================================" << endl;
        cout << "           !!! GAME OVER !!!        " << endl;
        cout << "====================================" << endl;
        switch (reason) {
            case GameEndReason::CHECKMATE:
                cout << "Checkmate! " << winner << " wins!" << endl;
                break;
            case GameEndReason::STALEMATE:
                cout << "Stalemate! Game is a draw." << endl;
                break;
            case GameEndReason::RESIGNATION:
                cout << winner << " wins by resignation!" << endl;
                break;
            // ... other reasons
            default:
                cout << "Game ended: " << winner << " wins." << endl;
        }
    }
    
    void onCheck(Color color) override {
        cout << "\n*** " << colorToString(color) << " is in CHECK! ***" << endl;
    }
    
    void onInvalidMove(const string& reason) override {
        cout << "\n[ERROR] Invalid move: " << reason << endl;
    }
};

// ==================== USER / MATCH CLASS ====================
class User {
private:
    string id;
    string name;
public:
    User(const string& userId, const string& userName) : id(userId), name(userName) {}
    string getId() const { return id; }
    string getName() const { return name; }
};

class Match {
private:
    shared_ptr<User> whitePlayer;
    shared_ptr<User> blackPlayer;
    unique_ptr<Board> board;
    unique_ptr<ChessRules> rules;
    Color currentTurn;
    GameStatus status;
    vector<unique_ptr<MoveCommand>> moveHistory;
    vector<shared_ptr<GameObserver>> observers;
    int currentMoveIndex;

public:
    Match(shared_ptr<User> white, shared_ptr<User> black) 
        : whitePlayer(white), blackPlayer(black),
          board(make_unique<Board>()), rules(make_unique<StandardChessRules>()),
          currentTurn(Color::WHITE), status(GameStatus::IN_PROGRESS),
          currentMoveIndex(-1) {}
    
    void addObserver(shared_ptr<GameObserver> observer) {
        observers.push_back(observer);
    }
    
    MoveResult makeMove(Position from, Position to) {
        if (status != GameStatus::IN_PROGRESS) {
            notifyInvalidMove("Game is not in progress.");
            return MoveResult::GAME_NOT_IN_PROGRESS;
        }
        
        shared_ptr<User> player = (currentTurn == Color::WHITE) ? whitePlayer : blackPlayer;
        
        Piece* piece = board->getPiece(from);
        if (!piece || piece->getColor() != currentTurn) {
            notifyInvalidMove("Invalid piece selection or not your piece.");
            return MoveResult::INVALID_PIECE;
        }
        
        Move move(from, to, piece->getType(), currentTurn);
        
        // isValidMove mutates the 'move' object to set special flags
        if (!rules->isValidMove(move, *board)) {
            if (rules->wouldMoveCauseCheck(move, *board, currentTurn)) {
                notifyInvalidMove("Move would put your king in check.");
                return MoveResult::WOULD_CAUSE_CHECK;
            }
            notifyInvalidMove("Invalid destination or illegal move.");
            return MoveResult::INVALID_DESTINATION;
        }
        
        // Clear history for future moves
        while (moveHistory.size() > (size_t)(currentMoveIndex + 1)) {
            moveHistory.pop_back();
        }
        
        auto command = make_unique<MoveCommand>(board.get(), move);
        command->execute();
        moveHistory.push_back(std::move(command));
        currentMoveIndex++;
        
        cout << player->getName() << " moved: " << move.toNotation() << endl;
        
        notifyBoardUpdate();
        
        // Check game end conditions
        Color opponentColor = getOpponentColor(currentTurn);
        
        if (rules->isCheckmate(opponentColor, *board)) {
            endGame(player, GameEndReason::CHECKMATE);
        } 
        else if (rules->isStalemate(opponentColor, *board)) {
            endGame(nullptr, GameEndReason::STALEMATE);
        } 
        else {
            currentTurn = opponentColor;
            if (rules->isInCheck(opponentColor, *board)) {
                notifyCheck(opponentColor);
            }
        }
        
        return MoveResult::SUCCESS;
    }
    
    void endGame(shared_ptr<User> winner, GameEndReason reason) {
        status = GameStatus::COMPLETED;
        string winnerName = winner ? winner->getName() : "Draw";
        notifyGameEnd(reason, winnerName);
    }
    
    bool undoMove() {
        if (currentMoveIndex < 0) return false;
        moveHistory[currentMoveIndex]->undo();
        currentMoveIndex--;
        currentTurn = getOpponentColor(currentTurn);
        notifyBoardUpdate();
        cout << "Move undone." << endl;
        return true;
    }
    
    // Getters
    Color getCurrentTurn() const { return currentTurn; }
    GameStatus getStatus() const { return status; }
    shared_ptr<User> getWhitePlayer() const { return whitePlayer; }
    shared_ptr<User> getBlackPlayer() const { return blackPlayer; }

private:
    void notifyBoardUpdate() {
        for (auto& observer : observers) observer->onBoardUpdate(*board);
    }
    void notifyGameEnd(GameEndReason reason, const string& winner) {
        for (auto& observer : observers) observer->onGameEnd(reason, winner);
    }
    void notifyCheck(Color color) {
        for (auto& observer : observers) observer->onCheck(color);
    }
    void notifyInvalidMove(const string& reason) {
        for (auto& observer : observers) observer->onInvalidMove(reason);
    }
};

// ==================== INTERACTIVE GAME LOOP ====================

void ConsoleGameLoop() {
    cout << "\n" << string(50, '=') << endl;
    cout << "        INTERACTIVE C++ CHESS GAME         " << endl;
    cout << string(50, '=') << endl;
    
    string name1, name2;
    cout << "Enter White Player Name (Default: Player1): ";
    getline(cin, name1);
    if (name1.empty()) name1 = "Player1";

    cout << "Enter Black Player Name (Default: Player2): ";
    getline(cin, name2);
    if (name2.empty()) name2 = "Player2";

    auto white = make_shared<User>("ID_W", name1);
    auto black = make_shared<User>("ID_B", name2);
    
    Match match(white, black);
    match.addObserver(make_shared<ConsoleObserver>());
    
    // Initial display
    cout << "\nGame started: " << name1 << " (White) vs " << name2 << " (Black)." << endl;
    // The observer handles the initial display when added.

    while (match.getStatus() == GameStatus::IN_PROGRESS) {
        shared_ptr<User> currentPlayer = 
            (match.getCurrentTurn() == Color::WHITE) ? white : black;

        cout << "\n------------------------------------" << endl;
        cout << colorToString(match.getCurrentTurn()) << "'s turn (" << currentPlayer->getName() << "):" << endl;
        cout << "Enter move (e.g., e2e4), 'undo', 'resign', or 'quit': ";
        
        string input;
        if (!getline(cin, input)) break; // Handle EOF

        // Convert input to lowercase for command processing
        transform(input.begin(), input.end(), input.begin(), ::tolower);
        
        if (input == "quit") {
            cout << "Game quit by request." << endl;
            break;
        } else if (input == "resign") {
            shared_ptr<User> winner = (match.getCurrentTurn() == Color::WHITE) ? black : white;
            match.endGame(winner, GameEndReason::RESIGNATION);
            break;
        } else if (input == "undo") {
            if (!match.undoMove()) {
                cout << "[INFO] Cannot undo first move." << endl;
            }
            continue;
        } else if (input.length() == 4) {
            // Standard move format: e2e4 -> from: e2, to: e4
            string fromStr = input.substr(0, 2);
            string toStr = input.substr(2, 2);
            
            Position from = Position::fromChessNotation(fromStr);
            Position to = Position::fromChessNotation(toStr);
            
            if (!from.isValid() || !to.isValid()) {
                cout << "[ERROR] Invalid chess notation. Use format like 'e2e4'." << endl;
                continue;
            }
            
            match.makeMove(from, to);
        } else {
            cout << "[ERROR] Unknown command or invalid move format. Try 'e2e4', 'undo', or 'resign'." << endl;
        }
    }
    
    cout << "\n--- Game Session Ended ---" << endl;
}

// ==================== MAIN FUNCTION ====================
int main() {
    // Fix Unicode output on Windows terminals (where CP_UTF8 is typically 65001)
    #ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
    #endif

    // Set locale to support Unicode piece symbols (for C++ stream handling)
    setlocale(LC_ALL, "en_US.UTF-8"); 
    
    // Start the interactive game
    ConsoleGameLoop();
    
    return 0;
}