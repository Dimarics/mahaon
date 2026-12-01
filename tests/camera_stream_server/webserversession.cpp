#include "mahaon/webserversession.h"
#include <iostream>

// WebServerSession::WebServerSession(tcp::socket&& socket, const http::request<http::empty_body> &request)
WebServerSession::WebServerSession(tcp::socket&& socket)
    : m_isWriting(false)
    , m_socket(std::move(socket))
    // , m_request(request)
    , m_onCloseCallback([](const std::shared_ptr<WebServerSession> session){ session->close(); })
    , m_messageReceivedCallback([](std::vector<uint8_t>&&){})
{
}

// WebServerSession::~WebServerSession() {
//     std::cout << "[WebServerSession] delete" << std::endl;
// }

void WebServerSession::run() {
    net::co_spawn(m_socket.get_executor(), [self = shared_from_this()]()->net::awaitable<void> {
        beast::flat_buffer buffer;
        http::request<http::empty_body> request;
        try {
            co_await http::async_read(self->m_socket, buffer, request, net::use_awaitable);
            std::string uri = std::string(request.target());
            std::cout << "[WebServerSession] uri: " << uri << std::endl;
            self->m_stream = std::make_shared<websocket::stream<beast::tcp_stream>>(std::move(self->m_socket));
            self->m_stream->text(false);
        } catch (const std::exception& e) {
            std::cout << "[WebServerSession] read uri error: " << std::endl;
            self->m_onCloseCallback(self);
        }

        try {
            self->m_stream->set_option(websocket::stream_base::timeout::suggested(beast::role_type::server));
            co_await self->m_stream->async_accept(request, net::use_awaitable);
            net::co_spawn(self->m_stream->get_executor(), self->read_loop(), net::detached);
            std::cout << "[WebServerSession] start read" << std::endl;
        } catch (const std::exception& e) {
            std::cout << "[WebServerSession] handshake failed" << std::endl;
            self->m_onCloseCallback(self);
        }
    }, net::detached);
}

net::awaitable<void> WebServerSession::start() {
    http::request<http::empty_body> request;
    try {
        beast::flat_buffer buffer;
        co_await http::async_read(m_socket, buffer, request, net::use_awaitable);
        m_uri = std::string(request.target());
        std::cout << "[WebServerSession] uri: " << m_uri << std::endl;
        m_stream = std::make_shared<websocket::stream<beast::tcp_stream>>(std::move(m_socket));
        m_stream->text(false);
    } catch (const std::exception& e) {
        std::cout << "[WebServerSession] read uri error: " << std::endl;
        m_onCloseCallback(shared_from_this());
    }

    try {
        m_stream->set_option(websocket::stream_base::timeout::suggested(beast::role_type::server));
        co_await m_stream->async_accept(request, net::use_awaitable);
        net::co_spawn(m_stream->get_executor(), read_loop(), net::detached);
        // std::cout << "[WebServerSession] start read" << std::endl;
    } catch (const std::exception& e) {
        std::cout << "[WebServerSession] handshake failed" << std::endl;
        m_onCloseCallback(shared_from_this());
    }
}

// void WebServerSession::send(beast::flat_buffer data) {
//     m_queue.push(std::move(data));
//     if (!m_isWriting) {
//         m_isWriting = true;
//         net::co_spawn(m_stream.get_executor(), write_loop(), net::detached);
//     }
// }

void WebServerSession::send(std::vector<uint8_t> data) {
    m_queue.push(std::move(data));
    if (!m_isWriting) {
        m_isWriting = true;
        net::co_spawn(m_stream->get_executor(), do_write(), net::detached);
    }
}

void WebServerSession::close() {
    if (!m_stream->is_open()) return;
    m_stream->async_close(websocket::close_code::normal, net::detached);
}

void WebServerSession::on_close(const std::function<void (const std::shared_ptr<WebServerSession>&)> &callback) {
    m_onCloseCallback = callback;
}

void WebServerSession::onMessageReceived(const std::function<void (std::vector<uint8_t> &&)> &callback) {
    m_messageReceivedCallback = callback;
}

net::awaitable<void> WebServerSession::read_loop() {
    beast::flat_buffer buffer;
    try {
        for (;;) {
            co_await m_stream->async_read(buffer, net::use_awaitable);
            // std::cout << "[WebServerSession] msg size: " << buffer.data().size() << std::endl;

            const uint8_t *buf_ptr = static_cast<const uint8_t*>(buffer.data().data());
            std::vector<uint8_t> msg(buf_ptr, buf_ptr + buffer.data().size());
            m_messageReceivedCallback(std::move(msg));

            buffer.consume(buffer.size());
        }
    } catch (const std::exception& e) {
        std::cout << "[WebServerSession] session finished: " << e.what() << std::endl;
        m_onCloseCallback(shared_from_this());
        // shared_from_this();
    }
}

net::awaitable<void> WebServerSession::do_write() {
    try {
        while (!m_queue.empty()) {
            std::vector<uint8_t> msg = std::move(m_queue.front());

            // std::cout << "msg: ";
            // for (auto &byte : msg) std::cout << byte;
            // std::cout << std::endl;

            co_await m_stream->async_write(net::buffer(msg), net::use_awaitable);
            // std::cout << "отправлено, в очереди: " << m_queue.size() << std::endl;
            m_queue.pop();
        }
        m_isWriting = false;
    } catch (const std::exception& e) {
        std::cout << "[WebServerSession] write failed" << std::endl;
        // on_close(shared_from_this());
    }
}
