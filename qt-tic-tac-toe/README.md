# Tic-Tac-Toe

A local two-player Qt Widgets game with highlighted winning cells, a session scoreboard, and keyboard-accessible controls. X starts each round. The scoreboard keeps wins and draws until you select **Clear scores** or close the app.

## Preview

<img src="docs/winning-round.png" alt="Tic-Tac-Toe highlights three X marks across the top row and shows one X win" width="350">

X has just won across the top row. The three winning squares are highlighted and the session scoreboard records the win. Select **New round** to play again without clearing the scores.

## Run

Open `CMakeLists.txt` in Qt Creator with a desktop Qt 6.4+ kit, then build and run **qt-tic-tac-toe**. Or build from a command prompt with CMake 3.20+ and a C++17 compiler:

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

If CMake can't find Qt, provide your kit directory using `-DCMAKE_PREFIX_PATH=<qt-kit>`. Use `-DBUILD_DESKTOP_APP=OFF` for the rules-only build and tests without Qt.

Select a square using the mouse or press **Tab** to move focus and **Space** to play. Select **New round** to restart the board without losing the scoreboard.

The project includes separate rules and UI tests. It is an assistant-built portfolio demo for Saeed Nazerian and contains no company code or data.
