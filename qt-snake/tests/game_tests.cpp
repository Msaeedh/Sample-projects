#include "game.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>

using snake::Cell;
using snake::Direction;
using snake::Game;
using snake::State;

void check(bool value, const char* message) {
    if (!value) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

void validFood(const Game& game) {
    check(game.food().has_value(), "Expected an available food square");
    const auto cell = *game.food();
    check(cell.x >= 0 && cell.x < Game::columns && cell.y >= 0 && cell.y < Game::rows,
          "Food must spawn inside the board");
    check(std::find(game.body().begin(), game.body().end(), cell) == game.body().end(),
          "Food must not overlap the snake");
}

int main() {
    Game game(42);
    const auto start = game.body().front();
    validFood(game);
    game.step();
    check(game.body().front() == start && game.state() == State::Ready, "Ready board moved");
    game.turn(Direction::Left);
    check(game.state() == State::Ready, "Reverse direction accepted");
    game.turn(Direction::Up);
    game.turn(Direction::Left);
    game.step();
    check(game.body().front() == Cell{start.x, start.y - 1}, "Second turn in one tick accepted");

    game.togglePause();
    const auto paused = game.body().front();
    game.step();
    check(game.body().front() == paused && game.state() == State::Paused, "Paused board moved");
    game.togglePause();
    for (int i = 0; i < Game::rows; ++i)
        game.step();
    check(game.state() == State::Lost, "Crossing the wall did not end the run");
    game.reset();
    check(game.state() == State::Ready && game.score() == 0 && game.body().size() == 3,
          "Reset did not restore the board");

    bool reachedFood = false;
    for (unsigned seed = 0; seed < 10000; ++seed) {
        Game candidate(seed);
        if (candidate.food() != Cell{start.x + 1, start.y})
            continue;
        candidate.togglePause();
        candidate.step();
        check(candidate.score() == 1 && candidate.body().size() == 4, "Food did not grow snake");
        validFood(candidate);
        reachedFood = true;
        break;
    }
    check(reachedFood, "No deterministic adjacent food seed found");
}
