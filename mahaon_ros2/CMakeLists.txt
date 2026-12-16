cmake_minimum_required(VERSION 3.5)
project(mahaon_ros2)

set(CMAKE_CXX_STANDARD 20)

if(UNIX)
    find_package(ament_cmake REQUIRED)
    find_package(ament_index_cpp REQUIRED)
    # find_package(csm REQUIRED)
    find_package(nav_msgs REQUIRED)
    find_package(nav2_msgs REQUIRED)
    find_package(rclcpp REQUIRED)
    find_package(rclcpp_action REQUIRED)
    find_package(sensor_msgs REQUIRED)
    find_package(tf2 REQUIRED)
    find_package(tf2_geometry_msgs REQUIRED)
    find_package(tf2_ros REQUIRED)
    # find_package(fusioncore_core REQUIRED)
    find_package(slam_toolbox REQUIRED)
    find_package(Boost REQUIRED CONFIG COMPONENTS system)
    find_package(ydlidar_sdk REQUIRED)
    find_package(OpenCV REQUIRED core imgproc highgui)
    # find_package(OpenCV REQUIRED core imgproc imgcodecs videoio)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(LIBCAMERA REQUIRED IMPORTED_TARGET libcamera)
endif()

add_subdirectory(bno085)
add_subdirectory(TinyGPS++)

include_directories(
    include
    src
)

add_executable(mahaon
    src/mahaon.cpp
    src/camera_csi.cpp
    src/camera_usb.cpp
    src/controller.cpp
    src/gps.cpp
    src/main.cpp
    src/laser_scan_matcher.cpp
    src/lidar_driver.cpp
    src/imu.cpp
    src/navigator.cpp
    src/packetassembler.cpp
    src/serialport.cpp
    src/slam_launcher.cpp
    # src/stateestimator.cpp
    src/rosbridge.cpp
    src/webserversession.cpp
    src/webserver.cpp
)

target_link_libraries(mahaon PRIVATE bno085)
target_link_libraries(mahaon PRIVATE TinyGPS++)

if(WIN32)
    target_include_directories(mahaon PRIVATE
        D:/Programs/lib
        D:/Programs/lib/ros2/include
        D:/Programs/lib/boost_1_91_0
        D:/Programs/lib/csm/include
        D:/Programs/lib/navigation2
        D:/Programs/lib/fusioncore/fusioncore_core/include
        D:/Programs/lib/OpenCV-4.12.0/include
        D:/Programs/YDLidar-SDK
        D:/Programs/lib/libcamera-0.8.0/include
        D:/Programs/lib/rplidar_sdk/include
    )
    target_link_libraries(mahaon PRIVATE ws2_32 mswsock)
elseif(UNIX)
    target_include_directories(mahaon PRIVATE
        /home/mes/rplidar_sdk/sdk/include
    )

    target_link_libraries(mahaon PRIVATE
        # ${csm_TARGETS}
        ${ament_index_cpp_TARGETS}
        ${fusioncore_core_TARGETS}
        ${nav_msgs_TARGETS}
        ${nav2_msgs_TARGETS}
        ${rclcpp_TARGETS}
        ${rclcpp_action_TARGETS}
        ${sensor_msgs_TARGETS}
        ${slam_toolbox_TARGETS}
        ${tf2_TARGETS}
        ${tf2_ros_TARGETS}
        ${tf2_geometry_msgs_TARGETS}
        ${YDLIDAR_SDK_LIBRARIES}
        ${OpenCV_LIBS}
        PkgConfig::LIBCAMERA
        "/usr/local/lib/libcsm-static.a"
        # "/home/mes/rplidar_sdk/output/Linux/Release/libsl_lidar_sdk.a"
    )

    install(TARGETS mahaon DESTINATION lib/${PROJECT_NAME})
    install(DIRECTORY launch DESTINATION share/${PROJECT_NAME})
    install(DIRECTORY params DESTINATION share/${PROJECT_NAME})

    ament_package()
endif()
