import QtQuick
import QtQuick.Controls

Button {
    id: control
    property bool primary: false
    implicitHeight: 43
    leftPadding: 13
    rightPadding: 13
    font.pixelSize: 13
    font.weight: Font.DemiBold
    contentItem: Text {
        text: control.text
        font: control.font
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        color: control.primary && control.enabled ? "#0e282c" : "#eef5fa"
        opacity: control.enabled ? 1 : 0.53
    }
    background: Rectangle {
        radius: 8
        color: !control.enabled ? "#273647" : control.primary
            ? (control.hovered ? "#a4f5dc" : "#83e6ce")
            : (control.hovered ? "#263e51" : "#1b2c3d")
        border.width: control.visualFocus ? 2 : 1
        border.color: control.visualFocus ? "#d1fbef" : control.primary && control.enabled ? "#83e6ce" : "#42596e"
    }
}
