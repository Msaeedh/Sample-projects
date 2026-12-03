#include "game.hpp"

#include <algorithm>
#include <iterator>
#include <vector>

namespace snake {
namespace {

Cell delta(Direction direction) {
    switch (direction) {
    case Direction::Up: return {0, -1};
    case Direction::Down: return {0, 1};
    case Direction::Left: return {-1, 0};
    case Direction::Right: return {1, 0};
    }
    return {0, 0};
}

}  // namespace

Game::Game(std::uint32_t seed) : rng_(seed) { reset(); }

void Game::reset() {
    body_ = {{columns / 2, rows / 2}, {columns / 2 - 1, rows / 2},
             {columns / 2 - 2, rows / 2}};
    direction_ = Direction::Right;
    queued_.reset();
    state_ = State::Ready;
    score_ = 0;
    placeFood();
}

void Game::togglePause() {
    if (state_ == State::Running)
        state_ = State::Paused;
    else if (state_ == State::Ready || state_ == State::Paused)
        state_ = State::Running;
}

void Game::turn(Direction direction) {
    if ((state_ != State::Ready && state_ != State::Running) || queued_)
        return;
    const auto now = delta(direction_);
    const auto next = delta(direction);
    if (next.x == -now.x && next.y == -now.y)
        return;

    state_ = State::Running;
    if (direction != direction_)
        queued_ = direction;
}

void Game::step() {
    if (state_ != State::Running)
        return;
    if (queued_) {
        direction_ = *queued_;
        queued_.reset();
    }

    const Cell d = delta(direction_);
    const Cell next{body_.front().x + d.x, body_.front().y + d.y};
    const bool grow = food_ && next == *food_;
    // On a normal move the old tail leaves its square on this same tick.
    const auto occupiedEnd = grow ? body_.end() : std::prev(body_.end());
    if (next.x < 0 || next.x >= columns || next.y < 0 || next.y >= rows ||
        std::find(body_.begin(), occupiedEnd, next) != occupiedEnd) {
        state_ = State::Lost;
        return;
    }

    body_.push_front(next);
    if (grow) {
        ++score_;
        placeFood();
    } else {
        body_.pop_back();
    }
}

void Game::placeFood() {
    std::vector<Cell> empty;
    for (int y = 0; y < rows; ++y)
        for (int x = 0; x < columns; ++x)
            if (const Cell cell{x, y}; std::find(body_.begin(), body_.end(), cell) == body_.end())
                empty.push_back(cell);

    if (empty.empty()) {
        food_.reset();
        state_ = State::Won;
        return;
    }
    std::uniform_int_distribution<std::size_t> index(0, empty.size() - 1);
    food_ = empty[index(rng_)];
}

}  // namespace snake
