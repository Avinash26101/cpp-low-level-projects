#pragma once

#include <cstddef>
#include <list>
#include <mutex>
#include <string>
#include <unordered_map>

class Persistence;

class KVStore {
public:
    explicit KVStore(std::size_t capacity, Persistence* persistence = nullptr);

    bool put(const std::string& key, const std::string& value, bool persist = true);
    bool get(const std::string& key, std::string& value);
    bool erase(const std::string& key, bool persist = true);
    std::size_t size() const;
    std::size_t capacity() const;

private:
    struct Entry {
        std::string value;
        std::list<std::string>::iterator lruIt;
    };

    void touch(std::unordered_map<std::string, Entry>::iterator it);
    void evictIfNeeded();

    std::size_t capacity_;
    Persistence* persistence_;
    mutable std::mutex mutex_;
    std::list<std::string> lru_;
    std::unordered_map<std::string, Entry> data_;
};
