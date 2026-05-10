#include "Persistence.h"

#include "KVStore.h"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

Persistence::Persistence(std::string path) : path_(std::move(path)) {}

void Persistence::appendPut(const std::string& key, const std::string& value) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::ofstream out(path_, std::ios::app);
    out << "PUT " << encode(key) << ' ' << encode(value) << '\n';
}

void Persistence::appendDelete(const std::string& key) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::ofstream out(path_, std::ios::app);
    out << "DEL " << encode(key) << '\n';
}

void Persistence::load(KVStore& store) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::ifstream in(path_);
    if (!in) {
        return;
    }

    std::string op;
    std::string key;
    std::string value;
    while (in >> op >> key) {
        if (op == "PUT" && in >> value) {
            store.put(decode(key), decode(value), false);
        } else if (op == "DEL") {
            store.erase(decode(key), false);
        }
    }
}

std::string Persistence::encode(const std::string& value) {
    std::ostringstream out;
    for (unsigned char ch : value) {
        if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
            (ch >= '0' && ch <= '9') || ch == '-' || ch == '_' || ch == '.') {
            out << ch;
        } else {
            out << '%' << std::uppercase << std::hex << std::setw(2)
                << std::setfill('0') << static_cast<int>(ch) << std::nouppercase
                << std::dec;
        }
    }
    return out.str();
}

std::string Persistence::decode(const std::string& value) {
    std::string result;
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '%' && i + 2 < value.size()) {
            const std::string hex = value.substr(i + 1, 2);
            try {
                const char decoded = static_cast<char>(std::stoi(hex, nullptr, 16));
                result.push_back(decoded);
            } catch (const std::exception&) {
                result.push_back(value[i]);
            }
            i += 2;
        } else {
            result.push_back(value[i]);
        }
    }
    return result;
}
