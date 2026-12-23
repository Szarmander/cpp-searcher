#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <string>

#ifdef _WIN32
#include <winsock2.h>
#endif

namespace searcher {

class TcpServer {
public:
    using RequestHandler = std::function<std::string(const std::string&)>;

    explicit TcpServer(uint16_t port);
    ~TcpServer();

    TcpServer(const TcpServer&) = delete;
    TcpServer& operator=(const TcpServer&) = delete;

    void start(const RequestHandler &handler);
    void stop();

private:
#ifdef _WIN32
    using SocketHandle = SOCKET;
    static constexpr SocketHandle kInvalidSocket = INVALID_SOCKET;
    bool wsaInitialized_ = false;
#else
    using SocketHandle = int;
    static constexpr SocketHandle kInvalidSocket = -1;
#endif

    static void closeSocket(SocketHandle sock);
    static bool sendAll(SocketHandle sock, const std::string &data);
    void handleClient(SocketHandle clientSock, const RequestHandler &handler);

    uint16_t port_;
    SocketHandle serverSocket_ = kInvalidSocket;
    std::atomic<bool> running_{false};
};
}