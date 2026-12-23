#include "network/TcpServer.hpp"

#include <iostream>
#include <stdexcept>

#ifdef _WIN32
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <csignal>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace searcher {

TcpServer::TcpServer(uint16_t port) : port_(port) {
#ifdef _WIN32
    WSADATA wsaData{};
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        throw std::runtime_error("WSAStartup failed");
    }
    wsaInitialized_ = true;
#else
    std::signal(SIGPIPE, SIG_IGN);
#endif
};

TcpServer::~TcpServer() {
    stop();
#ifdef _WIN32
    if (wsaInitialized_) {
        WSACleanup();
    }
#endif
}

void TcpServer::closeSocket(SocketHandle sock) {
    if(sock == kInvalidSocket) {
        return;
    }
#ifdef _WIN32
    closesocket(sock);
#else
    close(sock);
#endif
}

bool TcpServer::sendAll(SocketHandle sock, const std::string &data)
{
    size_t totalSent = 0;
    while (totalSent < data.size())
    {
#ifdef _WIN32
        int remaining = static_cast<int>(data.size() - totalSent);
        int sent = send(sock, data.data() + totalSent, remaining, 0);
#else
        ssize_t sent = send(sock, data.data() + totalSent, data.size() - totalSent, 0);
#endif
        if (sent <= 0)
        {
            return false;
        }
        totalSent += static_cast<size_t>(sent);
    }
    return true;
}

void TcpServer::handleClient(SocketHandle clientSock, const RequestHandler &handler) {
    std::string buffer;
    char chunk[4096];

    while(true){
#ifdef _WIN32
        int bytesRead = recv(clientSock, chunk, sizeof(chunk), 0);
#else
        ssize_t bytesRead = recv(clientSock, chunk, sizeof(chunk), 0);
#endif
        if(bytesRead <= 0) {
            break;
        }

        buffer.append(chunk, static_cast<size_t>(bytesRead));

        size_t newlinePos = std::string::npos;
        while((newlinePos = buffer.find('\n')) != std::string::npos) {
            std::string line = buffer.substr(0, newlinePos);
            buffer.erase(0, newlinePos + 1);

            if(!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            if(line.empty()) {
                continue;
            }

            std::string response = handler(line);
            response.push_back('\n');
            if(!sendAll(clientSock, response)) {
                closeSocket(clientSock);
                return;
            }
        }
    }

    closeSocket(clientSock);
}

void TcpServer::start(const RequestHandler &handler) {
    serverSocket_ = socket(AF_INET, SOCK_STREAM, 0);
    if(serverSocket_ == kInvalidSocket) {
        throw std::runtime_error("Failed to create TCP Socket");
    }

    int opt = 1;
    setsockopt(serverSocket_, SOL_SOCKET, SO_REUSEADDR,
        reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port_);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if (bind(serverSocket_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        closeSocket(serverSocket_);
        serverSocket_ = kInvalidSocket;
        throw std::runtime_error("Failed to bind to 127.0.0.1:" + std::to_string(port_));
    }

    if (listen(serverSocket_, 16) != 0) {
        closeSocket(serverSocket_);
        serverSocket_ = kInvalidSocket;
        throw std::runtime_error("Failed to listen on port " + std::to_string(port_));
    }

    running_ = true;
    std::cout << "[TcpServer] Listening on 127.0.0.1:" << port_ << '\n';

    while(running_) {
        sockaddr_in clientAddr{};
#ifdef _WIN32
        int clientLen = sizeof(clientAddr);
#else
        socklen_t clientLen = sizeof(clientAddr);
#endif

        SocketHandle clientSock = 
            accept(serverSocket_, reinterpret_cast<sockaddr *>(&clientAddr), &clientLen);

        if(clientSock == kInvalidSocket) {
            if(!running_) {
                break;
            }
            continue;
        }

        handleClient(clientSock, handler);
    }
}


void TcpServer::stop() {
    running_ = false;
    if(serverSocket_ != kInvalidSocket) {
#ifdef _WIN32
        shutdown(serverSocket_, SD_BOTH);
#else
        shutdown(serverSocket_, SHUT_RDWR);
#endif
        closeSocket(serverSocket_);
        serverSocket_ = kInvalidSocket;
    }
}


}