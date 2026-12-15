# Terminal Chess

Run `make play` from this folder with a C++17 compiler. No network or extra packages required. Use `./chess --ascii` for letter pieces (uppercase White, lowercase Black). `make test` runs scripted games.

Choose 1 for a three-ply alpha-beta bot, then W or B. Choose 2 to share the keyboard. White moves first. Brackets mark the last move.

- In an SGR mouse terminal (such as iTerm2), use a window at least 44 columns by 22 rows. Click your piece, then a destination marked `< >`. Click the same piece to cancel or another to switch. Click promotions default to queen; type a move to underpromote. Use `./chess --no-mouse` for keyboard-only mode.
- Move with `e2e4` or `e2 e4`. Type `moves` to see legal choices.
- Castle with `O-O` or `O-O-O`. For en passant enter the pawn's destination as usual.
- Promote with `a7a8q` (queen), `r`, `b`, or `n` as the suffix. No suffix means queen.
- `undo` takes back one move in local play or a pair against the bot. `quit` exits.
- Draws for threefold repetition and the 50-move rule are automatic.

The rules library [chess.hpp](https://github.com/Disservin/chess-library/blob/e6ef6b7a54a38534864f4cdafe8354162cd3e23e/include/chess.hpp) includes its MIT license. The original checkers code is in `legacy/Checkers.cpp`; `Source.exe` is the old Windows game, not chess.
