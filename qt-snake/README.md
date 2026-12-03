# Snake | Qt Widgets

A compact desktop Snake game built with C++17 and Qt 6 Widgets. Steer through an open grid, collect food to grow and pick up speed, and avoid the walls and the snake's body. The game tracks your score and best run for the current session.

| Input | Action |
| --- | --- |
| Arrow keys or W / A / S / D | Steer |
| Space or Start / Pause button | Start, pause, or resume |
| R or Restart button | Start a new run |

## Build and run

Open `CMakeLists.txt` in Qt Creator with a **Qt 6.4+ desktop kit** and run the `qt-snake` target. You can also build from the terminal:

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

With a single-config generator, launch `./build/qt-snake`; with Visual Studio, launch `build\Release\qt-snake.exe`.

The CTest suite checks movement, turns, pause, food, and collisions, plus an offscreen smoke test through the desktop app. Set `-DBUILD_GUI=OFF` to build and test just the game rules without Qt.

This is an assistant-built portfolio demo for Saeed Nazerian. It contains no company code or data.
