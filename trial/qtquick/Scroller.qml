import QtQuick
import QtQuick.Controls.Basic

ScrollView {
    id: pane
    clip: true
    contentWidth: availableWidth
    focusPolicy: Qt.NoFocus
    function reveal(control) {
        let top = control.mapToItem(contentItem.contentItem, 0, 0).y
        let bottom = top + control.height
        if (top < contentItem.contentY)
            contentItem.contentY = top
        else if (bottom > contentItem.contentY + height)
            contentItem.contentY = bottom - height
    }
    contentItem: Flickable {
        contentWidth: pane.contentWidth
        contentHeight: pane.contentHeight
        boundsBehavior: Flickable.StopAtBounds
        activeFocusOnTab: false
    }
    ScrollBar.vertical: ScrollBar {
        parent: pane
        x: pane.width - width
        height: pane.availableHeight
        stepSize: 0.125
        policy: pane.contentHeight > pane.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
        width: 8
        padding: 2
        contentItem: Rectangle {
            implicitWidth: 4
            radius: 2
            color: parent.pressed ? "#a3d8d1" : "#5c7280"
        }
    }
    background: Rectangle {
        color: "transparent"
        border.width: pane.visualFocus ? 2 : 0
        border.color: "#ffda85"
    }
}
