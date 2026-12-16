#ifndef SLAMLAUNCHER_H
#define SLAMLAUNCHER_H

#include <boost/asio/io_context.hpp>
#include <boost/asio/awaitable.hpp>
#include <boost/process/v2/process.hpp>
#include <boost/asio/readable_pipe.hpp>

class SlamLauncher
{
public:
    enum Mode {
        MAPPING,
        LOCALIZATION
    };
    SlamLauncher(boost::asio::io_context &io_context);
    void start(Mode mode, float x = 0.001f, float y = 0.001f, float yaw = 0.001f);
    void finish();
    void shutdown();
    // inline bool running() const { return (m_process && m_process->running()); }
    inline bool running() const { return m_running; }

private:
    bool m_running;
    pid_t m_pid;
    std::string m_slamLaunchFile;
    boost::asio::io_context &m_ioContext;
    boost::process::v2::process *m_process;
    boost::asio::readable_pipe *m_pipe;

    boost::asio::awaitable<void> runSlam();
};

#endif // SLAMLAUNCHER_H
