import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import Trial

Rectangle {
    id: panel
    objectName: "panel"
    color: "#16212b"
    property bool expanded: false
    property int mask: 3
    property int rangeIndex: 0
    readonly property bool tall: height >= 380
    readonly property bool narrow: width < 656
    readonly property int gap: width >= 1120 ? 24 : 12

    RowLayout {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: panel.gap
        height: 52
        spacing: 12
        ActionButton {
            objectName: "toggle"
            text: (panel.expanded ? "−   " : "+   ") + game.labels.stats
            onClicked: panel.expanded = !panel.expanded
        }
        Caption {
            visible: panel.expanded && panel.width > 560
            text: game.labels.history
            font.bold: true
            font.pixelSize: 16
        }
        Item { Layout.fillWidth: true }
        Caption {
            visible: panel.expanded && panel.width > 440
            text: game.labels.range
            color: "#adbfca"
        }
        Item {
            visible: panel.expanded
            implicitWidth: 116
            implicitHeight: 32
            id: rangeSlot
        }
    }
    Scroller {
        id: details
        visible: panel.expanded
        anchors.fill: parent
        anchors.topMargin: 52
        contentWidth: width
        contentHeight: panel.narrow ? 824 : Math.max(height, 268)
        GridLayout {
            x: panel.gap
            width: details.contentWidth - 2*panel.gap
            height: details.contentHeight - 8
            columnSpacing: panel.gap
            rowSpacing: 12
            Plot {
                Layout.row: panel.narrow ? 1 : 0
                Layout.column: 0
                Layout.preferredHeight: 228
                Layout.preferredWidth: 480
                Layout.fillWidth: true
                Layout.fillHeight: true
                mask: panel.mask
                range: [0, 32, 16][panel.rangeIndex]
            }
            Rectangle {
                visible: !panel.narrow
                Layout.row: 0
                Layout.column: 1
                Layout.fillHeight: true
                color: "#34434e"
                implicitWidth: 1
            }
            ColumnLayout {
                Layout.row: 0
                Layout.column: panel.narrow ? 0 : 2
                Layout.preferredHeight: 264
                Layout.preferredWidth: panel.width > 1120 ? 204 : 176
                Layout.fillWidth: panel.narrow
                Layout.fillHeight: true
                spacing: 0
                Repeater {
                    model: game.names.length
                    ActionButton {
                        required property int index
                        objectName: index === 2 ? "food" : "line" + index
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredHeight: 24
                        legend: true
                        flat: true
                        swatch: game.colors[index]
                        text: game.names[index]
                        checked: (panel.mask & (1 << index)) !== 0
                        onActiveFocusChanged: if (activeFocus) details.reveal(this)
                        onClicked: panel.mask ^= 1 << index
                    }
                }
            }
            Rectangle {
                visible: !panel.narrow
                Layout.row: 0
                Layout.column: 3
                Layout.fillHeight: true
                color: "#34434e"
                implicitWidth: 1
            }
            ColumnLayout {
                id: table
                Layout.row: panel.narrow ? 2 : 0
                Layout.column: panel.narrow ? 0 : 4
                Layout.preferredHeight: 300
                Layout.preferredWidth: panel.width > 1120 ? 312 : 256
                Layout.fillWidth: panel.narrow
                Layout.fillHeight: true
                spacing: 0
                Repeater {
                    model: game.census.length + 1
                    RowLayout {
                        required property int index
                        readonly property var dataRow: index ? game.census[index-1]
                            : [game.labels.overview, game.labels.black, game.labels.red]
                        readonly property bool emphasis: [0, 1, 7, 11, 12].includes(index)
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredHeight: panel.tall ? 26 : 20
                        Layout.maximumHeight: 36
                        spacing: 4
                        Caption {
                            Layout.fillWidth: true
                            font.pixelSize: panel.tall ? 14 : 13
                            text: parent.dataRow[0]
                            font.bold: parent.emphasis
                            color: parent.emphasis ? "#eef3f6" : "#b4c3ce"
                        }
                        Caption {
                            Layout.preferredWidth: 68
                            horizontalAlignment: Text.AlignRight
                            text: parent.dataRow[1]
                            color: parent.index ? "#eaf1f4" : game.colors[0]
                            font.pixelSize: panel.tall ? 14 : 13
                            font.bold: parent.emphasis
                        }
                        Caption {
                            Layout.preferredWidth: 68
                            horizontalAlignment: Text.AlignRight
                            text: parent.dataRow[2]
                            color: parent.index ? "#eaf1f4" : game.colors[1]
                            font.pixelSize: panel.tall ? 14 : 13
                            font.bold: parent.emphasis
                        }
                    }
                }
            }
        }
    }
    ActionButton {
        objectName: "range"
        visible: panel.expanded
        anchors.right: panel.right
        anchors.rightMargin: panel.gap
        y: 10
        width: rangeSlot.width
        text: [game.labels.all, game.labels.last32, game.labels.last16][panel.rangeIndex] + "   ›"
        onClicked: panel.rangeIndex = (panel.rangeIndex + 1) % 3
    }
}
