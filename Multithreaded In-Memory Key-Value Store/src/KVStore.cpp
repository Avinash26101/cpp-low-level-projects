#include "KVStore.h"

#include "Persistence.h"

#include <mutex>
#include <stdexcept>

KVStore::KVStore(std::size_t capacity, Persistence* persistence, std::size_t shardCount)
    : capacity_(capacity),
      perShardCapacity_((capacity + shardCount - 1) / shardCount),
      persistence_(persistence) {
    if (capacity_ == 0) {
        throw std::invalid_argument("KVStore capacity must be greater than zero");
    }
    if (shardCount == 0) {
        throw std::invalid_argument("KVStore shard count must be greater than zero");
    }

    shards_.reserve(shardCount);
    for (std::size_t i = 0; i < shardCount; ++i) {
        shards_.push_back(std::make_unique<Shard>());
    }
}

bool KVStore::put(const std::string& key, const std::string& value, bool persist) {
    if (key.empty()) {
        return false;
    }

    {
        Shard& shard = shardFor(key);
        std::unique_lock<std::shared_mutex> lock(shard.mutex);
        auto it = shard.data.find(key);
        if (it != shard.data.end()) {
            it->second.value = value;
            touch(shard, it);
        } else {
            shard.lru.push_front(key);
            shard.data[key] = Entry{value, shard.lru.begin()};
            evictIfNeeded(shard);
        }
    }

    if (persist && persistence_ != nullptr) {
        persistence_->appendPut(key, value);
    }
    return true;
}

bool KVStore::get(const std::string& key, std::string& value) {
    Shard& shard = shardFor(key);
    std::shared_lock<std::shared_mutex> lock(shard.mutex);
    auto it = shard.data.find(key);
    if (it == shard.data.end()) {
        return false;
    }

    value = it->second.value;
    return true;
}

bool KVStore::erase(const std::string& key, bool persist) {
    bool erased = false;
    {
        Shard& shard = shardFor(key);
        std::unique_lock<std::shared_mutex> lock(shard.mutex);
        auto it = shard.data.find(key);
        if (it == shard.data.end()) {
            return false;
        }

        shard.lru.erase(it->second.lruIt);
        shard.data.erase(it);
        erased = true;
    }

    if (persist && persistence_ != nullptr) {
        persistence_->appendDelete(key);
    }
    return erased;
}

std::size_t KVStore::size() const {
    std::size_t total = 0;
    for (const auto& shard : shards_) {
        std::shared_lock<std::shared_mutex> lock(shard->mutex);
        total += shard->data.size();
    }
    return total;
}

std::size_t KVStore::capacity() const {
    return capacity_;
}

KVStore::Shard& KVStore::shardFor(const std::string& key) {
    return *shards_[std::hash<std::string>{}(key) % shards_.size()];
}

const KVStore::Shard& KVStore::shardFor(const std::string& key) const {
    return *shards_[std::hash<std::string>{}(key) % shards_.size()];
}

void KVStore::touch(Shard& shard, std::unordered_map<std::string, Entry>::iterator it) {
    shard.lru.erase(it->second.lruIt);
    shard.lru.push_front(it->first);
    it->second.lruIt = shard.lru.begin();
}

void KVStore::evictIfNeeded(Shard& shard) {
    while (shard.data.size() > perShardCapacity_) {
        const std::string key = shard.lru.back();
        shard.lru.pop_back();
        shard.data.erase(key);
    }
}
