#include "SearchEngineApp.hpp"
#include "network/TcpServer.hpp"

#ifdef _WIN32
#include <windows.h>
#endif

#include <chrono>
#include <iostream>
#include <nlohmann/json.hpp>
#include <vector>
#include <csignal>

namespace
{
    searcher::TcpServer *gServer = nullptr;

    void handleSignal(int)
    {
        if (gServer != nullptr)
        {
            gServer->stop();
        }
    }
}

int main(int argc, char *argv[])
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    uint16_t port = 8080;
    if (argc > 1)
    {
        try
        {
            port = static_cast<uint16_t>(std::stoi(argv[1]));
        }
        catch (const std::exception &)
        {
            std::cerr << "Invalid port argument, using default 8080\n";
        }
    }

    std::cout << "=== Searcher Backend (C++) ===\n";
#ifdef _WIN32
    std::cout << "Platform: Windows\n";
#elif defined(__APPLE__)
    std::cout << "Platform: macOS\n";
#else
    std::cout << "Platform: Linux/POSIX\n";
#endif
    std::cout << "Port: 127.0.0.1:" << port << " (Press Ctrl+C to exit)\n";

    try
    {
        searcher::SearchEngineApp app("index.dat");
        app.startAutoRefresh(std::chrono::seconds(5));
        std::cout << "Auto-refresh: enabled (every 5s)\n";
        searcher::TcpServer server(port);

        gServer = &server;
        std::signal(SIGINT, handleSignal);

        server.start([&app](const std::string &rawJson)
                     { return app.handleJsonRequest(rawJson); });

        gServer = nullptr;
    }
    catch (const std::exception &ex)
    {
        std::cerr << "[Fatal] " << ex.what() << '\n';
        return 1;
    }

    std::cout << "Server stopped cleanly.\n";
    return 0;
}
