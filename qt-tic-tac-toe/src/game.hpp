#pragma once

#include <array>
#include <cstddef>

namespace ttt {

enum class Mark { Empty, X, O };
enum class State { Playing, XWon, OWon, Draw };

class Game {
public:
    bool play(int tile);
    void reset();
    Mark current() const { return current_; }
    State state() const { return state_; }
    const std::array<Mark, 9>& cells() const { return cells_; }
    const std::array<int, 3>& winningTiles() const { return winningTiles_; }

private:
    std::array<Mark, 9> cells_{};
    std::array<int, 3> winningTiles_{{-1, -1, -1}};
    Mark current_ = Mark::X;
    State state_ = State::Playing;
    int moves_ = 0;
};

} // namespace ttt
