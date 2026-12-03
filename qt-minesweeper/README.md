# Minesweeper

A compact Qt Widgets take on the classic logic game. Clear a 9×9 field with 10 mines. Your first reveal and its neighbors are always safe. Clearing an empty tile opens adjacent safe tiles; reveal every safe tile to win.

## Preview

<img src="docs/revealed-board.png" alt="Minesweeper showing an opened area, numbered clues, and covered tiles around the edges" width="390">

An empty area has opened up, leaving numbers that tell you how many mines touch each square. Right-click a covered tile to mark a suspected mine, or focus it and press **F**.

- **Reveal:** left-click a tile or focus it and press Space.
- **Flag or unflag:** right-click a tile or focus it and press F.
- **New round:** resets the field, timer, and flag counter.

## Build and run

Use CMake 3.16+, a C++17 compiler, and Qt 6.4+ with Widgets. Open this folder's `CMakeLists.txt` in Qt Creator and run `qt-minesweeper`, or build from a terminal:

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The test suite checks first-click protection, adjacency, flood reveal, flag behavior, win/loss, and reset. The desktop smoke test opens the real Qt window offscreen and exercises its controls. To test just the rules without Qt, configure with `-DBUILD_GUI=OFF`.

Assistant-built portfolio demo. No company code or data.
