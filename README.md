# Qt / C++ Desktop Samples

Desktop and build-workflow examples in Qt and C++. Start with ChatRoom for a TCP walkthrough, or the Telemetry Dashboard for a demo that needs no serial hardware.

| Project | What to look at |
| --- | --- |
| [ChatRoom](ChatRoom/) | One Qt Quick app can host or join a TCP connection. The C++ backend uses `QTcpServer` and `QTcpSocket`; the UI shows connection status and timestamped messages. |
| [Mirror TCP](Mirror_TCP/) | A client sends expression text over TCP to a separate server display. See the [client](Mirror_TCP/practice_tcp_client/) and [server](Mirror_TCP/practice_tcp_server/). |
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

## [Build and try ChatRoom](ChatRoom/)

1. Open `ChatRoom/CMakeLists.txt` in Qt Creator with a desktop Qt 6.4+ kit that includes Qt Quick and Qt Network. Build the `appChatRoom` target.
2. Launch two instances with different display names. In the first, open Settings and enable **this device is the server**. Click **Start server**, then promptly click **Connect** in the other window (host `127.0.0.1`, port `9009`).
3. Send a message from each window and check that the other window receives it.

The projects link `Qt6::Network`. If a clean CMake configure reports that `Qt6::Network` is missing, make sure Qt Network is installed in the selected kit and add `Network` alongside `Quick` in that project's `find_package` components.

## [Try Mirror TCP](Mirror_TCP/)

Open each subproject's `CMakeLists.txt` separately in Qt Creator. Start `apppractice_tcp_server` first, then `apppractice_tcp_client`; click **Connect** in the client to connect to `127.0.0.1:9009`. Enter an expression in the client, click **Send**, and watch the server display the same text without evaluating it. Close ChatRoom first if its host is already using that port.

These are local development demos. Try them on a trusted machine or network.

## License

[MIT](LICENSE)
