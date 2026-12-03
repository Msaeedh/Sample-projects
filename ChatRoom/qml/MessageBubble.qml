import QtQuick
import QtQuick.Layouts

Item {
    id: bubble
    required property string message
    required property bool outgoing
    required property string timestamp
    implicitHeight: column.implicitHeight
    ColumnLayout {
        id: column
        anchors.left: bubble.outgoing ? undefined : parent.left
        anchors.right: bubble.outgoing ? parent.right : undefined
        width: Math.min(parent.width * 0.78, Math.max(175, measure.implicitWidth + 32))
        spacing: 5
        Text {
            id: measure
            visible: false
            text: bubble.message
            textFormat: Text.PlainText
            font.pixelSize: 15
        }
        Text {
            Layout.alignment: bubble.outgoing ? Qt.AlignRight : Qt.AlignLeft
            text: (bubble.outgoing ? "You" : "Peer") + "   " + bubble.timestamp
            color: "#b1c2d0"
            font.pixelSize: 12
            font.weight: Font.Medium
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: messageBody.implicitHeight + 24
            radius: 12
            color: bubble.outgoing ? "#223d40" : "#1c2b43"
            border.color: bubble.outgoing ? "#3d716d" : "#344867"
            Text {
                id: messageBody
                anchors.fill: parent
                anchors.margins: 12
                text: bubble.message
                font.pixelSize: 15
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                color: "#f0f7fb"
            }
        }
    }
}
