#include "game.hpp"

namespace ttt {

bool Game::play(int tile) {
    if (tile < 0 || tile >= 9 || state_ != State::Playing)
        return false;
    auto& cell = cells_[static_cast<std::size_t>(tile)];
    if (cell != Mark::Empty)
        return false;
    cell = current_;
    ++moves_;

    constexpr std::array<std::array<int, 3>, 8> lines{{
        {{0, 1, 2}}, {{3, 4, 5}}, {{6, 7, 8}},
        {{0, 3, 6}}, {{1, 4, 7}}, {{2, 5, 8}},
        {{0, 4, 8}}, {{2, 4, 6}}
    }};
    for (const auto& line : lines) {
        if (cells_[line[0]] == current_ && cells_[line[1]] == current_
            && cells_[line[2]] == current_) {
            winningTiles_ = line;
            state_ = current_ == Mark::X ? State::XWon : State::OWon;
            return true;
        }
    }
    if (moves_ == 9) {
        state_ = State::Draw;
    } else {
        current_ = current_ == Mark::X ? Mark::O : Mark::X;
    }
    return true;
}

void Game::reset() {
    *this = Game{};
}

} // namespace ttt
