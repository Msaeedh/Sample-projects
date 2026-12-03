# Mirror TCP

Two small Qt Quick applications that demonstrate how a C++ client sends UTF-8 text over TCP and a server displays it. The sample expression `(48 + 12) / 5` is transmitted as text; the server does not evaluate it.

## Screenshots

| Client | Server |
| --- | --- |
| ![Connected client submits a sample expression](assets/mirror-client.png) | ![Connected server displays the same expression as text](assets/mirror-server.png) |

## Build and run

Requires CMake 3.20+, a C++17 compiler, and Qt 6.4+ with Qt Quick, Qt Quick Controls, and Qt Network. From this directory:

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Open this folder's `CMakeLists.txt` in Qt Creator to use an existing kit. If CMake cannot locate Qt, use the Qt installation's `qt-cmake` in the configure step or set `CMAKE_PREFIX_PATH` to the Qt installation for your compiler. Each `practice_tcp_*` folder can also be opened as an independent CMake project.

1. Run `mirror-tcp-server` from `build/practice_tcp_server` and click **Listen**.
2. Run `mirror-tcp-client` from `build/practice_tcp_client` and click **Connect**. Use the same port on both sides; the default is 9009.
3. Enter a message and click **Send** (or press Enter). The server shows the latest received message. Visual Studio typically puts executables in each subdirectory's `Release` folder.

## Transport

The shared C++ transport uses Qt's asynchronous socket signals. The server binds to `127.0.0.1` and accepts one client at a time. Each frame has a four-byte unsigned big-endian payload length and 1–4,096 UTF-8 bytes. The receiver handles partial and combined frames and disconnects peers that send malformed data. The client limits queued outbound data. Both sides must use this version: the length-prefixed protocol is incompatible with the earlier raw-text implementation. This is a local teaching demo, not a remote service.

The transport test uses loopback sockets to verify delivery, UTF-8 text, split and combined frames, payload limits, one-client behavior, malformed frames, and reconnecting.
