# ChatRoom

A small Qt Quick desktop app that can host or join a TCP chat. The same executable runs on both sides, and each window shows connection status and timestamped messages.

## Preview

| Client | Host |
| --- | --- |
| <img src="docs/chatroom-client.png" alt="Connected client sending a message and receiving a reply from the host" width="270"> | <img src="docs/chatroom-host.png" alt="Connected host receiving the client's message and sending a reply" width="270"> |

Two running instances exchanged messages on localhost. A reply is a quick way to check that the connection works in both directions.

## Try it locally

1. Open `CMakeLists.txt` in Qt Creator with a desktop Qt 6.4+ kit that includes **Qt Quick** and **Qt Network**. Build and run `appChatRoom`.
2. Run two instances and give them different display names. In the first window, open **Settings** and enable **this device is the server**.
3. Click **Start server** in the host window, then promptly click **Connect** in the other window. Use `127.0.0.1:9009` for a test on the same machine.
4. Type a short message and click **Send**. Reply from the other window and check both histories.

If CMake reports a missing `Qt6::Network` target, verify that the kit includes Qt Network and add `Network` alongside `Quick` in the `find_package` components.

This is a local networking demo. Use it on a trusted machine or network.
