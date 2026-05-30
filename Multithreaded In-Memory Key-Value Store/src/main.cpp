#include "KVStore.h"
#include "Persistence.h"
#include "TCPServer.h"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    const std::uint16_t port = argc > 1 ? static_cast<std::uint16_t>(std::stoi(argv[1])) : 6379;
    const std::size_t workers = argc > 2 ? static_cast<std::size_t>(std::stoull(argv[2])) : 4;
    const std::size_t capacity = argc > 3 ? static_cast<std::size_t>(std::stoull(argv[3])) : 10000;
    const std::string persistencePath = argc > 4 ? argv[4] : "data.aof";
    const std::size_t shards = argc > 5 ? static_cast<std::size_t>(std::stoull(argv[5])) : 64;

    try {
        const bool persistenceEnabled = persistencePath != "off" && persistencePath != "none" && persistencePath != "-";
        Persistence persistence(persistencePath);
        KVStore store(capacity, persistenceEnabled ? &persistence : nullptr, shards);
        if (persistenceEnabled) {
            persistence.load(store);
        }

        TCPServer server("0.0.0.0", port, store, workers);
        server.run();
    } catch (const std::exception& ex) {
        std::cerr << "fatal: " << ex.what() << '\n';
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
