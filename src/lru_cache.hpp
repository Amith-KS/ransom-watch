#pragma once
#include <cstddef>
#include <cstdint>
#include <list>
#include <unordered_map>
#include <utility>

/// Fixed-capacity LRU cache with O(1) lookup, promotion, and oldest-entry eviction.
template <typename Key, typename Value>
class BoundedLruCache {
public:
    explicit BoundedLruCache(size_t capacity) : capacity_(capacity) {}

    void Put(const Key& key, Value value) {
        if (capacity_ == 0) return;
        auto it = index_.find(key);
        if (it != index_.end()) {
            it->second->second = std::move(value);
            order_.splice(order_.begin(), order_, it->second);
            return;
        }
        if (order_.size() >= capacity_) {
            const Key& oldest = order_.back().first;
            index_.erase(oldest);
            order_.pop_back();
        }
        order_.emplace_front(key, std::move(value));
        index_[order_.front().first] = order_.begin();
    }

    bool Get(const Key& key, Value& out) {
        auto it = index_.find(key);
        if (it == index_.end()) return false;
        order_.splice(order_.begin(), order_, it->second);
        out = it->second->second;
        return true;
    }

    bool Contains(const Key& key) {
        auto it = index_.find(key);
        if (it == index_.end()) return false;
        order_.splice(order_.begin(), order_, it->second);
        return true;
    }

    void Erase(const Key& key) {
        auto it = index_.find(key);
        if (it == index_.end()) return;
        order_.erase(it->second);
        index_.erase(it);
    }

    size_t Size() const noexcept { return order_.size(); }

    void Clear() {
        order_.clear();
        index_.clear();
    }

private:
    size_t capacity_;
    std::list<std::pair<Key, Value>> order_;
    std::unordered_map<Key, typename std::list<std::pair<Key, Value>>::iterator> index_;
};

/// Fixed-capacity LRU set backed by BoundedLruCache.
template <typename Key>
class BoundedLruSet {
public:
    explicit BoundedLruSet(size_t capacity) : cache_(capacity) {}

    void Insert(const Key& key) { cache_.Put(key, 1); }
    bool Contains(const Key& key) { return cache_.Contains(key); }
    void Erase(const Key& key) { cache_.Erase(key); }
    size_t Size() const noexcept { return cache_.Size(); }
    void Clear() { cache_.Clear(); }

private:
    BoundedLruCache<Key, uint8_t> cache_;
};
