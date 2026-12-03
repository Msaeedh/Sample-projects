import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window
    objectName: "mainWindow"
    width: 800
    height: 490
    minimumWidth: 470
    minimumHeight: 450
    visible: true
    title: endpoint.serverMode ? "Mirror TCP · Server" : "Mirror TCP · Client"
    color: "#10171d"

    readonly property color ink: "#edf5f5"
    readonly property color subdued: "#aebfc6"
    readonly property color deep: "#0f171d"
    readonly property color panel: "#18232b"
    readonly property color edge: "#364751"
    readonly property color mint: "#8ce6cb"

    palette.text: window.ink
    palette.buttonText: window.ink
    palette.highlight: window.mint
    palette.highlightedText: window.deep

    component ActionButton: Button {
        id: action
        property bool emphasized: false
        implicitHeight: 42
        implicitWidth: Math.max(105, implicitContentWidth + 34)
        leftPadding: 16
        rightPadding: 16
        contentItem: Text {
            text: action.text
            color: !action.enabled ? "#aebfc6" : action.emphasized ? window.deep : window.ink
            font.pixelSize: 14
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: 8
            color: !action.enabled ? "#243139"
                                   : action.emphasized ? (action.down ? "#70cbb2" : action.hovered ? "#a2f5df" : window.mint)
                                                       : (action.down || action.hovered ? "#243742" : window.deep)
            border.width: action.visualFocus ? 2 : 1
            border.color: action.visualFocus ? (action.emphasized ? "#36544c" : window.mint)
                                             : action.emphasized && action.enabled ? "transparent" : window.edge
        }
    }

    component Input: TextField {
        id: input
        implicitHeight: 42
        color: window.ink
        placeholderTextColor: window.subdued
        selectionColor: window.mint
        selectedTextColor: window.deep
        padding: 11
        font.pixelSize: 16
        background: Rectangle {
            color: window.deep
            radius: 8
            border.color: input.activeFocus ? window.mint : window.edge
            border.width: input.activeFocus ? 2 : 1
        }
    }

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            width: parent.width
            spacing: 0

            Item {
                Layout.fillWidth: true
                implicitHeight: 22
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 30
                Layout.rightMargin: 30
                spacing: 16

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Rectangle {
                        implicitWidth: 34
                        implicitHeight: 34
                        radius: 8
                        color: "#244c48"
                        Text {
                            anchors.centerIn: parent
                            text: "⇄"
                            color: window.mint
                            font.pixelSize: 21
                        }
                    }
                    Label {
                        text: "MIRROR TCP"
                        font.pixelSize: 13
                        font.letterSpacing: 1.3
                        font.weight: Font.DemiBold
                        color: window.subdued
                    }
                    Item { Layout.fillWidth: true }
                    Rectangle {
                        implicitHeight: 29
                        implicitWidth: statusRow.implicitWidth + 24
                        radius: 14
                        color: endpoint.connected ? "#244c48" : window.panel
                        border.color: endpoint.connected ? "#3d7768" : window.edge
                        RowLayout {
                            id: statusRow
                            anchors.centerIn: parent
                            spacing: 7
                            Rectangle {
                                implicitWidth: 7
                                implicitHeight: 7
                                radius: 4
                                color: endpoint.connected ? window.mint : endpoint.active ? "#e4c487" : "#8a9ca5"
                            }
                            Label {
                                objectName: "connectionStatus"
                                text: endpoint.status
                                color: endpoint.connected ? window.mint : window.ink
                                font.pixelSize: 13
                            }
                        }
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 3
                    Label {
                        text: endpoint.serverMode ? "Server" : "Client"
                        font.pixelSize: 40
                        font.weight: Font.DemiBold
                        color: window.ink
                    }
                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: endpoint.serverMode ? "Receive text from a local client." : "Send text to the local server."
                        font.pixelSize: 15
                        color: window.subdued
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: connectionLayout.implicitHeight + 32
                    radius: 12
                    color: window.panel
                    border.color: window.edge
                    ColumnLayout {
                        id: connectionLayout
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 7
                        Label {
                            text: "LOOPBACK CONNECTION"
                            color: window.subdued
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            font.letterSpacing: 1
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            Label {
                                text: "127.0.0.1 :"
                                color: window.ink
                                font.pixelSize: 15
                                font.family: "monospace"
                            }
                            Input {
                                id: port
                                objectName: "portField"
                                Accessible.name: "Port"
                                Layout.preferredWidth: 85
                                text: "9009"
                                maximumLength: 5
                                enabled: !endpoint.active
                                inputMethodHints: Qt.ImhDigitsOnly
                                validator: IntValidator { bottom: 1; top: 65535 }
                                onAccepted: if (connectionAction.enabled) connectionAction.clicked()
                            }
                            Item { Layout.fillWidth: true }
                            ActionButton {
                                id: connectionAction
                                objectName: "connectionAction"
                                emphasized: !endpoint.active
                                enabled: endpoint.active || port.acceptableInput
                                text: endpoint.active ? (endpoint.serverMode ? "Stop" : "Disconnect")
                                                      : (endpoint.serverMode ? "Listen" : "Connect")
                                onClicked: {
                                    if (endpoint.active)
                                        endpoint.stop()
                                    else
                                        endpoint.start(Number(port.text))
                                }
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: endpoint.error
                            color: "#ffc4bc"
                            wrapMode: Text.WordWrap
                            font.pixelSize: 14
                            visible: text.length > 0
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: messageLayout.implicitHeight + 32
                    radius: 12
                    color: window.panel
                    border.color: window.edge

                    ColumnLayout {
                        id: messageLayout
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 7
                        Label {
                            text: endpoint.serverMode ? "LATEST MESSAGE" : "MESSAGE"
                            color: window.subdued
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            font.letterSpacing: 1
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            Input {
                                id: expression
                                objectName: "messageField"
                                Accessible.name: "Message"
                                Layout.fillWidth: true
                                visible: !endpoint.serverMode
                                placeholderText: "e.g. (48 + 12) / 5"
                                maximumLength: 4096
                                onAccepted: if (sendAction.enabled) sendAction.clicked()
                            }
                            ActionButton {
                                id: sendAction
                                objectName: "sendAction"
                                text: "Send"
                                emphasized: true
                                visible: !endpoint.serverMode
                                enabled: visible && endpoint.connected && expression.text.length > 0
                                onClicked: endpoint.send(expression.text)
                            }
                            ScrollView {
                                Layout.fillWidth: true
                                implicitHeight: 74
                                visible: endpoint.serverMode
                                background: Rectangle {
                                    color: window.deep
                                    radius: 8
                                    border.color: window.edge
                                }
                                TextArea {
                                    objectName: "messageOutput"
                                    Accessible.name: "Latest received message"
                                    textFormat: TextEdit.PlainText
                                    text: endpoint.serverMode ? endpoint.message : ""
                                    placeholderText: "No message received yet."
                                    placeholderTextColor: window.subdued
                                    color: window.ink
                                    font.pixelSize: 17
                                    font.family: "monospace"
                                    padding: 10
                                    wrapMode: TextArea.WrapAnywhere
                                    readOnly: true
                                    selectByMouse: true
                                }
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                            textFormat: Text.PlainText
                            text: !endpoint.serverMode && endpoint.message.length > 0
                                  ? "Last submitted: " + endpoint.message : "Expressions are mirrored as text, not evaluated."
                            font.pixelSize: 13
                            color: window.subdued
                        }
                    }
                }

                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: "Qt Quick / C++     ·     4-byte length prefix + UTF-8     ·     Local connections only"
                    color: window.subdued
                    font.pixelSize: 12
                    bottomPadding: 20
                }
            }
        }
    }
}
