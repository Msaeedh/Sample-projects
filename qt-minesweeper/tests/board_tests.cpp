#include "board.hpp"

#include <cstdlib>
#include <iostream>

#define CHECK(condition) do { if (!(condition)) {     std::cerr << "Failed at line " << __LINE__ << ": " #condition << '\n'; return 1; } } while (false)

int main() {
    Board board(11);
    CHECK(board.state() == Board::State::Ready);
    CHECK(!board.reveal(-1) && !board.toggleFlag(Board::total));
    CHECK(board.toggleFlag(40));
    CHECK(!board.reveal(40) && board.state() == Board::State::Ready);
    CHECK(board.flags() == 1 && board.toggleFlag(40));
    CHECK(board.reveal(40));
    CHECK(board.state() == Board::State::Playing);
    CHECK(board.revealed() >= 9 && board.cell(40).neighbors == 0);
    for (const int i : {30, 31, 32, 39, 40, 41, 48, 49, 50}) CHECK(!board.cell(i).mine);
    int mine = -1, mines = 0;
    for (int i = 0; i < Board::total; ++i) {
        if (board.cell(i).mine) { mine = i; ++mines; }
        int expected = 0;
        for (int j = 0; j < Board::total; ++j)
            if (i != j && std::abs(i / Board::side - j / Board::side) <= 1 &&
                std::abs(i % Board::side - j % Board::side) <= 1 && board.cell(j).mine)
                ++expected;
        CHECK(board.cell(i).neighbors == expected);
    }
    CHECK(mines == Board::mineCount);
    CHECK(!board.toggleFlag(40) && !board.reveal(40));
    CHECK(board.toggleFlag(mine) && !board.reveal(mine) && board.toggleFlag(mine));
    CHECK(board.reveal(mine) && board.state() == Board::State::Lost && board.hit() == mine);
    CHECK(!board.reveal(0) && !board.toggleFlag(0));

    board.reset();
    CHECK(board.revealed() == 0 && board.state() == Board::State::Ready && board.hit() == -1);
    for (int i = 0; i < Board::mineCount; ++i) CHECK(board.toggleFlag(i));
    CHECK(!board.toggleFlag(Board::mineCount));
    for (int i = 0; i < Board::mineCount; ++i) CHECK(board.toggleFlag(i));
    CHECK(board.flags() == 0);
    CHECK(board.reveal(0) && !board.cell(0).mine);
    for (int i = 0; i < Board::total; ++i)
        if (!board.cell(i).mine && !board.cell(i).revealed) CHECK(board.reveal(i));
    CHECK(board.state() == Board::State::Won);
    CHECK(board.revealed() == Board::total - Board::mineCount);
}
