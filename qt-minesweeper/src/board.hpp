#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <queue>
#include <random>
#include <vector>

class Board {
public:
    static constexpr int side = 9;
    static constexpr int total = side * side;
    static constexpr int mineCount = 10;
    enum class State { Ready, Playing, Won, Lost };
    struct Cell { bool mine{}; bool revealed{}; bool flagged{}; int neighbors{}; };

    explicit Board(unsigned seed = std::random_device{}()) : random_(seed) {}

    void reset() {
        cells_ = {};
        state_ = State::Ready;
        flags_ = 0;
        revealed_ = 0;
        hit_ = -1;
    }

    bool reveal(int index) {
        if (!valid(index) || finished() || cells_[index].flagged || cells_[index].revealed)
            return false;
        // Delay mine placement until the first valid reveal; its neighbors are safe too.
        if (state_ == State::Ready) {
            populate(index);
            state_ = State::Playing;
        }
        if (cells_[index].mine) {
            hit_ = index;
            state_ = State::Lost;
            return true;
        }

        // Only zero-count cells propagate the flood. Numbered cells form its boundary.
        std::queue<int> pending;
        const auto open = [&](int pos) {
            auto& cell = cells_[pos];
            if (cell.revealed || cell.flagged || cell.mine) return;
            cell.revealed = true;
            ++revealed_;
            if (cell.neighbors == 0) pending.push(pos);
        };
        open(index);
        while (!pending.empty()) {
            visitNeighbors(pending.front(), open);
            pending.pop();
        }
        if (revealed_ == total - mineCount) state_ = State::Won;
        return true;
    }

    bool toggleFlag(int index) {
        if (!valid(index) || finished() || cells_[index].revealed) return false;
        auto& cell = cells_[index];
        if (!cell.flagged && flags_ == mineCount) return false;
        flags_ += cell.flagged ? -1 : 1;
        cell.flagged = !cell.flagged;
        return true;
    }

    const Cell& cell(int index) const { return cells_.at(static_cast<std::size_t>(index)); }
    State state() const { return state_; }
    int flags() const { return flags_; }
    int revealed() const { return revealed_; }
    int hit() const { return hit_; }
    bool finished() const { return state_ == State::Won || state_ == State::Lost; }

private:
    static bool valid(int i) { return i >= 0 && i < total; }

    template<class Visitor>
    static void visitNeighbors(int index, Visitor&& visitor) {
        const int row = index / side, col = index % side;
        for (int r = std::max(0, row - 1); r <= std::min(side - 1, row + 1); ++r)
            for (int c = std::max(0, col - 1); c <= std::min(side - 1, col + 1); ++c)
                if (r != row || c != col) visitor(r * side + c);
    }

    void populate(int safe) {
        std::array<bool, total> excluded{};
        excluded[safe] = true;
        visitNeighbors(safe, [&](int i) { excluded[i] = true; });
        std::vector<int> positions;
        for (int i = 0; i < total; ++i)
            if (!excluded[i]) positions.push_back(i);
        std::shuffle(positions.begin(), positions.end(), random_);
        for (int i = 0; i < mineCount; ++i) cells_[positions[i]].mine = true;
        for (int i = 0; i < total; ++i)
            visitNeighbors(i, [&](int j) { if (cells_[j].mine) ++cells_[i].neighbors; });
    }

    std::array<Cell, total> cells_{};
    State state_{State::Ready};
    int flags_{};
    int revealed_{};
    int hit_{-1};
    std::mt19937 random_;
};
