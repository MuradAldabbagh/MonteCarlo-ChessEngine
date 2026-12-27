#include <iostream> // Adding multiple libraries.
#include <string> 
#include <vector> // Used for generated move list.
#include <cstdint> // For fixed-width int types.


using namespace std;

enum Pieces {Empty, wpawn, wknight, wbishop, wrook, wqueen, wking, bpawn, bknight, bbishop, brook, bqueen, bking};

enum MoveType : uint8_t {
    // Every move type is represented by a 4-bit number from 0 to 15. Bit 2 (val 4) indicates a 'capture'. Bit 3 (val 8) indicates a 'promotion'.
    quiet = 0, doublePawnPush = 1, castleKingside = 2, castleQueenside = 3, capture = 4, enPassant = 5,
    promotionKnight = 8, promotionBishop = 9, promotionRook = 10, promotionQueen = 11,
    promotionCaptureKnight = 12, promotionCaptureBishop = 13, promotionCaptureRook = 14, promotionCaptureQueen = 15
};

enum Colour {white, black}; 

class Move {
    // A single move, packed into 16 bits. Bits 0 to 5 indicate starting square, bits 6 to 11 indicate target square.
    // Bits 12 to 15 indicate move type.
    public:
        uint16_t data = 0;
        Move(int from, int to, MoveType type) : data (from | (to << 6) | (type << 12)) {}
        int from();
        int to();
        int type();
        bool isCapture() {return type() & 4;} // Returns true if 'capture' bit is set.
        bool isPromotion() {return type() & 8;} // Returns true if 'promotion' bit is set.
}; 


// Direction tables, change in {row, column}.
static const int Knight_Dir[8][2] = {{-1,2}, {1,2}, {2,1}, {2,-1}, {-2,1}, {-2,-1}, {-1,-2}, {1,-2}}; // L-shaped jump.
static const int King_Dir[8][2] = {{1,1}, {1,0}, {1,-1}, {0,-1}, {-1,-1}, {-1,0}, {-1,1}, {0,1}}; // 8 neighbouring squares, Queen can slide along these too.
static const int Rook_Dir[4][2] = {{1,0}, {0,1}, {-1,0}, {0,-1}}; // Straight lines only.
static const int Bishop_Dir[4][2] = {{1,1}, {1,-1}, {-1,-1}, {-1,1}}; // Diagonals only.

// Helper functions.
inline bool isWhite(Pieces piece) {return piece >= wpawn && piece <= wking;} // Is it white?
inline bool isBlack(Pieces piece) {return piece >= bpawn && piece <= bking;} // Is it black? 
inline bool isColour(Pieces piece, Colour colour) {return (colour == white) ? isWhite(piece) : isBlack(piece);} // Is it the given colour?
inline bool inBounds(int row, int col) {return row >= 0 && row < 8 && col >= 0 && col < 8;} // Is the square (row, col) on the board?
inline Colour opposite(Colour colour) {return colour == white ? black : white;} // Other colour.

// Converts square index (0-63) to algebraic notation (e.g. 0 -> a8, 63 -> h1).
inline string squareName(int square) {
    return string(1, 'a' + (square % 8)) + to_string(8 - (square / 8));
}

class ChessGame {
    // Holds game state, including board position, side to move, castling rights, and en passant square.
    private:
        Pieces _board[8][8]; // The board as [row][column]. Row zero is rank 8 (black's back rank).
        Colour sideToMove = white; // White moves first.
        uint8_t _castles = 0b1111; // Castling rights, one bit each: W_O-O is (0001), W_O-O-O is (0010), is B_O-O (0100), and B_O-O-O is (1000).
        int8_t _enPassantSq = -1; // Square where en passant is possible, -1 if not.

        // Generates all possible moves for a piece that can only move one square in each direction (King, Knight, Pawn).
        void singleStepMove(int square, const int delta[][2], int n, vector<Move>& moves) const {
            int row = square / 8, col = square % 8;
            for (int i = 0; i < n; i++) {
                int newRow = row + delta[i][0], newCol = col + delta[i][1];
                int to = newRow * 8 + newCol; // Target square index.
                if (!inBounds(newRow, newCol)) continue; // Skip if out of bounds.
                Pieces target = _board[newRow][newCol];
                if (target == Empty) moves.push_back(Move(square, to, quiet)); // If empty, normal move.
                else if (!isColour(target, sideToMove)) moves.push_back(Move(square, to, capture)); // If occupied by opponent, capture move.
            }
        }

        // Generates all possible moves for a piece that can slide along straight lines (Rook, Bishop, Queen).
        void slideMove(int square, const int delta[][2], int n, vector<Move>& moves) const {
            int row = square / 8, col = square % 8;
            for (int i = 0; i < n; i++) {
                int newRow = row + delta[i][0], newCol = col + delta[i][1];
                int to = newRow * 8 + newCol; // Target square index.
                if (!inBounds(newRow, newCol)) continue; // Skip if out of bounds.
                Pieces target = _board[newRow][newCol];
                if (target == Empty) moves.push_back(Move(square, to, quiet)); // If empty, normal move.
                else if (!isColour(target, sideToMove)) moves.push_back(Move(square, to, capture)); // If occupied by opponent, capture move.
            }
        }

    public:
        ChessGame() {
            _board[0][0] = brook; // Black pieces are capitalised
            _board[0][1] = bknight;
            _board[0][2] = bbishop;
            _board[0][3] = bqueen;
            _board[0][4] = bking;
            _board[0][5] = bbishop;
            _board[0][6] = bknight;
            _board[0][7] = brook;

            _board[7][0] = wrook; // White pieces are lower case
            _board[7][1] = wknight;
            _board[7][2] = wbishop;
            _board[7][3] = wqueen;
            _board[7][4] = wking;
            _board[7][5] = wbishop;
            _board[7][6] = wknight;
            _board[7][7] = wrook;
            
            for (int i = 0; i < 8; i++) {
                _board[1][i] = bpawn; // Black pawns
                _board[6][i] = wpawn; // White pawns
            }
            
            for (int i = 2; i < 6; i++) {
                for (int j = 0; j < 8; j++) {
                    _board[i][j] = Empty; // Empty squares
                }
            }
        }

        // Prints board state to console.
        void printBoard() {
            for (int i = 0; i < 8; i++) {
                for (int j = 0; j < 8; j++) {
                    cout << _board[i][j] << " ";
                }
                cout << endl;
            }
        }
};


int main() {
    ChessGame game;
    game.printBoard();

    return 0;
}