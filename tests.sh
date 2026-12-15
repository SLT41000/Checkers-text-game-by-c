#!/bin/sh
set -eu
out=$(printf '2\ne2e5\nf2f3\ne7e5\ng2g4\nd8h4\nquit\n' | ./chess --ascii)
for text in 'a   b   c' 'Illegal move' 'Checkmate! Black wins'; do
  printf '%s\n' "$out" | grep -Fq "$text" || { echo "Missing: $text"; exit 1; }
done
echo 'Two-player checkmate OK'
for side in w b; do
  out=$(printf '1\n%s\ne2e4\nundo\nquit\n' "$side" | ./chess)
  printf '%s\n' "$out" | grep -Eq 'Bot plays: [a-h][1-8][a-h][1-8]' || { echo 'No bot move'; exit 1; }
done
echo 'Bot plays both colors OK'

check_game() {
  out=$(printf '2\n%b\nquit\n' "$1" | ./chess --ascii)
  case "$out" in *'Illegal move'*) echo "Unexpected rejection: $1"; exit 1;; esac
  printf '%s\n' "$out" | grep -Fq "$2" || { echo "Missing: $2"; exit 1; }
  echo "$2 OK"
}
check_game 'e2 e4\ne7e5\ng1f3\nb8c6\nf1e2\ng8f6\nO-O' 'Last move: e1g1'
check_game 'e2e4\na7a6\ne4e5\nd7d5\ne5d6' 'Last move: e5d6'
check_game 'a2a4\nh7h5\na4a5\nh5h4\na5a6\nh4h3\na6b7\nh3g2\nb7a8n' 'Last move: b7a8n'
check_game 'g1f3\ng8f6\nf3g1\nf6g8\ng1f3\ng8f6\nf3g1\nf6g8' 'Draw: threefold repetition'
check_game 'e2e4\nundo\nd2d4' 'Last move: d2d4'
