#ifndef LRU_CACHE_HPP
#define LRU_CACHE_HPP

#include <unordered_map>
#include <optional>
#include <shared_mutex>
#include <stdexcept>

template<typename Key, typename Value>
class LRUCache {
private:
    struct Node {
        Key key;
        Value value;
        Node* prev;
        Node* next;

        Node(const Key& k, const Value& v)
            : key(k), value(v), prev(nullptr), next(nullptr) {}
    };

    size_t capacity_;
    std::unordered_map<Key, Node*> cache_;
    Node* head_;
    Node* tail_;
    mutable std::shared_mutex mutex_;

public:
    explicit LRUCache(size_t capacity)
        : capacity_(capacity)
        , head_(new Node(Key(), Value()))
        , tail_(new Node(Key(), Value()))
    {
        if (capacity == 0) {
            throw std::invalid_argument("Capacity must be > 0");
        }
        head_->next = tail_;
        tail_->prev = head_;
    }

    ~LRUCache() {
        clear();
        delete head_;
        delete tail_;
    }

    // Disable copy (cache owns resources)
    LRUCache(const LRUCache&) = delete;
    LRUCache& operator=(const LRUCache&) = delete;

    std::optional<Value> get(const Key& key) {
        std::unique_lock<std::shared_mutex> lock(mutex_);

        auto it = cache_.find(key);
        if (it == cache_.end()) {
            return std::nullopt;
        }

        Node* node = it->second;
        move_to_head(node);
        return node->value;
    }

    void put(const Key& key, const Value& value) {
        std::unique_lock<std::shared_mutex> lock(mutex_);

        auto it = cache_.find(key);

        if (it != cache_.end()) {
            Node* node = it->second;
            node->value = value;
            move_to_head(node);
            return;
        }

        Node* new_node = new Node(key, value);
        cache_[key] = new_node;
        add_to_head(new_node);

        if (cache_.size() > capacity_) {
            Node* lru = pop_tail();
            cache_.erase(lru->key);
            delete lru;
        }
    }

    size_t size() const {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        return cache_.size();
    }

    size_t capacity() const {
        return capacity_;
    }

    bool contains(const Key& key) const {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        return cache_.find(key) != cache_.end();
    }

    void clear() {
        std::unique_lock<std::shared_mutex> lock(mutex_);

        Node* current = head_->next;
        while (current != tail_) {
            Node* temp = current;
            current = current->next;
            delete temp;
        }

        head_->next = tail_;
        tail_->prev = head_;
        cache_.clear();
    }

private:
    void add_to_head(Node* node) {
        node->next = head_->next;
        node->prev = head_;
        head_->next->prev = node;
        head_->next = node;
    }

    void remove_node(Node* node) {
        node->prev->next = node->next;
        node->next->prev = node->prev;
    }

    void move_to_head(Node* node) {
        remove_node(node);
        add_to_head(node);
    }

    Node* pop_tail() {
        Node* node = tail_->prev;
        remove_node(node);
        return node;
    }
};

#endif // LRU_CACHE_HPP