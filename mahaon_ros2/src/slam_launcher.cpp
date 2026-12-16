#include "mahaon/slam_launcher.h"
#include "mahaon/mahaon.h"
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>
#include <boost/process/v2/stdio.hpp>
#include <iostream>
#include <fstream>

SlamLauncher::SlamLauncher(boost::asio::io_context &io_context)
    : m_ioContext(io_context)
    , m_running(false)
    , m_process(nullptr)
{
    // start(LOCALIZATION);
}

void SlamLauncher::start(Mode mode, float x, float y, float yaw) {
    if (m_running) {
        std::cout << "[slam_launcher] процесс уже запущен" << std::endl;
        return;
    }
    try {
        YAML::Node mapper_params = YAML::LoadFile(mahaon::package_dir + "/params/mapper_params.yaml");
        YAML::Node config = mapper_params["slam_toolbox"]["ros__parameters"];
        if (!config) {
            std::cout << "[slam_launcher] конфигурация маппера не найдена" << std::endl;
            return;
        }
        if (mode == MAPPING) {
            m_slamLaunchFile = "online_async_launch.py";
            config["mode"] = "mapping";
            std::cout << "[slam_launcher] запуск в режиме картографирования" << std::endl;
        } else if (mode == LOCALIZATION) {
            m_slamLaunchFile = "localization_launch.py";
            config["mode"] = "localization";
            std::cout << "[slam_launcher] запуск в режиме локализации, текущая позиция: "
                      << x << " " << y << " " << yaw << std::endl;
        }
        config["map_file_name"] = mahaon::map_dir + "map";
        config["map_start_pose"] = std::vector<float>{x, y, yaw};
        config["map_start_pose"].SetStyle(YAML::EmitterStyle::Flow);
        std::ofstream fout(mahaon::map_dir + "mapper_params.yaml");
        fout << mapper_params;

        boost::asio::co_spawn(m_ioContext, runSlam(), boost::asio::detached);
    } catch(const std::exception& e) {
        std::cout << "[slam_launcher] файл конфигурации маппера не найден" << std::endl;
    }
}

void SlamLauncher::finish() {
    if (m_running) {
        if (m_process) {
            m_process->interrupt();
            std::cout << "[slam_launcher] попытка завершения процесса" << std::endl;
        }
    }
}

void SlamLauncher::shutdown() {
    // if (m_process && m_process->running()) {
    //     m_process->request_exit();
    //     // m_process->wait();
    // }
    finish();
}

boost::asio::awaitable<void> SlamLauncher::runSlam() {
    try {
        auto executor = co_await boost::asio::this_coro::executor;
        boost::asio::readable_pipe out_pipe(executor);
        m_pipe = &out_pipe;
        boost::process::v2::process process(executor, "/opt/ros/jazzy/bin/ros2",
                                            {"launch", "slam_toolbox", m_slamLaunchFile,
                                             "slam_params_file:=" + mahaon::map_dir + "mapper_params.yaml"},
                                            boost::process::v2::process_stdio{ .in = nullptr, .out = out_pipe, .err = nullptr});
        m_process = &process;
        m_pid = process.id();
        // std::cout << "[slam_launcher] pid: " << process.id() << std::endl;
        m_running = true;
        process.async_wait([this](boost::process::v2::error_code error_code, int exit_code) {
            std::cout << "[slam_launcher] error code: " << error_code << "; exit code: " << exit_code << std::endl;
            // m_process = nullptr;
        });
        char buffer[1024];
        try {
            for (;;) {
                size_t n = co_await out_pipe.async_read_some(boost::asio::buffer(buffer), boost::asio::use_awaitable);
                if (n) std::cout.write(buffer, n);
            }
        } catch (const std::exception& e) {
        }
    } catch (const std::exception& e) {
        std::cout << "[slam_launcher] ros2 не выполнен" << std::endl;
    }
    m_running = false;
    std::cout << "[slam_launcher] узел завершён" << std::endl;
}
