#include "mahaon/webserver.h"
#include <iostream>

WebServer::WebServer(boost::asio::io_context &io_context, uint16_t port)
    : m_ioContext(io_context)
    , m_acceptor(nullptr)
    , m_messageReceivedCallback([](std::vector<uint8_t>&&){})
{
    net::co_spawn(io_context, do_listen(tcp::endpoint(tcp::v4(), port)), net::detached);
}

void WebServer::shutdown() {
    boost::system::error_code error_code;
    if (m_acceptor) m_acceptor->close(error_code);
    for (auto &session : m_apiSessions) {
        session->close();
    }
    for (auto &session : m_cameraSessions) {
        session->close();
    }
    for (auto &session : m_twsSessions) {
        session->close();
    }
    // std::cout << "server shutdown " << m_acceptor << std::endl;
}

void WebServer::onMessageReceived(const std::function<void (std::vector<uint8_t> &&)> &callback) {
    m_messageReceivedCallback = callback;
}

net::awaitable<void> WebServer::do_listen(tcp::endpoint endpoint) {
    auto executor = co_await net::this_coro::executor;
    auto acceptor = tcp::acceptor(executor, endpoint);
    m_acceptor = &acceptor;

    for (;;) {
        // Ждем нового TCP-клиента
        tcp::socket socket = co_await acceptor.async_accept(net::use_awaitable);
        std::cout << "[WebServer] new connection" << std::endl;

        // beast::flat_buffer buffer;
        // http::request<http::empty_body> request;
        // std::cout << "[WebServerSession] start" << std::endl;
        // co_await http::async_read(socket, buffer, request, boost::asio::use_awaitable);
        // std::string uri = std::string(request.target());
        // std::cout << "[WebServerSession] uri: " << uri << std::endl;

        auto session = std::make_shared<WebServerSession>(std::move(socket));
        // m_cameraSessions.insert(session);
        // session_list.push_back(session);
        co_await session->start();

        if (session->uri() == "/api") {
            session->on_close([this](const std::shared_ptr<WebServerSession> &socket) {
                boost::asio::post(m_ioContext, [socket = std::move(socket), this] {
                    m_apiSessions.erase(socket);
                    std::cout << "[WebServer] api sessions size: " << m_apiSessions.size() << std::endl;
                });
            });
            session->onMessageReceived(m_messageReceivedCallback);
            // session->onMessageReceived([](std::vector<uint8_t>&&) { std::cout << "msg received" << std::endl; });
            m_apiSessions.insert(session);
            std::cout << "[WebServer] api sessions size: " << m_apiSessions.size() << std::endl;
        } else if (session->uri() == "/camera") {
            session->on_close([this](const std::shared_ptr<WebServerSession> &socket) {
                boost::asio::post(m_ioContext, [socket = std::move(socket), this] {
                    m_cameraSessions.erase(socket);
                    std::cout << "[WebServer] camera sessions size: " << m_cameraSessions.size() << std::endl;
                });
            });
            m_cameraSessions.insert(session);
            std::cout << "[WebServer] camera sessions size: " << m_cameraSessions.size() << std::endl;
        } else if (session->uri() == "/tws") {
            session->on_close([this](const std::shared_ptr<WebServerSession> &socket) {
                boost::asio::post(m_ioContext, [socket = std::move(socket), this] {
                    m_twsSessions.erase(socket);
                    std::cout << "[WebServer] tws sessions size: " << m_twsSessions.size() << std::endl;
                });
            });
            m_twsSessions.insert(session);
            std::cout << "[WebServer] tws sessions size: " << m_twsSessions.size() << std::endl;
        } else {
            std::cout << "[WebServer] неизвестный uri" << std::endl;
            session->close();
        }
    }
    m_acceptor = nullptr;
}

// void WebServer::remove_session(const std::shared_ptr<WebServerSession> &socket) {
//     m_sessions.erase(socket);
//     std::cout << "Сессий осталось: " << m_sessions.size() << std::endl;
// }
/*
net::awaitable<void> WebServer::do_session(websocket::stream<beast::tcp_stream> stream) {
    // Настраиваем таймауты, рекомендованные для сервера
    stream.set_option(websocket::stream_base::timeout::suggested(beast::role_type::server));

    // Выполняем рукопожатие (handshake)
    co_await stream.async_accept(net::use_awaitable);

    beast::flat_buffer buffer;
    for (;;) {
        // Асинхронно читаем сообщение
        co_await stream.async_read(buffer, net::use_awaitable);

        std::string msg = beast::buffers_to_string(buffer.data());
        std::cout << "Message received: " << msg << std::endl;

        buffer.consume(buffer.size()); // Очищаем буфер для следующего сообщения
    }
}
*/
