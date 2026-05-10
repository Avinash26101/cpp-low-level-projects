#pragma once

#include "KVStore.h"
#include "ThreadPool.h"

#include <atomic>
#include <cstdint>
#include <string>

#ifdef _WIN32
using SocketHandle = uintptr_t;
#else
using SocketHandle = int;
#endif

class TCPServer {
public:
    TCPServer(std::string host, std::uint16_t port, KVStore& store, std::size_t workers);
    ~TCPServer();

    TCPServer(const TCPServer&) = delete;
    TCPServer& operator=(const TCPServer&) = delete;

    void run();
    void stop();

private:
    static bool initializeSockets();
    static void cleanupSockets();
    static void closeSocket(SocketHandle socket);

    void handleClient(SocketHandle client);
    std::string processCommand(const std::string& line);

    std::string host_;
    std::uint16_t port_;
    KVStore& store_;
    ThreadPool pool_;
    std::atomic<bool> running_;
    SocketHandle serverSocket_;
};
