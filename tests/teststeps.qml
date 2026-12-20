import QtQuick
import QtQuick.Window

Window {
    id: root

    property bool ready: false
    property int clicks: 0
    property int taps: 0
    property int upDown: 0
    property int holds: 0
    property int holdClicks: 0
    property bool escaped: false
    property string accepted: ""
    property int panelClicks: 0

    width: 320
    height: 240
    visible: true

    // The button shows up later, so click has to wait for it.
    Timer {
        interval: 300
        running: true
        onTriggered: root.ready = true
    }

    Rectangle {
        objectName: "button"
        x: 10
        y: 10
        width: 100
        height: 40
        color: "steelblue"
        visible: root.ready

        MouseArea {
            anchors.fill: parent
            onClicked: root.clicks++
        }
    }

    Rectangle {
        x: 200
        y: 10
        width: 100
        height: 40
        color: "orange"

        MouseArea {
            anchors.fill: parent
            onClicked: root.taps++
        }
    }

    Rectangle {
        x: 10
        y: 80
        width: 300
        height: 40
        border.color: "black"

        TextInput {
            id: input
            objectName: "input"
            anchors.fill: parent
            anchors.margins: 8
            font.pixelSize: 20
            focus: true
            Keys.onUpPressed: root.upDown++
            Keys.onDownPressed: root.upDown++
            Keys.onEscapePressed: root.escaped = true
            onAccepted: root.accepted = text
        }
    }

    // hold: press and hold, not a click
    Rectangle {
        x: 10
        y: 140
        width: 100
        height: 40
        color: "green"

        MouseArea {
            anchors.fill: parent
            onPressAndHold: root.holds++
            onClicked: root.holdClicks++
        }
    }

    // drag: the square follows the mouse
    Rectangle {
        id: square
        x: 150
        y: 140
        width: 40
        height: 40
        color: "gray"

        MouseArea {
            anchors.fill: parent
            drag.target: square
        }
    }

    // click and __steps.item() find an item by its id too, also inside another component, where the root's
    // expressions cannot see the id
    component Panel: Rectangle {
        color: "olive"

        Rectangle {
            id: panelButton
            width: 30
            height: 20
            color: "orange"

            MouseArea {
                anchors.fill: parent
                onClicked: root.panelClicks++
            }
        }
    }

    Panel {
        x: 200
        y: 200
        width: 40
        height: 30
    }
}
