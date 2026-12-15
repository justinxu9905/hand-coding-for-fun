#include <cstdlib>

class HashMapNode {
public:
    int key_;
    int value_;
    HashMapNode *next_;

    HashMapNode(int key, int value) : key_(key), value_(value), next_(nullptr) {}
};

class HashMap {
public:
    HashMap(int cap) {
        cap_ = cap;
        size_ = 0;
        arr_ = (HashMapNode**) malloc(cap_ * sizeof(HashMapNode*));

        // putting in dummy nodes
        for (int idx = 0; idx < cap_; idx++) {
            arr_[idx] = new HashMapNode(-1, -1);
        }
    }

    int get(int key) {
        int idx = get_index_by_key(key);
        auto head = arr_[idx];

        auto node = head->next_;
        while (node) {
            if (node->key_ == key) return node->value_;
            node = node->next_;
        }

        return -1;
    }

    void put(int key, int value) {
        // rehashing
        if (get_load_factor() >= REHASH_LOAD_FACTOR_THRESHOLD) {
            int new_cap = cap_ * 2;
            HashMapNode** new_arr = (HashMapNode**) malloc(new_cap * sizeof(HashMapNode*));

            // putting in dummy nodes
            for (int idx = 0; idx < new_cap; idx++) {
                new_arr[idx] = new HashMapNode(-1, -1);
            }

            // redistributing
            for (int idx = 0; idx < cap_; idx++) {
                auto head = arr_[idx];

                auto node = head->next_;
                while (node) {
                    auto next_node = node->next_;

                    auto new_head = new_arr[get_index_by_key_and_cap(node->key_, new_cap)];
                    node->next_ = new_head->next_;
                    new_head->next_ = node;

                    node = next_node;
                }

                delete head;
            }

            free(arr_);
            cap_ = new_cap;
            arr_ = new_arr;
        }

        int idx = get_index_by_key(key);
        auto head = arr_[idx];

        // resolving conflicts via separate chaining
        auto prev = head;
        auto node = head->next_;
        while (node) {
            if (node->key_ == key) {
                node->value_ = value;
                return;
            }

            prev = node;
            node = node->next_;
        }

        prev->next_ = new HashMapNode(key, value);
        size_++;
    }

    void remove(int key) {
        int idx = get_index_by_key(key);
        auto head = arr_[idx];

        auto prev = head;
        auto node = head->next_;
        while (node) {
            if (node->key_ == key) {
                prev->next_ = node->next_;
                delete node;
                size_--;
                return;
            }

            prev = node;
            node = node->next_;
        }
    }

private:
    int cap_; // number of buckets
    int size_; // number of elements
    HashMapNode **arr_; // array of buckets

    const double REHASH_LOAD_FACTOR_THRESHOLD = .5;

    int get_index_by_key(int key) {
        return get_index_by_key_and_cap(key, cap_);
    }

    int get_index_by_key_and_cap(int key, int cap) {
        return key % cap;
    }

    double get_load_factor() {
        return 1.0 * size_ / (1.0 * cap_);
    }
};
