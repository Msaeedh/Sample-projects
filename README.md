# Qt / C++ Desktop Samples

Desktop and build-workflow examples in Qt and C++. Start with ChatRoom for a TCP walkthrough, or the Telemetry Dashboard for a demo that needs no serial hardware.

| Project | What to look at |
| --- | --- |
| [ChatRoom](ChatRoom/) | Host or join a TCP chat from one app, with message bubbles, timestamps, and connection status. |
| [Mirror TCP](Mirror_TCP/) | Two Qt Quick apps send and display expression text over TCP without evaluating it. |
| [Qt Telemetry Dashboard](qt-telemetry-dashboard/) | Qt Widgets serial telemetry with a built-in simulator, live traces, CSV export, and a screenshot from the running app. |
| [Log Tally](cpp-release-workflow/) | C++17 CLI with CMake, CTest, versioned packages, and SHA-256 checksums. |

The telemetry dashboard and Log Tally are assistant-built portfolio demos. They contain no company code or data.

## Calculator and classic games

Four self-contained Qt Widgets projects. Open a project’s `CMakeLists.txt` in Qt Creator, select a desktop Qt 6 kit, and build and run it. Each project README has screenshots, controls, and test commands.

| Project | What to try |
| --- | --- |
| [Calculator](qt-calculator/) | Simple and Engineering modes, with keyboard input and clear error messages. |
| [Snake](qt-snake/) | Classic grid-based play with keyboard controls, scoring, pause, and restart. |
| [Tic-Tac-Toe](qt-tic-tac-toe/) | Local two-player play with clear turn, win, and draw states. |
| [Minesweeper](qt-minesweeper/) | First-click safety, flags, and automatic reveal of empty areas. |

These four demos were built with Jarvis and contain no company code or data.

## Networking demos

Both projects use Qt Quick for the interface and asynchronous Qt Network code for the connection. Start with the project README for screenshots and a walkthrough:

- [ChatRoom](ChatRoom/): run two instances, host from one, join from the other, and exchange messages.
- [Mirror TCP](Mirror_TCP/): run the server and client, then send an expression to the server display. It mirrors the text without evaluating it.

Each folder has its own `CMakeLists.txt` for Qt Creator and CTest checks. Open one at a time with a desktop Qt 6.4+ kit that includes Qt Quick, Qt Quick Controls, and Qt Network.

## License

[MIT](LICENSE)
