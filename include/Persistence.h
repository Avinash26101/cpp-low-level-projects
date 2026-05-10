#pragma once

#include <mutex>
#include <string>

class KVStore;

class Persistence {
public:
    explicit Persistence(std::string path);

    void appendPut(const std::string& key, const std::string& value);
    void appendDelete(const std::string& key);
    void load(KVStore& store);

private:
    static std::string encode(const std::string& value);
    static std::string decode(const std::string& value);

    std::string path_;
    std::mutex mutex_;
};
