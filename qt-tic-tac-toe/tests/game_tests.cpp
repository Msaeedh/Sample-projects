#include "game.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>

using namespace ttt;

void check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

int main() {
    Game g;
    check(g.current() == Mark::X, "X starts");
    check(!g.play(-1) && !g.play(9), "reject out-of-bounds moves");
    check(g.play(0) && !g.play(0), "reject occupied moves");
    check(g.current() == Mark::O && g.cells()[0] == Mark::X,
          "invalid move keeps turn and cell");
    for (int tile : {3, 1, 4, 2}) check(g.play(tile), "complete win");
    check(g.state() == State::XWon && g.winningTiles() == std::array<int, 3>{0, 1, 2},
          "detect winning row and publish its cells");
    check(!g.play(8), "reject moves after win");

    g.reset();
    check(g.state() == State::Playing && g.current() == Mark::X
          && std::all_of(g.cells().begin(), g.cells().end(),
                         [](Mark m) { return m == Mark::Empty; })
          && g.winningTiles() == std::array<int, 3>{-1, -1, -1}, "reset board");
    for (int tile : {0, 2, 1, 4, 3, 6}) check(g.play(tile), "complete O diagonal");
    check(g.state() == State::OWon && g.winningTiles() == std::array<int, 3>{2, 4, 6},
          "detect O diagonal");

    g.reset();
    for (int tile : {0, 1, 2, 4, 3, 5, 7, 6, 8}) check(g.play(tile), "complete draw");
    check(g.state() == State::Draw && !g.play(8), "detect and lock draw");

    g.reset();
    for (int tile : {0, 1, 2, 3, 4, 5, 7, 6, 8}) check(g.play(tile), "complete ninth-move win");
    check(g.state() == State::XWon, "line on last move is a win, not a draw");
}
