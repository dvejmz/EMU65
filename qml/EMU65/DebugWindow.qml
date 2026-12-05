import QtQuick
import QtQuick.Controls
import QtQuick.Window
import EMU65

ApplicationWindow {
    // Opened on request from the main window's Window > Debugger menu, not
    // automatically. The owning instance in Main.qml drives visibility.
    visible: false
    width: 640
    height: 640
    title: "EMU65 Debugger"

    Rectangle {
        id: aimInspectorArea
        width: parent.width
        height: parent.height
        x: 0
        y: 0

        Text {
            id: aimInspCpu
            text: qsTr("CPU Status: ") + AimInspector.cpuStatus

            Connections {
                target: AimInspector
                function onCpuStatusChanged() {
                    aimInspCpu.text = qsTr("CPU Status: ") + AimInspector.cpuStatus
                }
            }
        }

        Text {
            id : aimInspComponent
            anchors.top: aimInspCpu.bottom
            text : qsTr("Memory Contents\n")

            Connections {
                target: AimInspector
                function onComponentStatusChanged() {
                    aimInspComponent.text = qsTr("Memory Contents\n") + AimInspector.componentStatus
                }
            }
        }

        Text {
            id: aimInspLed
            anchors.left : aimInspCpu.right
            anchors.leftMargin: 10
            text: qsTr("LED Registers\n")

            Connections {
                target: AimInspector
                function onLedStatusChanged() {
                    aimInspLed.text = qsTr("LED Registers\n") + AimInspector.ledStatus
                }
            }
        }

        Text {
            id: aimInspPrinter
            anchors.left : aimInspKeyboard.right
            anchors.leftMargin: 10
            text: qsTr("Printer Registers:\n")

            Connections {
                target: AimInspector
                function onPrinterStatusChanged() {
                    aimInspPrinter.text = qsTr("Printer Registers:\n") + AimInspector.printerStatus
                }
            }
        }

        Text {
            id: aimInspKeyboard
            anchors.left : aimInspLed.right
            anchors.leftMargin: 10
            text: qsTr("Keyboard Registers\n")

            Connections {
                target: AimInspector
                function onKeyboardStatusChanged() {
                    aimInspKeyboard.text = qsTr("Keyboard Registers\n") + AimInspector.keyboardStatus
                }
            }
        }
    }
}
