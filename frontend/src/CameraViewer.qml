import QtQuick
import Components as C
import QmlComponents
import QtQuick.Layouts
import App

Item {
    id: root
    property int camera_id: 0
    property alias uri: camera_viewer.uri
    property alias resolutions: resolution_box.model
    property string resolution
    // signal resolutionChanged(int resolution)
    // signal fpsChanged(real fps)
    // signal qualityChanged(real quality)
    onResolutionsChanged: resolution_box.currentIndex = resolution_box.find(resolution)
    Component.onCompleted: resolution_box.currentIndex = resolution_box.find(resolution)
    StreamViewer {
        id: camera_viewer
        width: parent.width - camera_viewer_control_panel.width
        height: parent.height
    }
    C.Flickable {
        id: camera_viewer_control_panel
        clip: true
        x: camera_viewer.width
        width: camera_viewer_control_panel_layout.width + 24; height: parent.height
        contentWidth: width
        contentHeight: camera_viewer_control_panel_layout.height < height ? height : camera_viewer_control_panel_layout.height
        boundsMovement: Flickable.StopAtBounds
        boundsBehavior: Flickable.DragAndOvershootBounds
        ColumnLayout {
            id: camera_viewer_control_panel_layout
            spacing: 12
            anchors.centerIn: parent
            C.Text { text: "Разрешение:" }
            C.ComboBox {
                id: resolution_box
                onCurrentTextChanged: App.interface.setCameraProperty(root.camera_id, 1, currentText)
            }
            C.Text { text: "fps:" }
            C.Volume {
                min: 1; max: 30
                decimals: 0
                value: 15
                Layout.preferredWidth: 200
                onValueModified: App.interface.setCameraProperty(root.camera_id, 2, value)
            }
            C.Text { text: "Качество:" }
            C.Volume {
                min: 10; max: 100
                decimals: 0
                value: 80
                Layout.preferredWidth: 200
                // Layout.fillWidth: true
                onValueModified: App.interface.setCameraProperty(root.camera_id, 3, value)
            }
        }
    }
}
