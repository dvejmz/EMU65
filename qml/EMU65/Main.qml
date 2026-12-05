import QtQuick
import QtQuick.Controls
import QtQuick.Window
import QtCore
import EMU65

ApplicationWindow {
    visible: true
    width: 800
    height: 380
    title: "EMU65"

    menuBar: MenuBar {
        Menu {
            title: qsTr("Computer")
            MenuItem {
                text: qsTr("Power ON/OFF")
            }
            MenuItem {
                text: qsTr("Reset")
                onTriggered: Aim65.resetButton = true
            }
            MenuItem {
                text: qsTr("Toggle RUN/STEP Mode")
            }
            MenuItem {
                text: qsTr("Exit")
                onTriggered: Qt.quit()
            }
        }
        Menu {
            title: qsTr("Window")
            MenuItem {
                id: debuggerMenuItem
                text: qsTr("Debugger")
                checkable: true
                checked: debuggerWindow.visible
                onToggled: debuggerWindow.visible = checked
            }
        }
        Menu {
            title: qsTr("Help")
            MenuItem {
                text: qsTr("Documentation")
            }
            MenuItem {
                text: qsTr("About")
            }
        }
    }

    /* 800 x 380 */
    Image {
        id: whiteBackground
        anchors.top: parent.top
        width: parent.width
        height: parent.height / 2
        source: "../../res/img/top-section.png"
    }

    Image {
        anchors.top: whiteBackground.bottom
        width: parent.width
        height: parent.height / 2
        source: "../../res/img/bottom-section.png"
    }

    Rectangle {
        id: switchPanel
        width: 180
        height: 100
        x: 10
        y: 160
        color: "transparent"

        Rectangle {
            id: rstRunKbRect
            width: switchPanel.width
            height: 25
            anchors.top : switchPanel.top
            anchors.left: switchPanel.left
            color: "black"
            Text {
                text: qsTr("RESET")
                color: "white"
                anchors.top: rstRunKbRect.top
                anchors.left: rstRunKbRect.left
                anchors.topMargin: 5
                anchors.leftMargin: 20
            }

            Text {
                text: qsTr("RUN")
                color: "white"
                anchors.top: rstRunKbRect.top
                anchors.horizontalCenter: rstRunKbRect.horizontalCenter
                anchors.topMargin: 5
            }

            Text {
                text: qsTr("KB")
                color: "white"
                anchors.top: rstRunKbRect.top
                anchors.right: rstRunKbRect.right
                anchors.rightMargin: 30
                anchors.topMargin: 5
            }
        }

        Rectangle
        {
            id: stepTtyRect
            width: switchPanel.width * (2/3)
            height: 25
            anchors.bottom : switchPanel.bottom
            anchors.right: switchPanel.right
            color: "black"
            Text {
                text: qsTr("STEP")
                color: "white"
                anchors.bottom: stepTtyRect.bottom
                anchors.left: stepTtyRect.left
                anchors.leftMargin: 15
                anchors.bottomMargin: 5
            }

            Text {
                text: qsTr("TTY")
                color: "white"
                anchors.bottom: stepTtyRect.bottom
                anchors.right: stepTtyRect.right
                anchors.rightMargin: 30
                anchors.bottomMargin: 5
            }
        }

        Image {
            id: resetBtn
            width: 50
            height: 50
            source: "../../res/img/button-image.png"
            anchors.verticalCenter: switchPanel.verticalCenter
            anchors.left: switchPanel.left
            anchors.leftMargin: 10

            MouseArea {
                anchors.fill : parent
                onClicked: Aim65.resetButton = true
            }
        }

        Image {
            id: runStepBtn
            width: 50
            height: 50
            source: "../../res/img/switch-image.png"
            anchors.horizontalCenter: switchPanel.horizontalCenter
            anchors.verticalCenter: switchPanel.verticalCenter

            MouseArea {
                anchors.fill : parent
            }
        }

        Image {
            id: kbTtyBtn
            width: 50
            height: 50
            source: "../../res/img/switch-image.png"
            anchors.verticalCenter: switchPanel.verticalCenter
            anchors.right: switchPanel.right
            anchors.rightMargin: 10
        }
    }

    Rectangle {
        width: 550
        height: 180
        anchors.left: switchPanel.right
        anchors.leftMargin: 20
        color: "black"
        y: 50

        Rectangle {
            id: display
            anchors.top: parent.top
            anchors.topMargin: 10
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            height: 80
            width: 520
            border.color: "white"
            border.width: 2
            color: "black"

            Text {
                id: ledScreen
                text: LedDisplay.GetLedDisplay()
                color: "red"
                font.pointSize: 30
                anchors.left: parent.left
                anchors.leftMargin: 10
                anchors.verticalCenter: parent.verticalCenter

                Connections {
                    target: LedDisplay
                    function onDisplayDigitChanged(text) {
                        ledScreen.text = text
                    }
                }
            }
        }

        Image {
            source: "../../res/img/rockwell-brand.png"
            width: 200
            height: 50
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 13
        }
    }

    Item {
        id: keyRegistrar
        focus: true
        anchors.fill: parent
        Keys.onPressed: (event) => {
            if (event.text.length > 0)
                Keyboard.pressedKey = event.text
            event.accepted = true
        }
    }

    // The debugger is a separate window owned by the main window. It opens only
    // on request from the Window > Debugger menu item, never automatically.
    DebugWindow {
        id: debuggerWindow
        visible: false
    }

    // Persist whether the debugger window is open across runs. Requires
    // organizationName/applicationName set in main().
    Settings {
        property alias debuggerVisible: debuggerWindow.visible
    }

    // Keep the menu check state in sync when the debugger window is closed from
    // its own title bar, which imperatively breaks the declarative checked binding.
    Connections {
        target: debuggerWindow
        function onVisibleChanged() {
            debuggerMenuItem.checked = debuggerWindow.visible
        }
    }
}
