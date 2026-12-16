import QtQuick
// import QtQuick.Shapes
import QtLocation
import QtPositioning
import QtQuick.Layouts
import Components as C
import QmlComponents
import App
import QtGraphs

Window {
    id: main_window
    width: Screen.desktopAvailableWidth / 3
    height: Screen.desktopAvailableHeight / 2 - 30
    x: Screen.desktopAvailableWidth / 3 * 2
    y: Screen.desktopAvailableHeight / 2 + 30
    visible: true
    title: "Mahaon"
    color: "#212830"
    onClosing: Qt.quit()

    Plugin {
        id: mapPlugin
        name: "yandex"
        locales: ["ru_RU"]

        PluginParameter {
            name: "yandex.mapping.highdpi_tiles"
            value: "false"
        }
        PluginParameter {
            name: "yandex.mapping.cache.directory"
            value: "/tmp/yandex_cache"
        }
    }

    // Карта
    MapViewer {
        id: map_view
        width: parent.width - control_panel.width; height: parent.height
        clip: true
        // width: parent.width; height: parent.height
        map {
            //visible: false
            //opacity: 0.5
            plugin: mapPlugin
            zoomLevel: 18 // 15
            copyrightsVisible: false
            //center: QtPositioning.coordinate(55.751244, 37.618423) // Москва по умолчанию
            // 18/56.29816/38.19979
            center: QtPositioning.coordinate(56.29816, 38.19979)
        }
        PointHandler {
            parent: map_view.map
            onActiveChanged: {
                if (active) {
                    var pos = map_view.map.toCoordinate(point.position)
                    if (set_area_button.checked) {
                        // console.log(pos.latitude, pos.longitude)
                        // var mp = map_point.createObject(map, { coordinate: pos })
                        // map.addMapItem(mp)
                        // working_area.path.push({ latitude: pos.latitude, longitude: pos.longitude })
                        working_area.addCoordinate({ latitude: pos.latitude, longitude: pos.longitude })
                    } else {
                        var points = []
                        for (let coord of working_area.path) {
                            points.push(Qt.point(coord.latitude, coord.longitude))
                        }
                        console.log("contains:", App.interface.areaContainsPoint(Qt.point(pos.latitude, pos.longitude), points))
                    }
                }
            }
        }
        MapQuickItem {
            id: marker
            parent: map_view.map
            // Задаем координаты точки (широта, долгота) [citation:1]
            //coordinate: QtPositioning.coordinate(55.751244, 37.618423)
            coordinate: QtPositioning.coordinate(56.29816, 38.19979)

            // Смещение точки привязки (центрируем маркер) [citation:1]
            anchorPoint: Qt.point(sourceItem.width / 2, sourceItem.height / 2)

            // Визуальное представление маркера
            // sourceItem: Rectangle {
            //     width: 20
            //     height: 20
            //     radius: 10
            //     color: "red"
            //     border.width: 2
            //     border.color: "white"
            // }
            sourceItem: Image {
                source: "qrc:/images/map_arrow.svg"
                width: 24; height: 28.8

                // sourceSize: Qt.size(width, height)
                // fillMode: Image.PreserveAspectFit
                mipmap: true
                verticalAlignment: Qt.AlignVCenter
                horizontalAlignment: Qt.AlignHCenter
            }
        }
        MapPolygon {
            id: working_area
            parent: map_view.map
            color: "#5500FF00"
            border.color: "#006600"
            border.width: 2
            layer.enabled: true
            layer.smooth: true
            // referenceSurface: QtLocation.ReferenceSurface.Map
        }
        Flow {
            x: 12; y: 8
            spacing: 12
            width: parent.width - 24
            C.Text {
                id: connection_status
                text: App.interface.connected ? "подключено" : "не подключено"
                color: App.interface.connected ? "#00ff00" : "red"
                font.bold: true
                style: Text.Outline      // Режим обводки
                styleColor: "black"      // Цвет обводки
            }
            C.Text {
                property int value: 0
                text: "спутников: " + value
                color: value < 3 ? "red" : value == 3 ? "orange" : "#00ff00"
                font.bold: true
                style: Text.Outline      // Режим обводки
                styleColor: "black"      // Цвет обводки
            }
        }

        Component.onCompleted: {
            //map.clearData()
            for (let mapType of map.supportedMapTypes) {
                console.log("=======================")
                console.log("name:", mapType.name)
                console.log("description:", mapType.description)
                console.log("style:", mapType.style)
                // if (mapType.name === "Hybrid Map") {
                //     map.activeMapType = mapType
                // }
            }
        }
    }

    C.Flickable {
        // visible: false
        id: control_panel
        clip: true
        x: map_view.width
        // x: lidar_map_viewer.width
        width: control_panel_layout.width + 24; height: parent.height
        contentWidth: width
        contentHeight: control_panel_layout.implicitHeight < height ? height : control_panel_layout.implicitHeight
        boundsMovement: Flickable.StopAtBounds
        boundsBehavior: Flickable.DragAndOvershootBounds
        component CPText: C.Text {
            horizontalAlignment: Qt.AlignRight
            Layout.alignment: Qt.AlignVCenter
        }
        ColumnLayout {
            id: control_panel_layout
            spacing: 12
            anchors.centerIn: parent
            C.ComboBox {
                model: ["помещение", "огороженная территория", "открытое пространство"]
                currentIndex: 1
                Layout.topMargin: 10
                Layout.bottomMargin: 10
                Layout.preferredWidth: 240
                Layout.alignment: Qt.AlignCenter
                onCurrentTextChanged: {
                    switch(currentText) {
                    case "помещение":
                        App.interface.startBuildingMap()
                        break
                    case "огороженная территория":
                        App.interface.startBuildingMap()
                        break
                    default:
                        App.interface.finishBuildingMap()
                        break
                    }
                }
            }
            GridLayout {
                id: coordinates
                visible: false
                rows: 3
                flow: GridLayout.TopToBottom
                rowSpacing: 16; columnSpacing: 16
                Layout.alignment: Qt.AlignCenter
                CPText { text: "X, м" }
                CPText { text: "Y, м" }
                CPText { text: "yaw, °" }
                C.NumberField {
                    id: coord_x
                    decimals: 4
                    min: -Infinity; max: Infinity;
                }
                C.NumberField {
                    id: coord_y
                    decimals: 4
                    min: -Infinity; max: Infinity;
                }
                C.NumberField {
                    id: yaw_field
                    decimals: 4
                    min: -Infinity; max: Infinity;
                }
                CPText { text: "vx, м/с"; Layout.preferredWidth: yaw_label.width }
                CPText { text: "vy, м/с"; Layout.preferredWidth: yaw_label.width }
                CPText { id: yaw_label; text: "v yaw, °/с" }
                C.NumberField {
                    id: velocity_x
                    decimals: 4
                    min: -360; max: 360
                }
                C.NumberField {
                    id: velocity_y
                    decimals: 4
                    min: -360; max: 360
                }
                C.NumberField {
                    id: velocity_yaw
                    decimals: 4
                    min: -360; max: 360
                }
            }
            C.Joystick {
                id: joystick
                fromX: -100; toX: 100
                fromY: -100; toY: 100
                startX: 0; startY: 0
                z: 1
                Layout.alignment: Qt.AlignHCenter
            }
            C.ButtonJoystick {
                id: buttonJoystick
                //leftText: "🡰"; rightText: "🡲"; topText: "🡱"; bottomText: "🡳"
                leftText: "◄"; rightText: "►"; topText: "▲"; bottomText: "▼"
                Layout.alignment: Qt.AlignHCenter
            }
            C.Button {
                text: "СТОП"
                Layout.preferredWidth: 120; Layout.preferredHeight: 30
                onClicked: {
                    App.interface.clearWaypoints()
                    // lidar_map_viewer.clearWaypoints()
                }
            }
            CPText { text: "линейная скорость, %" }
            C.Volume {
                id: lin_vel
                min: 0; max: 100
                decimals: 0
                value: 70
                Layout.fillWidth: true
            }
            CPText { text: "угловая скорость, %" }
            C.Volume {
                id: ang_vel
                min: 0; max: 100
                decimals: 0
                value: 50
                Layout.fillWidth: true
                Layout.bottomMargin: 10
            }
            // RowLayout {
            //     spacing: 10
            //     CPText { text: "yaw weight:" }
            //     C.Slider {
            //         from: 0; to: 100
            //         Layout.fillWidth: true
            //         onMoved: App.interface.setImuWeight(value / 100);
            //     }
            // }
        }
    }
    C.Button {
        visible: false
        id: set_area_button
        text: checked ? "Сохранить" : "Изменить границы"
        x: 15; y: 15
        width: 150; height: 30
        checkable: true
        onToggled: {
            if (checked) {
                working_area.path = []
            }
        }
    }
    C.Button {
        visible: false
        id: mowing_button
        text: checked ? "Завершить покос" : "Начать покос"
        width: 150; height: 30
        anchors.left: set_area_button.left; anchors.top: set_area_button.bottom; anchors.topMargin: 15
        checkable: true
        onToggled: App.interface.setMowingEnabled(checked)
    }

    Timer {
        interval: 100
        running: true
        repeat: true
        onTriggered: {
            // const max_lin_vel = 0.15 //  м/с
            // const max_ang_vel = 80   //  °/с

            // var _lin_vel = max_lin_vel / 100.0 * lin_vel.value
            // var _ang_vel = max_ang_vel / 180.0 * Math.PI / 100.0 * ang_vel.value

            if (joystick.active) {
                App.interface.setSpeeds(joystick.x, joystick.y)
            } else if (buttonJoystick.topButton.pressed || buttonJoystick.topButton.down) {
                // console.log("top pressed")
                App.interface.setSpeeds(lin_vel.value, 0)
            } else if (buttonJoystick.bottomButton.pressed || buttonJoystick.bottomButton.down) {
                // console.log("bottom pressed")
                App.interface.setSpeeds(-lin_vel.value, 0)
                //
            } else if (buttonJoystick.leftButton.pressed || buttonJoystick.leftButton.down) {
                // console.log("left pressed")
                App.interface.setSpeeds(0, ang_vel.value)
            }  else if (buttonJoystick.rightButton.pressed || buttonJoystick.rightButton.down) {
                // console.log("left pressed")
                App.interface.setSpeeds(0, -ang_vel.value)
            } else {
                App.interface.setSpeeds(0, 0)
            }
        }
    }

    Connections {
        target: App
        ignoreUnknownSignals: true
        function onKeyPressed(key: int) {
            console.log(key)
            switch(key) {
            case 17:
                buttonJoystick.topButton.down = true
                break
            case 30:
                buttonJoystick.leftButton.down = true
                break
            case 31:
                buttonJoystick.bottomButton.down = true
                break
            case 32:
                buttonJoystick.rightButton.down = true
                break
            }
        }
        function onKeyReleased(key: int) {
            switch(key) {
            case 17:
                buttonJoystick.topButton.down = false
                break
            case 30:
                buttonJoystick.leftButton.down = false
                break
            case 31:
                buttonJoystick.bottomButton.down = false
                break
            case 32:
                buttonJoystick.rightButton.down = false
                break
            }
        }
    }

    Connections {
        target: App.interface
        ignoreUnknownSignals: true
        function onLocalPositionChanged(x: real, y: real, yaw: real) {
            coord_x.setValue(x)
            coord_y.setValue(y)
            yaw_field.setValue(yaw * 180 / Math.PI)
        }
        function onVelocitiesChanged(vx: real, vy: real, v_yaw: real) {
            velocity_x.setValue(vx)
            velocity_y.setValue(vy)
            velocity_yaw.setValue(v_yaw * 180 / Math.PI)
        }
        function onGlobalPositionChanged(latitude: real, longitude: real, altitude: int) {
            marker.coordinate = QtPositioning.coordinate(latitude, longitude, altitude)
        }
    }

    Window {
        id: map_window
        title: "Карта"
        width: Screen.desktopAvailableWidth / 3
        height: Screen.desktopAvailableHeight / 2 - 30
        x: Screen.desktopAvailableWidth / 3
        y: Screen.desktopAvailableHeight / 2 + 30
        visible: true
        transientParent: null
        LidarMapViewer {
            anchors.fill: parent
        }
    }

    Window {
        id: lidar_window
        title: "Лидар"
        width: Screen.desktopAvailableWidth / 3
        height: Screen.desktopAvailableHeight / 2 - 30
        x: 0
        y: Screen.desktopAvailableHeight / 2 + 30
        visible: true
        transientParent: null
        LidarViewer {
            id: lidar_viewer
            width: parent.width; height: parent.height
            WheelHandler {
                onWheel: (event) => {
                             lidar_viewer.zoom += event.angleDelta.y / 1200
                         }
            }
        }
    }

    Window {
        id: camera_window
        title: "Камера"
        width: Screen.desktopAvailableWidth / 2
        height: Screen.desktopAvailableHeight / 2 - 30
        x: 0
        y: 30
        color: "#212830"
        visible: true
        transientParent: null
        CameraViewer {
            camera_id: 1
            uri: "camera"
            resolutions: ["360p", "480p", "720p", "1080p"]
            resolution: "480p"
            anchors.fill: parent
        }
    }

    Window {
        id: tws_window
        title: "Тепловизор"
        width: Screen.desktopAvailableWidth / 2
        height: Screen.desktopAvailableHeight / 2 - 30
        x: Screen.desktopAvailableWidth / 2
        y: 30
        color: "#212830"
        visible: true
        transientParent: null
        StreamViewer {
            uri: "tws"
            anchors.fill: parent
        }
    }
}
