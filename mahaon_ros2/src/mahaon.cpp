#include "mahaon/mahaon.h"
#include <ament_index_cpp/get_package_share_directory.hpp>

namespace mahaon {

std::string package_dir;
std::string map_dir = "/home/mes/maps/";
YAML::Node params;
void setup() {
    // определение пути к пакету ros2
    try {
        package_dir = ament_index_cpp::get_package_share_directory("mahaon_ros2");
    } catch(const std::exception& e) {
        std::cout << "[mahaon] файл конфигурации не найден" << std::endl;
    }

    // загрузка файла конфигурации
    try {
        params = YAML::LoadFile(package_dir + "/params/config.yaml");
    } catch(const std::exception& e) {
        std::cout << "[mahaon] файл конфигурации не найден" << std::endl;
    }
}

};
