#include "TCPServer.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace {
#ifdef _WIN32
constexpr SocketHandle invalidSocket = static_cast<SocketHandle>(INVALID_SOCKET);
#else
constexpr SocketHandle invalidSocket = -1;
#endif

bool sendAll(SocketHandle socket, const std::string& data) {
    const char* buffer = data.data();
    std::size_t total = 0;
    while (total < data.size()) {
#ifdef _WIN32
        const int sent = send(socket, buffer + total, static_cast<int>(data.size() - total), 0);
#else
        const ssize_t sent = send(socket, buffer + total, data.size() - total, 0);
#endif
        if (sent <= 0) {
            return false;
        }
        total += static_cast<std::size_t>(sent);
    }
    return true;
}

std::string trimCarriageReturn(std::string value) {
    if (!value.empty() && value.back() == '\r') {
        value.pop_back();
    }
    return value;
}

bool parseIpv4(const std::string& host, in_addr& address) {
#ifdef _WIN32
    address.s_addr = inet_addr(host.c_str());
    return address.s_addr != INADDR_NONE || host == "255.255.255.255";
#else
    return inet_pton(AF_INET, host.c_str(), &address) > 0;
#endif
}
}

TCPServer::TCPServer(std::string host, std::uint16_t port, KVStore& store, std::size_t workers)
    : host_(std::move(host)),
      port_(port),
      store_(store),
      pool_(workers),
      running_(false),
      serverSocket_(invalidSocket) {
    if (!initializeSockets()) {
        throw std::runtime_error("failed to initialize socket subsystem");
    }
}

TCPServer::~TCPServer() {
    stop();
    cleanupSockets();
}

void TCPServer::run() {
    serverSocket_ = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket_ == invalidSocket) {
        throw std::runtime_error("failed to create server socket");
    }

    int reuse = 1;
    setsockopt(serverSocket_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuse), sizeof(reuse));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port_);
    if (!parseIpv4(host_, address.sin_addr)) {
        closeSocket(serverSocket_);
        throw std::runtime_error("invalid host address");
    }

    if (bind(serverSocket_, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        closeSocket(serverSocket_);
        throw std::runtime_error("failed to bind server socket");
    }

    if (listen(serverSocket_, SOMAXCONN) < 0) {
        closeSocket(serverSocket_);
        throw std::runtime_error("failed to listen on server socket");
    }

    running_ = true;
    std::cout << "KV server listening on " << host_ << ':' << port_ << '\n';

    while (running_) {
        sockaddr_in clientAddress{};
#ifdef _WIN32
        int clientLength = sizeof(clientAddress);
#else
        socklen_t clientLength = sizeof(clientAddress);
#endif
        SocketHandle client = accept(serverSocket_, reinterpret_cast<sockaddr*>(&clientAddress), &clientLength);
        if (client == invalidSocket) {
            if (running_) {
                std::cerr << "accept failed\n";
            }
            continue;
        }

        pool_.enqueue([this, client] { handleClient(client); });
    }
}

void TCPServer::stop() {
    running_ = false;
    if (serverSocket_ != invalidSocket) {
        closeSocket(serverSocket_);
        serverSocket_ = invalidSocket;
    }
}

bool TCPServer::initializeSockets() {
#ifdef _WIN32
    WSADATA data{};
    return WSAStartup(MAKEWORD(2, 2), &data) == 0;
#else
    return true;
#endif
}

void TCPServer::cleanupSockets() {
#ifdef _WIN32
    WSACleanup();
#endif
}

void TCPServer::closeSocket(SocketHandle socket) {
#ifdef _WIN32
    closesocket(socket);
#else
    close(socket);
#endif
}

void TCPServer::handleClient(SocketHandle client) {
    std::string pending;
    std::vector<char> buffer(4096);

    while (running_) {
#ifdef _WIN32
        const int received = recv(client, buffer.data(), static_cast<int>(buffer.size()), 0);
#else
        const ssize_t received = recv(client, buffer.data(), buffer.size(), 0);
#endif
        if (received <= 0) {
            break;
        }

        pending.append(buffer.data(), static_cast<std::size_t>(received));
        std::size_t newline = std::string::npos;
        std::string responses;
        while ((newline = pending.find('\n')) != std::string::npos) {
            const std::string line = trimCarriageReturn(pending.substr(0, newline));
            pending.erase(0, newline + 1);
            responses += processCommand(line);
            responses += '\n';
            if (line == "QUIT") {
                if (!responses.empty()) {
                    sendAll(client, responses);
                }
                closeSocket(client);
                return;
            }
        }

        if (!responses.empty() && !sendAll(client, responses)) {
            closeSocket(client);
            return;
        }
    }

    closeSocket(client);
}

std::string TCPServer::processCommand(const std::string& line) {
    std::istringstream in(line);
    std::string command;
    std::string key;
    in >> command;
    std::transform(command.begin(), command.end(), command.begin(), [](unsigned char ch) {
        return static_cast<char>(std::toupper(ch));
    });

    if (command == "PING") {
        return "PONG";
    }
    if (command == "QUIT") {
        return "OK";
    }
    if (command == "SIZE") {
        return "VALUE " + std::to_string(store_.size());
    }
    if (command == "GET") {
        if (!(in >> key)) {
            return "ERROR missing key";
        }
        std::string value;
        return store_.get(key, value) ? "VALUE " + value : "NOT_FOUND";
    }
    if (command == "DEL") {
        if (!(in >> key)) {
            return "ERROR missing key";
        }
        return store_.erase(key) ? "OK" : "NOT_FOUND";
    }
    if (command == "PUT") {
        if (!(in >> key)) {
            return "ERROR missing key";
        }
        std::string value;
        std::getline(in, value);
        if (!value.empty() && value.front() == ' ') {
            value.erase(value.begin());
        }
        if (value.empty()) {
            return "ERROR missing value";
        }
        return store_.put(key, value) ? "OK" : "ERROR invalid key";
    }

    return "ERROR unknown command";
}
