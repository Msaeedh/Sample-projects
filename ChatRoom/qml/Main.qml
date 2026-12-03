import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window
    width: 1040
    height: 680
    minimumWidth: 700
    minimumHeight: 540
    visible: true
    title: "ChatRoom"
    color: "#101824"

    readonly property bool connected: chatSession.state === "connected"
    readonly property bool sessionActive: connected || chatSession.state === "waiting"
                                           || chatSession.state === "connecting"
    readonly property color stateColor: connected ? "#83e6ce" : chatSession.state === "error"
        ? "#f8a6a6" : sessionActive ? "#eac781" : "#adbed0"
    readonly property string stateLabel: connected ? "Connected" : chatSession.state === "waiting"
        ? "Waiting for peer" : chatSession.state === "connecting" ? "Connecting" :
          chatSession.state === "error" ? "Connection error" : "Offline"

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.preferredWidth: window.width < 850 ? 224 : 270
            Layout.fillHeight: true
            color: "#182333"
            Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: "#314459" }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 22
                spacing: 13

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    Rectangle {
                        width: 36; height: 36; radius: 9
                        color: "#87e8d0"
                        Text { anchors.centerIn: parent; text: "CR"; color: "#0e282c"; font.bold: true; font.pixelSize: 14 }
                    }
                    Text { text: "ChatRoom"; color: "#f4f8fc"; font.pixelSize: 21; font.weight: Font.DemiBold }
                }
                Text {
                    Layout.fillWidth: true
                    Layout.topMargin: 13
                    text: "TCP SESSION"
                    color: "#aebfd1"
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                    font.letterSpacing: 1.2
                }
                Text { text: "Peer IPv4"; color: "#edf4fa"; font.pixelSize: 13 }
                TextField {
                    id: peerAddress
                    leftPadding: 12
                    Layout.fillWidth: true
                    implicitHeight: 43
                    text: "127.0.0.1"
                    maximumLength: 15
                    enabled: !window.sessionActive
                    color: "#f4f8fc"
                    selectByMouse: true
                    Accessible.name: "Peer IPv4 address"
                    background: Rectangle {
                        radius: 7; color: "#101824"
                        border.color: peerAddress.activeFocus ? "#83e6ce" : "#41566d"
                        border.width: peerAddress.activeFocus ? 2 : 1
                    }
                }
                Text { text: "Port"; color: "#edf4fa"; font.pixelSize: 13 }
                TextField {
                    id: port
                    objectName: "portInput"
                    leftPadding: 12
                    Layout.fillWidth: true
                    implicitHeight: 43
                    text: "9009"
                    maximumLength: 5
                    validator: IntValidator { bottom: 1; top: 65535 }
                    inputMethodHints: Qt.ImhDigitsOnly
                    enabled: !window.sessionActive
                    color: "#f4f8fc"
                    selectByMouse: true
                    Accessible.name: "TCP port"
                    background: Rectangle {
                        radius: 7; color: "#101824"
                        border.color: port.activeFocus ? "#83e6ce" : "#41566d"
                        border.width: port.activeFocus ? 2 : 1
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    ActionButton {
                        Layout.fillWidth: true
                        text: "Host"
                        primary: true
                        enabled: port.acceptableInput && !window.sessionActive
                        onClicked: chatSession.host(Number(port.text), lanHosting.checked)
                    }
                    ActionButton {
                        Layout.fillWidth: true
                        objectName: "joinButton"
                        text: "Join"
                        enabled: port.acceptableInput && peerAddress.text.trim().length > 0 && !window.sessionActive
                        onClicked: chatSession.join(Number(port.text), peerAddress.text)
                    }
                }
                ActionButton {
                    Layout.fillWidth: true
                    text: "Disconnect"
                    enabled: window.sessionActive
                    onClicked: chatSession.disconnectSession()
                }
                CheckBox {
                    id: lanHosting
                    text: "Allow LAN hosting"
                    enabled: !window.sessionActive
                    spacing: 8
                    indicator: Rectangle {
                        x: lanHosting.leftPadding
                        anchors.verticalCenter: parent.verticalCenter
                        width: 18; height: 18; radius: 4
                        border.color: lanHosting.activeFocus ? "#83e6ce" : "#567289"
                        color: lanHosting.checked ? "#83e6ce" : "#101824"
                        Text { anchors.centerIn: parent; text: lanHosting.checked ? "✓" : ""; color: "#0e282c"; font.bold: true }
                    }
                    contentItem: Text {
                        leftPadding: lanHosting.indicator.width + lanHosting.spacing
                        verticalAlignment: Text.AlignVCenter
                        text: lanHosting.text; color: "#edf4fa"; font.pixelSize: 13
                        opacity: lanHosting.enabled ? 1 : 0.6
                    }
                }
                Text {
                    Layout.fillWidth: true
                    Layout.topMargin: 6
                    wrapMode: Text.WordWrap
                    text: lanHosting.checked ? "LAN traffic is unencrypted. Use only a trusted network."
                                             : "Use the same port in both windows. Host in one and join in the other."
                    color: "#aebfd1"
                    font.pixelSize: 13
                    lineHeight: 1.18
                }
                Item { Layout.fillHeight: true }
                Text { text: "IPv4  /  TCP"; color: "#aebfd1"; font.pixelSize: 12 }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 28
            spacing: 18

            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 5
                    Text { text: "Conversation"; color: "#f4f8fc"; font.pixelSize: 29; font.weight: Font.DemiBold }
                    Text {
                        Layout.fillWidth: true
                        text: chatSession.detail
                        color: "#aebfd1"
                        wrapMode: Text.WordWrap
                        font.pixelSize: 14
                    }
                }
                Rectangle {
                    Layout.preferredWidth: indicator.implicitWidth + 24
                    Layout.preferredHeight: 32
                    radius: 16
                    color: "#1d2b39"
                    border.color: window.stateColor
                    RowLayout {
                        id: indicator
                        anchors.centerIn: parent
                        spacing: 6
                        Rectangle { width: 7; height: 7; radius: 4; color: window.stateColor }
                        Text { text: window.stateLabel; color: window.stateColor; font.pixelSize: 12; font.weight: Font.DemiBold }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 12
                border.color: "#304157"
                color: "#121d2b"

                ListView {
                    id: history
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 12
                    clip: true
                    model: chatSession.messages
                    onCountChanged: Qt.callLater(positionViewAtEnd)
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                    delegate: MessageBubble {
                        required property var modelData
                        width: history.width - 6
                        message: modelData.text
                        outgoing: modelData.outgoing
                        timestamp: modelData.time
                    }
                }

                ColumnLayout {
                    anchors.centerIn: parent
                    width: Math.min(parent.width - 48, 350)
                    visible: history.count === 0
                    spacing: 6
                    Text {
                        Layout.fillWidth: true
                        text: window.connected ? "Ready when you are" : "No messages yet"
                        horizontalAlignment: Text.AlignHCenter
                        color: "#e5eef5"
                        font.pixelSize: 20
                        font.weight: Font.DemiBold
                    }
                    Text {
                        Layout.fillWidth: true
                        text: window.connected ? "Send a message to start the conversation." : "Host or join a chat to start."
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        color: "#aebfd1"
                        font.pixelSize: 14
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                TextField {
                    id: composer
                    objectName: "messageInput"
                    leftPadding: 12
                    Layout.fillWidth: true
                    implicitHeight: 44
                    placeholderText: window.connected ? "Write a message" : "Connect to write a message"
                    enabled: window.connected
                    maximumLength: 1024
                    color: "#f4f8fc"
                    placeholderTextColor: "#aebfd1"
                    selectByMouse: true
                    Accessible.name: "Message"
                    onAccepted: send.clicked()
                    onTextEdited: feedback.text = ""
                    background: Rectangle {
                        radius: 8; color: "#172333"
                        border.width: composer.activeFocus ? 2 : 1
                        border.color: composer.activeFocus ? "#83e6ce" : "#41566d"
                    }
                }
                ActionButton {
                    id: send
                    objectName: "sendButton"
                    text: "Send"
                    primary: true
                    enabled: window.connected && composer.text.trim().length > 0
                    onClicked: {
                        if (chatSession.send(composer.text)) {
                            composer.clear()
                            feedback.text = ""
                            composer.forceActiveFocus()
                        } else if (composer.text.trim().length > 0) {
                            feedback.text = "Could not send this message. Try shorter plain text."
                        }
                    }
                }
            }
            Text {
                id: feedback
                visible: text.length > 0
                Layout.fillWidth: true
                color: "#f8a6a6"
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
        }
    }
}
