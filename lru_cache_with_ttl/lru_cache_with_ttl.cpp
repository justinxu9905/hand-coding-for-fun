#include <unordered_map>
#include <queue>

using namespace std;

class Node {
public:
    int key_;
    int value_;
    int expire_at_;

    Node* next_;
    Node* prev_;

    Node(int key, int value, int expire_at) : key_(key), value_(value), expire_at_(expire_at) {}
};

class LRUCacheTTL {
private:
    unordered_map<int, Node*> map_; // key -> node {key, value}
    priority_queue<pair<int, int>, vector<pair<int, int>>, greater<>> pq_; // {expire_at, key}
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

    void evict_expired_nodes(int now) {
        while (!pq_.empty() && pq_.top().first <= now) {
            auto top = pq_.top();
            pq_.pop();

            int expire_at = top.first;
            int key = top.second;

            if (map_.find(key) == map_.end() || map_[key]->expire_at_ != expire_at) continue;

            auto expired_node = map_[key];
            remove(expired_node);
            map_.erase(key);
            delete expired_node;
        }
    }

public:
    LRUCacheTTL(int capacity) {
        cap_ = capacity;
        head_ = new Node(-1, -1, -1);
        tail_ = new Node(-1, -1, -1);

        head_->next_ = tail_;
        tail_->prev_ = head_;
    }
    
    int get(int key, int now) {
        evict_expired_nodes(now);

        if (map_.find(key) == map_.end()) return -1;

        auto node = map_[key];
        remove(node);
        insert_to_head(node);

        return node->value_;
    }
    
    void put(int key, int value, int now, int ttl) {
        evict_expired_nodes(now);

        if (map_.find(key) != map_.end()) {
            auto node = map_[key];

            node->value_ = value;
            node->expire_at_ = now + ttl;
            remove(node);
            insert_to_head(node);
            pq_.push({node->expire_at_, node->key_});

            return;
        }

        if (map_.size() >= cap_) {
            auto to_evict = tail_->prev_;
            
            map_.erase(to_evict->key_);
            remove(to_evict);
            delete to_evict;
        }

        auto node = new Node(key, value, now + ttl);
        map_[key] = node;
        insert_to_head(node);
        pq_.push({node->expire_at_, node->key_});
    }
};