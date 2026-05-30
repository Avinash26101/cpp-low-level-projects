#pragma once

#include <cstddef>
#include <list>
#include <memory>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>

class Persistence;

class KVStore {
public:
    explicit KVStore(std::size_t capacity, Persistence* persistence = nullptr, std::size_t shardCount = 64);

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

    struct Shard {
        mutable std::shared_mutex mutex;
        std::list<std::string> lru;
        std::unordered_map<std::string, Entry> data;
    };

    Shard& shardFor(const std::string& key);
    const Shard& shardFor(const std::string& key) const;
    void touch(Shard& shard, std::unordered_map<std::string, Entry>::iterator it);
    void evictIfNeeded(Shard& shard);

    std::size_t capacity_;
    std::size_t perShardCapacity_;
    Persistence* persistence_;
    std::vector<std::unique_ptr<Shard>> shards_;
};
