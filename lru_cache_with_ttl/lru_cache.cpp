#include <unordered_map>

using namespace std;

class Node {
public:
    int key_;
    int value_;
    Node* next_;
    Node* prev_;

    Node(int key, int value) : key_(key), value_(value) {}
};

class LRUCache {
private:
    unordered_map<int, Node*> map_; // key -> node {key, value}
    Node* head_;
    Node* tail_;
    int cap_;

    void remove(Node* node) {
        node->prev_->next_ = node->next_;
        node->next_->prev_ = node->prev_;
    }

    void insert_to_head(Node* node) {
        head_->next_->prev_ = node;
        node->next_ = head_->next_;
        head_->next_ = node;
        node->prev_ = head_;
    }

public:
    LRUCache(int capacity) {
        cap_ = capacity;
        head_ = new Node(-1, -1);
        tail_ = new Node(-1, -1);

        head_->next_ = tail_;
        tail_->prev_ = head_;
    }
    
    int get(int key) {
        if (map_.find(key) == map_.end()) return -1;

        auto node = map_[key];
        remove(node);
        insert_to_head(node);

        return node->value_;
    }
    
    void put(int key, int value) {
        if (map_.find(key) != map_.end()) {
            auto node = map_[key];

            node->value_ = value;
            remove(node);
            insert_to_head(node);

            return;
        }

        if (map_.size() >= cap_) {
            auto to_evict = tail_->prev_;
            
            map_.erase(to_evict->key_);
            remove(to_evict);
            delete to_evict;
        }

        auto node = new Node(key, value);
        map_[key] = node;
        insert_to_head(node);
    }
};