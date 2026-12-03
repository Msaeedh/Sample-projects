#ifndef SNAKE_GAME_HPP
#define SNAKE_GAME_HPP

#include <cstdint>
#include <deque>
#include <optional>
#include <random>

namespace snake {

struct Cell {
    int x;
    int y;
    friend bool operator==(Cell a, Cell b) { return a.x == b.x && a.y == b.y; }
    friend bool operator!=(Cell a, Cell b) { return !(a == b); }
};

enum class Direction { Up, Down, Left, Right };
enum class State { Ready, Running, Paused, Lost, Won };

class Game {
public:
    static constexpr int columns = 22;
    static constexpr int rows = 16;

    explicit Game(std::uint32_t seed = std::random_device{}());
    void reset();
    void togglePause();
    void turn(Direction direction);
    void step();

    State state() const { return state_; }
    const std::deque<Cell>& body() const { return body_; }
    std::optional<Cell> food() const { return food_; }
    int score() const { return score_; }

private:
    void placeFood();
    std::mt19937 rng_;
    std::deque<Cell> body_;
    std::optional<Cell> food_;
    Direction direction_{};
    std::optional<Direction> queued_;
    State state_{};
    int score_{};
};

}  // namespace snake
#endif
