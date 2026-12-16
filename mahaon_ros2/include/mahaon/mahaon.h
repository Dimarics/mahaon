#ifndef MAHAON_H
#define MAHAON_H

#pragma once

#include <yaml-cpp/yaml.h>
#include <chrono>
#include <boost/asio/io_context.hpp>
#include <boost/asio/post.hpp>
#include <iostream>

namespace mahaon
{
    extern std::string package_dir;
    extern std::string map_dir;
    extern YAML::Node params;
    extern void setup();

    template<typename Func, typename Cond>
    void async_wait(boost::asio::io_context &io_context, const Func &func, const Cond &cond, uint32_t timeout_ms,
                    std::chrono::steady_clock::time_point timepoint = std::chrono::steady_clock::now()) {
        if (cond()) {
            func();
        } else if (std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - timepoint).count()
                > timeout_ms) {
            std::cout << "[mahaon] async_wait timeout" << std::endl;
        } else {
            boost::asio::post(io_context, [&io_context, func, cond, timeout_ms, timepoint] {
                async_wait(io_context, func, cond, timeout_ms, timepoint);
            });
        }
    }
};

#endif // MAHAON_H
