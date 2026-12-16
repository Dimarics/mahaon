import QtQuick
import QtQuick.Layouts
import Components as C
import QmlComponents
import App

LidarMap {
    id: root
    scanVisible: scan_visible_button.checked
    trajectoryVisible: trajectory_radio_button.checked
    // waypointsMovement: waypoints_movement.checked
    relative: true
    ColumnLayout {
        x: 12; y: 12
        spacing: 10
        // width: 500
        C.RadioButton {
            id: scan_visible_button
            text: "Показывать скан"
            font.pointSize: 10
            Layout.preferredHeight: 20
            checked: true
        }
        C.RadioButton {
            id: trajectory_radio_button
            text: "Показывать траекторию"
            font.pointSize: 10
            Layout.preferredHeight: 20
            checked: true
        }
        C.RadioButton {
            text: "Объезжать препятствия"
            font.pointSize: 10
            Layout.preferredHeight: 20
            checked: false
            onToggled: App.interface.setPlanning(checked)
        }
        C.Button {
            text: "Сменить ориентацию"
            Layout.preferredWidth: 150; Layout.preferredHeight: 30
            Layout.alignment: Qt.AlignLeft
            onClicked: root.relative = !root.relative
        }
        C.Button {
            text: "Сохранить карту"
            Layout.preferredWidth: 150; Layout.preferredHeight: 30
            Layout.alignment: Qt.AlignLeft
            onClicked: App.interface.saveMap()
        }
        C.Button {
            text: "Очистить карту"
            Layout.preferredWidth: 150; Layout.preferredHeight: 30
            Layout.alignment: Qt.AlignLeft
            onClicked: {
                App.interface.clearMap()
                root.clearMap()
            }
        }
        C.Button {
            text: "Очистить траектории"
            Layout.preferredWidth: 150; Layout.preferredHeight: 30
            Layout.alignment: Qt.AlignLeft
            onClicked: root.clearTrajectory()
        }
    }
    WheelHandler {
        onWheel: (event) => {
                     root.zoom += event.angleDelta.y / 1200
                 }
    }
}
