#include "KVStore.h"

#include "Persistence.h"

#include <stdexcept>

KVStore::KVStore(std::size_t capacity, Persistence* persistence)
    : capacity_(capacity), persistence_(persistence) {
    if (capacity_ == 0) {
        throw std::invalid_argument("KVStore capacity must be greater than zero");
    }
}

bool KVStore::put(const std::string& key, const std::string& value, bool persist) {
    if (key.empty()) {
        return false;
    }

    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = data_.find(key);
        if (it != data_.end()) {
            it->second.value = value;
            touch(it);
        } else {
            lru_.push_front(key);
            data_[key] = Entry{value, lru_.begin()};
            evictIfNeeded();
        }
    }

    if (persist && persistence_ != nullptr) {
        persistence_->appendPut(key, value);
    }
    return true;
}

bool KVStore::get(const std::string& key, std::string& value) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = data_.find(key);
    if (it == data_.end()) {
        return false;
    }

    touch(it);
    value = it->second.value;
    return true;
}

bool KVStore::erase(const std::string& key, bool persist) {
    bool erased = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = data_.find(key);
        if (it == data_.end()) {
            return false;
        }

        lru_.erase(it->second.lruIt);
        data_.erase(it);
        erased = true;
    }

    if (persist && persistence_ != nullptr) {
        persistence_->appendDelete(key);
    }
    return erased;
}

std::size_t KVStore::size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return data_.size();
}

std::size_t KVStore::capacity() const {
    return capacity_;
}

void KVStore::touch(std::unordered_map<std::string, Entry>::iterator it) {
    lru_.erase(it->second.lruIt);
    lru_.push_front(it->first);
    it->second.lruIt = lru_.begin();
}

void KVStore::evictIfNeeded() {
    while (data_.size() > capacity_) {
        const std::string key = lru_.back();
        lru_.pop_back();
        data_.erase(key);
    }
}
