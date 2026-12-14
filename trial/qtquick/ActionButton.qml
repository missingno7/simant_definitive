import QtQuick
import QtQuick.Controls.Basic

Button {
    id: button
    property color swatch: "transparent"
    property bool legend: false
    property string hint
    hoverEnabled: true
    focusPolicy: Qt.StrongFocus
    implicitHeight: 32
    implicitWidth: contentItem.implicitWidth + 24
    padding: 0
    onPressed: if (!activeFocus) forceActiveFocus(Qt.MouseFocusReason)
    Keys.onReturnPressed: click()
    Keys.onEnterPressed: click()
    background: Rectangle {
        radius: 4
        color: !button.enabled ? "#202b34" : button.down ? "#41635f"
             : button.hovered ? "#354855" : button.flat ? "transparent" : "#283842"
        border.width: button.visualFocus ? 2 : 1
        border.color: button.visualFocus ? "#ffda85" : button.flat ? "transparent"
                    : button.enabled ? "#49626f" : "#303f4b"
        Rectangle {
            visible: button.legend
            anchors.left: parent.left
            anchors.leftMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            width: 12
            height: 12
            radius: 3
            color: button.checked ? button.swatch : "transparent"
            border.color: button.checked ? button.swatch : "#657885"
        }
    }
    contentItem: Caption {
        text: button.text
        font.pixelSize: button.legend ? 13 : 14
        font.bold: !button.flat || button.checked
        color: !button.enabled ? "#8998a4" : button.legend && !button.checked ? "#b3c1cd" : "#eef6f7"
        horizontalAlignment: button.legend ? Text.AlignLeft : Text.AlignHCenter
        leftPadding: button.legend ? 28 : 0
    }
    HoverHandler { id: hover; enabled: true }
    ToolTip {
        id: tip
        visible: button.hint.length > 0 && (hover.hovered || button.hovered)
        delay: 320
        text: button.hint
        padding: 8
        contentItem: Caption { text: tip.text; color: "#15222b" }
        background: Rectangle { radius: 4; color: "#f1f5ef" }
    }
}
