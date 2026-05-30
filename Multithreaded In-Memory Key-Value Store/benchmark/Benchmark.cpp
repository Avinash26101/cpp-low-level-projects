#include <atomic>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <random>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
using SocketHandle = SOCKET;
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using SocketHandle = int;
#endif

namespace {
#ifdef _WIN32
constexpr SocketHandle invalidSocket = INVALID_SOCKET;
#else
constexpr SocketHandle invalidSocket = -1;
#endif

bool initializeSockets() {
#ifdef _WIN32
    WSADATA data{};
    return WSAStartup(MAKEWORD(2, 2), &data) == 0;
#else
    return true;
#endif
}

void cleanupSockets() {
#ifdef _WIN32
    WSACleanup();
#endif
}

void closeSocket(SocketHandle socket) {
#ifdef _WIN32
    closesocket(socket);
#else
    close(socket);
#endif
}

bool sendAll(SocketHandle socket, const std::string& data) {
    std::size_t total = 0;
    while (total < data.size()) {
#ifdef _WIN32
        int sent = send(socket, data.data() + total, static_cast<int>(data.size() - total), 0);
#else
        ssize_t sent = send(socket, data.data() + total, data.size() - total, 0);
#endif
        if (sent <= 0) {
            return false;
        }
        total += static_cast<std::size_t>(sent);
    }
    return true;
}

bool consumeResponses(SocketHandle socket, int expected, std::string& pending, int& good, int& bad) {
    std::vector<char> buffer(65536);
    int seen = 0;

    while (seen < expected) {
#ifdef _WIN32
        int received = recv(socket, buffer.data(), static_cast<int>(buffer.size()), 0);
#else
        ssize_t received = recv(socket, buffer.data(), buffer.size(), 0);
#endif
        if (received <= 0) {
            return false;
        }

        pending.append(buffer.data(), static_cast<std::size_t>(received));
        std::size_t newline = std::string::npos;
        while (seen < expected && (newline = pending.find('\n')) != std::string::npos) {
            std::string response = pending.substr(0, newline);
            pending.erase(0, newline + 1);
            if (!response.empty() && response.back() == '\r') {
                response.pop_back();
            }

            if (response.rfind("OK", 0) == 0 || response.rfind("VALUE", 0) == 0 || response == "NOT_FOUND") {
                ++good;
            } else {
                ++bad;
            }
            ++seen;
        }
    }

    return true;
}

SocketHandle connectToServer(const std::string& host, std::uint16_t port) {
    SocketHandle socketHandle = socket(AF_INET, SOCK_STREAM, 0);
    if (socketHandle == invalidSocket) {
        return invalidSocket;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
#ifdef _WIN32
    address.sin_addr.s_addr = inet_addr(host.c_str());
    if (address.sin_addr.s_addr == INADDR_NONE && host != "255.255.255.255") {
#else
    if (inet_pton(AF_INET, host.c_str(), &address.sin_addr) <= 0) {
#endif
        closeSocket(socketHandle);
        return invalidSocket;
    }

    if (connect(socketHandle, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        closeSocket(socketHandle);
        return invalidSocket;
    }
    return socketHandle;
}
}

int main(int argc, char** argv) {
    const std::string host = argc > 1 ? argv[1] : "127.0.0.1";
    const std::uint16_t port = argc > 2 ? static_cast<std::uint16_t>(std::stoi(argv[2])) : 6379;
    const int clients = argc > 3 ? std::stoi(argv[3]) : 8;
    const int operationsPerClient = argc > 4 ? std::stoi(argv[4]) : 10000;
    const int pipelineDepth = argc > 5 ? std::stoi(argv[5]) : 256;
    const int getPercent = argc > 6 ? std::stoi(argv[6]) : 50;

    if (!initializeSockets()) {
        std::cerr << "failed to initialize socket subsystem\n";
        return 1;
    }

    std::atomic<int> successes{0};
    std::atomic<int> failures{0};
    auto start = std::chrono::steady_clock::now();

    std::vector<std::thread> threads;
    threads.reserve(static_cast<std::size_t>(clients));
    for (int id = 0; id < clients; ++id) {
        threads.emplace_back([&, id] {
            SocketHandle socket = connectToServer(host, port);
            if (socket == invalidSocket) {
                failures += operationsPerClient;
                return;
            }

            std::mt19937 rng(static_cast<unsigned int>(id + 1));
            std::uniform_int_distribution<int> opDist(0, 99);
            std::uniform_int_distribution<int> keyDist(0, 9999);
            std::string pendingResponses;

            for (int i = 0; i < operationsPerClient;) {
                const int batchSize = std::min(pipelineDepth, operationsPerClient - i);
                std::string batch;
                batch.reserve(static_cast<std::size_t>(batchSize) * 32);

                for (int j = 0; j < batchSize; ++j, ++i) {
                    const int keyId = keyDist(rng);
                    const int op = opDist(rng);
                    if (op < getPercent) {
                        batch += "GET key" + std::to_string(keyId) + "\n";
                    } else {
                        batch += "PUT key" + std::to_string(keyId) + " value-" + std::to_string(id) + "-" + std::to_string(i) + "\n";
                    }
                }

                int good = 0;
                int bad = 0;
                if (sendAll(socket, batch) && consumeResponses(socket, batchSize, pendingResponses, good, bad)) {
                    successes += good;
                    failures += bad;
                } else {
                    failures += batchSize;
                    break;
                }
            }

            sendAll(socket, "QUIT\n");
            closeSocket(socket);
        });
    }

    for (auto& thread : threads) {
        thread.join();
    }

    auto end = std::chrono::steady_clock::now();
    const double seconds = std::chrono::duration<double>(end - start).count();
    const int total = successes.load() + failures.load();

    std::cout << "operations: " << total << '\n';
    std::cout << "clients: " << clients << '\n';
    std::cout << "pipeline_depth: " << pipelineDepth << '\n';
    std::cout << "get_percent: " << getPercent << '\n';
    std::cout << "successes: " << successes.load() << '\n';
    std::cout << "failures: " << failures.load() << '\n';
    std::cout << "seconds: " << seconds << '\n';
    std::cout << "throughput_ops_sec: " << (seconds > 0.0 ? total / seconds : 0.0) << '\n';

    cleanupSockets();
    return failures.load() == 0 ? 0 : 2;
}
