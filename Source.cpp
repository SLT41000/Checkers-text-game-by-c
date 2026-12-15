#include "chess.hpp"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <cstdio>
#include <cstdlib>
#ifndef _WIN32
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#endif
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

// Board starts at terminal column 5, row 4. Each cell has 3 clickable
// characters plus one separator. SGR mouse reports use 1-based coordinates.
struct Terminal {
    bool active = false;
#ifndef _WIN32
    termios saved{};
    static bool fits() {
        winsize size{};
        return ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 &&
               size.ws_col >= 44 && size.ws_row >= 22;
    }
    explicit Terminal(bool enabled) {
        const char* term = std::getenv("TERM");
        if (!enabled || !term || string(term)=="dumb" || !isatty(STDOUT_FILENO) ||
            !fits() || tcgetattr(STDIN_FILENO, &saved)) return;
        auto config = saved;
        config.c_lflag &= ~(ICANON | ECHO | ISIG | IEXTEN);
        config.c_cc[VMIN] = 1;
        config.c_cc[VTIME] = 0;
        if (tcsetattr(STDIN_FILENO, TCSANOW, &config)) return;
        active = true;
        cout << "\033[?1000h\033[?1006h" << std::flush;
    }
    ~Terminal() {
        if (active) {
            cout << "\033[?1006l\033[?1000l\n" << std::flush;
            tcsetattr(STDIN_FILENO, TCSANOW, &saved);
        }
    }
#else
    explicit Terminal(bool) {}
    static bool fits() { return false; }
#endif
};

string mouseSquare(bool flip) {
    string seq;
    for (int i=0; i<32; ++i) {
        int c = cin.get();
        if (c == EOF || c == 3 || c == 4) return "quit";
        seq += char(c);
        if (i > 0 && c >= '@' && c <= '~') break;
        if (i == 0 && c != '[') return "";
    }
    int x, y;
    char action;
    if (std::sscanf(seq.c_str(), "[<0;%5d;%5d%c", &x, &y, &action) != 3 ||
        action != 'M' || !Terminal::fits() || x<5 || x>35 || (x-5)%4==3 || y<4 || y>11)
        return "";
    int col = (x-5)/4, row = y-4;
    return {char(flip ? 'h'-col : 'a'+col), char(flip ? '1'+row : '8'-row)};
}

void draw(const Board& board, bool ascii, bool flip, const string& last,
          const string& selected = "", const string& targets = "") {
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
            if (square == selected) cout << "{" << icon << "}|";
            else if (targets.find(square) != string::npos) cout << "<" << icon << ">|";
            else cout << (marked ? "[" : " ") << icon << (marked ? "]|" : " |");
        }
        cout << ' ' << rank+1 << '\n';
    }
    cout << "   +---+---+---+---+---+---+---+---+\n" << files << '\n';
    if (ascii) cout << "   White: PNBRQK    Black: pnbrqk\n";
    if (!last.empty()) cout << "   Last move: " << last << '\n';
}

string interactiveMove(const Board& board, bool ascii, bool flip, const string& last,
                       const Movelist& legal, string notice) {
    string selected, typed;
    while (true) {
        string targets;
        if (!selected.empty()) {
            for (Move m : legal) {
                string move = uci::moveToUci(m);
                if (move.substr(0,2) == selected) targets += move.substr(2,2) + " ";
            }
        }
        cout << "\033[2J\033[H";
        draw(board, ascii, flip, last, selected, targets);
        cout << "Click piece, then target | moves undo quit\n";
        if (!selected.empty()) cout << "Selected: " << selected << "   < > legal targets\n";
        if (!notice.empty()) cout << notice << '\n';
        if (board.inCheck()) cout << "Check!\n";
        cout << (board.sideToMove()==Color::WHITE ? "White" : "Black") << " > " << typed;
        while (true) {
            int c = cin.get();
            if (c == EOF || c == 3 || c == 4) return "quit";
            if (c == '\n' || c == '\r') { cout << '\n'; return typed; }
            if (c == 127 || c == 8) {
                if (!typed.empty()) { typed.pop_back(); cout << "\b \b"; }
                continue;
            }
            if (c != 27) {
                if (c > 32 && c < 127 && typed.size()<12) {
                    typed += char(std::tolower(c));
                    cout << typed.back();
                }
                continue;
            }
            string sq = mouseSquare(flip);
            if (sq == "quit") return sq;
            if (sq.empty()) continue;
            typed.clear();
            notice.clear();
            if (sq == selected) selected.clear();
            else if (targets.find(sq) != string::npos) return selected + sq;
            else if (board.at(Square(sq)).color() == board.sideToMove()) selected = sq;
            else notice = selected.empty() ? "Choose your own piece." : "Illegal move. Try a marked square.";
            break;
        }
    }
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
    bool ascii = false, mouse = true;
    for (int i=1; i<argc; ++i) {
        if (string(argv[i]) == "--ascii") ascii = true;
        if (string(argv[i]) == "--no-mouse") mouse = false;
    }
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
    Terminal terminal(mouse);
    Board board;
    std::vector<Move> history;
    cout << "Move: e2e4 or e2 e4 | moves | undo | quit\n";
    while (true) {
        string last = history.empty() ? "" : uci::moveToUci(history.back());
        bool white = board.sideToMove() == Color::WHITE;
        auto [reason, result] = board.isGameOver();
        if (terminal.active) cout << "\033[2J\033[H";
        if (!terminal.active || result != GameResult::NONE || (solo && white == flip))
            draw(board, ascii, flip, last);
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
        string notice;
        while (true) {
            if (!terminal.active) {
                if (!notice.empty()) cout << notice << '\n';
                if (board.inCheck()) cout << "Check!\n";
                cout << (white ? "White" : "Black") << " > ";
            }
            string cmd = terminal.active ? interactiveMove(board, ascii, flip, last, legal, notice) : input();
            notice.clear();
            if (cmd == "quit" || cmd == "q") return 0;
            if (cmd == "moves") {
                for (Move m : legal) cout << uci::moveToUci(m) << ' ';
                cout << '\n';
                if (terminal.active) {
                    cout << "Press Enter to return";
                    int key;
                    while ((key=cin.get()) != '\n')
                        if (key==EOF || key==3 || key==4) return 0;
                }
                continue;
            }
            if (cmd == "undo") {
                const size_t steps = solo ? 2 : 1;
                if (history.size() < steps) { notice = "Nothing to undo."; continue; }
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
            if (it == legal.end()) { notice = "Illegal move. Type moves for options."; continue; }
            history.push_back(*it);
            board.makeMove(*it);
            break;
        }
    }
}