# ChatRoom

A Qt Quick desktop chat demo that lets two instances exchange messages over a local TCP connection. The interface shows connection state, separates sent and received messages, and keeps the last 200 messages in memory.

![ChatRoom showing a real two-way TCP demo](docs/ChatRoom.png)

## Build

Use a desktop kit with Qt **6.4+**, Qt Quick Controls, Qt Network, and a C++17 compiler. Open this folder's `CMakeLists.txt` in Qt Creator or run:

```sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

If CMake cannot locate Qt, select a Qt Creator kit or configure with your Qt kit directory in `CMAKE_PREFIX_PATH`. With a multi-configuration generator, add `--config Release` to the build and `-C Release` to CTest. Run the `ChatRoom` target from Qt Creator or launch the executable in your build output.

## Try it

1. Open two instances. Keep the port set to **9009** in both, or choose another unused port.
2. Select **Host** in the first window. Select **Join** in the second.
3. Wait for both windows to show **Connected**, then send a message from each.

Same-computer use is the default. To connect two computers on a **trusted LAN**, have the host select **Allow LAN hosting** before choosing **Host**. On the other computer, set **Peer IPv4** to the host's LAN address and use the same port. The host may need to allow the port in its local firewall. Traffic is plain, unauthenticated TCP; do not expose the port to the internet. This is a one-peer demo; older versions used a different wire format.

## Structure

- `src/chatsession.*`: asynchronous Qt sockets, connection state, UTF-8 newline framing, and bounded send buffers and message history.
- `qml/`: desktop layout, reusable controls, and message bubbles. Message strings render as plain text.
- `tests/session_test.cpp`: local TCP exchange, split and coalesced frames, limits and connection errors. CTest also launches an offscreen GUI smoke test.

The screenshot above came from the running app with a real loopback exchange. The development entry point `ChatRoom --capture path/to/image.png` reproduces the demonstration with two local sessions.
