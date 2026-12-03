# Mirror TCP

Two small Qt Quick apps demonstrate how text sent by a TCP client appears on a separate server display. The client sends an expression as text; the server echoes it in the UI without evaluating it.

## Preview

| Client: send an expression | Server: see the received text |
| --- | --- |
| <img src="docs/mirror-tcp-client.png" alt="Client with the expression (48 + 12) / 5 ready to send" width="310"> | <img src="docs/mirror-tcp-server.png" alt="Server displaying the same expression received from the TCP client" width="310"> |

In this run, the client sent `(48 + 12) / 5` over localhost. The server displays the same expression rather than the result `12`.

## Try it locally

1. Open [the server](practice_tcp_server/) and [the client](practice_tcp_client/) as separate CMake projects in Qt Creator. Use a desktop Qt 6.4+ kit with **Qt Quick** and **Qt Network**.
2. Run the server first. It starts listening on port `9009` when it launches; you do not need to click **Connect** on that side.
3. Run the client, click **Connect**, enter an expression, and click **Send**. The server window should show the text.

Close ChatRoom first if its host is already using port `9009`. If CMake cannot resolve `Qt6::Network`, verify the kit and add `Network` to the `find_package` components alongside `Quick`. Use the demo on a trusted machine or network.
