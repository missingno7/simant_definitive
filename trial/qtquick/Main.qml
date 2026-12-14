import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import Trial

SplitView {
    id: screen
    handle: Rectangle {
        objectName: "edge"
        implicitWidth: 8
        color: SplitHandle.pressed ? "#69ddc6" : SplitHandle.hovered ? "#48616a" : "#111920"
        activeFocusOnTab: true
        border.width: activeFocus ? 2 : 0
        border.color: "#ffda85"
        Keys.onLeftPressed: inspector.SplitView.preferredWidth = inspector.width + 16
        Keys.onRightPressed: inspector.SplitView.preferredWidth = inspector.width - 16
        Rectangle {
            anchors.centerIn: parent
            width: 2
            height: 40
            radius: 1
            color: "#778b95"
        }
    }

    ColumnLayout {
        SplitView.fillWidth: true
        spacing: 0
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 52
            color: "#16212b"
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                spacing: 12
                Caption {
                    text: game.labels.title
                    font.pixelSize: 21
                    font.bold: true
                    color: "#89e1cd"
                    visible: parent.width >= 520
                }
                Caption { text: game.plane; visible: parent.width >= 580; color: "#b9c9d4" }
                Caption { text: game.labels.step + "  " + game.step; font.bold: true }
                Item { Layout.fillWidth: true }
                Caption {
                    text: game.labels.hint
                    visible: !game.identity && parent.width > 760
                    color: "#b9c9d4"
                }
                ActionButton { text: "−"; hint: game.labels.zoomOut; implicitWidth: 36; onClicked: world.zoom(-1) }
                ActionButton { text: "+"; hint: game.labels.zoomIn; implicitWidth: 36; onClicked: world.zoom(1) }
                ActionButton { text: game.labels.reset; onClicked: world.reset() }
            }
        }
        World {
            id: world
            objectName: "world"
            Layout.fillWidth: true
            Layout.fillHeight: true
        }
        Statistics {
            id: statistics
            Layout.fillWidth: true
            Layout.preferredHeight: expanded ? Math.min(screen.height-168, screen.height >= 900 ? 400 : 320) : 52
        }
    }
    Inspector {
        id: inspector
        objectName: "inspector"
        visible: game.identity.length > 0
        SplitView.minimumWidth: 296
        SplitView.preferredWidth: screen.width >= 1500 ? 400 : 352
        SplitView.maximumWidth: Math.max(296, screen.width - 328)
    }
}
