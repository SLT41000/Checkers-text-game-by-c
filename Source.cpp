#include "chess.hpp"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>
#include <vector>
using namespace chess;
using std::cin, std::cout, std::string;

string input() {
    string line, result;
    if (!std::getline(cin, line)) return "quit";
    for (unsigned char c : line)
        if (!std::isspace(c)) result += char(std::tolower(c));
    return result;
}

void draw(const Board& board, bool ascii, bool flip, const string& last) {
    static const char* symbols[] = {"♙","♘","♗","♖","♕","♔","♟","♞","♝","♜","♛","♚"};
    const string files = flip ? "     h   g   f   e   d   c   b   a" : "     a   b   c   d   e   f   g   h";
    cout << '\n' << files << "\n   +---+---+---+---+---+---+---+---+\n";
    for (int row = 0; row < 8; ++row) {
        int rank = flip ? row : 7-row;
        cout << ' ' << rank+1 << " |";
        for (int col = 0; col < 8; ++col) {
            int file = flip ? 7-col : col;
            int p = board.at(Square(8*rank + file));
            string icon = (file+rank)%2 ? " " : ".";
            if (p != int(Piece::NONE)) icon = ascii ? string(1, "PNBRQKpnbrqk"[p]) : string(symbols[p]);
            string square{char('a'+file), char('1'+rank)};
            bool marked = last.size() >= 4 && (last.substr(0,2)==square || last.substr(2,2)==square);
            cout << (marked ? "[" : " ") << icon << (marked ? "]|" : " |");
        }
        cout << ' ' << rank+1 << '\n';
    }
    cout << "   +---+---+---+---+---+---+---+---+\n" << files << '\n';
    if (ascii) cout << "   White: PNBRQK    Black: pnbrqk\n";
    if (!last.empty()) cout << "   Last move: " << last << '\n';
}

// Evaluate from the side to move, so each search level can negate its reply.
int evaluate(const Board& board) {
    constexpr int values[] = {100, 320, 330, 500, 900, 0};
    int total = 0;
    for (int i = 0; i < 64; ++i) {
        Piece piece = board.at(Square(i));
        if (piece == Piece::NONE) continue;
        bool white = piece.color() == Color::WHITE;
        int rank = white ? i/8 : 7-i/8;
        int center = 14 - std::abs(2*(i%8)-7) - std::abs(2*rank-7);
        int score = values[int(piece.type())];
        if (piece.type() == PieceType::PAWN) score += 6*rank + center;
        if (piece.type() == PieceType::KNIGHT || piece.type() == PieceType::BISHOP)
            score += 4*center;
        total += white ? score : -score;
    }
    return board.sideToMove() == Color::WHITE ? total : -total;
}

int search(Board& board, int depth, int alpha, int beta, Move* best = nullptr) {
    auto result = board.isGameOver().second;
    if (result == GameResult::LOSE) return -30000-depth;
    if (result == GameResult::DRAW) return 0;
    if (!depth) return evaluate(board);
    Movelist moves;
    movegen::legalmoves(moves, board);
    std::partition(moves.begin(), moves.end(), [&](Move m) { return board.isCapture(m); });
    for (Move m : moves) {
        board.makeMove(m);
        int score = -search(board, depth-1, -beta, -alpha);
        board.unmakeMove(m);
        if (score > alpha) {
            alpha = score;
            if (best) *best = m;
        }
        if (alpha >= beta) break;
    }
    return alpha;
}

int main(int argc, char** argv) {
    bool ascii = argc > 1 && string(argv[1]) == "--ascii";
    cout << R"(
      _+_     T E R M I N A L
     (___)    C H E S S
      | |     1  Play the bot
     /___\    2  Two players
    [_____]   Q  Quit

)";
    string mode;
    do {
        cout << "Choose mode > ";
        mode = input();
        if (mode == "q" || mode == "quit") return 0;
    } while (mode != "1" && mode != "2");
    bool solo = mode == "1";
    bool flip = false;
    if (solo) {
        string side;
        do {
            cout << "Your side: [W]hite or [B]lack > ";
            side = input();
            if (side == "q" || side == "quit") return 0;
        } while (side != "w" && side != "b" && side != "white" && side != "black");
        flip = side.front() == 'b';
    }
    Board board;
    std::vector<Move> history;
    cout << "Move: e2e4 or e2 e4 | moves | undo | quit\n";
    while (true) {
        draw(board, ascii, flip, history.empty() ? "" : uci::moveToUci(history.back()));
        bool white = board.sideToMove() == Color::WHITE;
        auto [reason, result] = board.isGameOver();
        if (result == GameResult::LOSE) {
            cout << "Checkmate! " << (white ? "Black" : "White") << " wins.\n";
            break;
        }
        if (result == GameResult::DRAW) {
            cout << "Draw: " << (reason == GameResultReason::STALEMATE ? "stalemate" :
                board.isRepetition() ? "threefold repetition" :
                board.isHalfMoveDraw() ? "50-move rule" : "insufficient material") << "\n";
            break;
        }
        if (solo && white == flip) {
            Move reply;
            search(board, 3, -40000, 40000, &reply);
            cout << "Bot plays: " << uci::moveToUci(reply) << '\n';
            board.makeMove(reply);
            history.push_back(reply);
            continue;
        }
        Movelist legal;
        movegen::legalmoves(legal, board);
        if (board.inCheck()) cout << "Check!\n";
        while (true) {
            cout << (white ? "White" : "Black") << " > ";
            string cmd = input();
            if (cmd == "quit" || cmd == "q") return 0;
            if (cmd == "moves") {
                for (Move m : legal) cout << uci::moveToUci(m) << ' ';
                cout << '\n';
                continue;
            }
            if (cmd == "undo") {
                const size_t steps = solo ? 2 : 1;
                if (history.size() < steps) { cout << "Nothing to undo.\n"; continue; }
                for (size_t i = 0; i < steps; ++i) {
                    board.unmakeMove(history.back());
                    history.pop_back();
                }
                break;
            }
            if (cmd == "o-o" || cmd == "0-0") cmd = white ? "e1g1" : "e8g8";
            if (cmd == "o-o-o" || cmd == "0-0-0") cmd = white ? "e1c1" : "e8c8";
            auto it = std::find_if(legal.begin(), legal.end(), [&](Move m) {
                string text = uci::moveToUci(m);
                return cmd == text || (cmd.size()==4 && cmd+"q" == text);
            });
            if (it == legal.end()) { cout << "Illegal move. Type moves for options.\n"; continue; }
            history.push_back(*it);
            board.makeMove(*it);
            break;
        }
    }
}
