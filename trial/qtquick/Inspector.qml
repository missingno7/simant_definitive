import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic

Rectangle {
    id: inspector
    color: "#19242e"
    readonly property bool tall: height >= 900
    readonly property int pad: width < 320 ? 12 : tall ? 24 : 16
    component Section: Caption {
        font.bold: true
        font.pixelSize: 16
        Layout.topMargin: inspector.tall ? 24 : 12
        Layout.bottomMargin: 8
    }
    component Divider: Rectangle {
        Layout.fillWidth: true
        Layout.topMargin: inspector.tall ? 20 : 12
        implicitHeight: 1
        color: "#34434e"
    }
    Scroller {
        id: outer
        anchors.fill: parent
        contentHeight: body.height
        ColumnLayout {
            id: body
            x: inspector.pad
            width: outer.width - 2*inspector.pad
            height: Math.max(outer.height, implicitHeight)
            spacing: 0
            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: inspector.tall ? 20 : 12
                Layout.bottomMargin: inspector.tall ? 16 : 8
                spacing: 8
                Caption { text: game.labels.inspector; font.pixelSize: 19; font.bold: true }
                Caption { text: game.identity; color: "#ffda85"; font.pixelSize: 19; font.bold: true }
                Item { Layout.fillWidth: true }
                ActionButton {
                    objectName: "unpin"
                    text: game.labels.unpin
                    onClicked: game.unpin()
                    onActiveFocusChanged: if (activeFocus) outer.contentItem.contentY = 0
                }
            }
            Caption {
                visible: text.length > 0
                text: game.loss
                color: "#ffad94"
                font.bold: true
                Layout.bottomMargin: 8
            }
            Repeater {
                model: game.fields.length
                RowLayout {
                    required property int index
                    readonly property var field: game.fields[index]
                    Layout.fillWidth: true
                    Layout.minimumHeight: inspector.tall ? 32 : 24
                    Caption { text: parent.field[0]; color: "#adbfca" }
                    Caption {
                        Layout.fillWidth: true
                        text: parent.field[1]
                        horizontalAlignment: Text.AlignRight
                        font.bold: true
                    }
                }
            }
            Divider {}
            Section { text: game.labels.commands }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: inspector.tall ? 12 : 8
                Repeater {
                    model: game.orders.length
                    RowLayout {
                        id: order
                        required property int index
                        readonly property var info: game.orders[index]
                        spacing: 12
                        Layout.fillWidth: true
                        ActionButton {
                            objectName: ["attack", "request", "exchange", "prey"][order.index]
                            text: order.info.action
                            enabled: order.info.allowed
                            hint: order.info.tip
                            onActiveFocusChanged: if (activeFocus) outer.reveal(this)
                            Layout.preferredWidth: 148
                            onClicked: game.execute(order.index)
                        }
                        Caption {
                            Layout.fillWidth: true
                            font.pixelSize: 13
                            text: order.info.reason
                            color: order.info.allowed ? "#82dbc7" : "#b2c0cc"
                        }
                    }
                }
            }
            Divider {}
            Section { text: game.labels.transitions }
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 104
                Layout.bottomMargin: 12
                Scroller {
                    id: log
                    objectName: "log"
                    focusPolicy: Qt.StrongFocus
                    width: parent.width
                    readonly property int rowHeight: inspector.tall ? 32 : 24
                    height: 8 + rowHeight*Math.floor((parent.height-8)/rowHeight)
                    onActiveFocusChanged: if (activeFocus) outer.reveal(this)
                    contentHeight: entries.implicitHeight + 8
                    Keys.onUpPressed: ScrollBar.vertical.decrease()
                    Keys.onDownPressed: ScrollBar.vertical.increase()
                    ColumnLayout {
                        id: entries
                        y: 4
                        x: 4
                        width: log.width - 16
                        spacing: 0
                        Repeater {
                            model: game.recent.length
                            RowLayout {
                                required property int index
                                readonly property var change: game.recent[index]
                                Layout.minimumHeight: log.rowHeight
                                Layout.fillWidth: true
                                spacing: 12
                                Caption { text: parent.change[0]; color: "#91a8b8"; font.pixelSize: 13 }
                                Caption { text: parent.change[1]; Layout.fillWidth: true; font.pixelSize: 13 }
                                Caption {
                                    Layout.maximumWidth: entries.width * 0.43
                                    horizontalAlignment: Text.AlignRight
                                    text: parent.change[2]
                                    color: "#c5d3dd"
                                    font.pixelSize: 13
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
