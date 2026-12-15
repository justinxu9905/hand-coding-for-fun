#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>
#include <optional>
#include <sstream>

class InMemoryDB {
private:
    // Main database storage
    std::unordered_map<std::string, int> db_;

    // Transaction stack: each element is a layer of changes.
    // The value is optional<int>:
    //   - has value   => key was set to this value in this layer
    //   - nullopt     => key was explicitly deleted (tombstone) in this layer
    std::vector<std::unordered_map<std::string, std::optional<int>>> txn_stack_;

public:
    /*
     * Set the key to the given value.
     * - If a transaction is active, write to the topmost transaction layer.
     * - If no transaction is active, write directly to the main DB.
     */
    void set(const std::string& key, int value) {
        if (txn_stack_.empty()) {
            db_[key] = value;
            return;
        }

        txn_stack_.back()[key] = value;
    }

    /*
     * Retrieve the value for the given key.
     * - Search from the topmost transaction layer downward.
     * - If a layer contains the key:
     *     - If the stored value is nullopt (tombstone), return std::nullopt.
     *     - Otherwise, return the stored value.
     * - If no transaction layer contains the key, look up the main DB.
     * - If the key is not found anywhere, return std::nullopt.
     */
    std::optional<int> get(const std::string& key) {
        for (auto it = txn_stack_.rbegin(); it != txn_stack_.rend(); it++) {
            auto cur_txn = *it;
            if (cur_txn.find(key) != cur_txn.end()) {
                return cur_txn[key];
            }
        }

        if (db_.find(key) != db_.end()) {
            return db_[key];
        }

        return std::nullopt;
    }

    /*
     * Delete the given key.
     * - If a transaction is active, record a TOMBSTONE (nullopt) in the
     *   topmost transaction layer. Do NOT actually remove from main DB yet.
     * - If no transaction is active, erase the key from the main DB directly.
     */
    void remove(const std::string& key) {
        if (txn_stack_.empty()) {
            db_.erase(key);
            return;
        }

        txn_stack_.back()[key] = std::nullopt;
    }

    /*
     * Start a new transaction by pushing an empty dict onto the transaction stack.
     */
    void begin() {
        txn_stack_.push_back(std::unordered_map<std::string, std::optional<int>>());
    }

    /*
     * Commit the topmost transaction.
     * - If the stack is empty, return false (nothing to commit).
     * - Pop the top layer and merge all its entries into the layer below:
     *     - If there is another transaction below, merge into that layer.
     *     - If this was the only transaction, merge into the main DB.
     *       For main DB merges: if the value is a tombstone, erase the key;
     *       otherwise, set the key to the value.
     * - Return true on success.
     */
    bool commit() {
        if (txn_stack_.empty()) {
            return false;
        }

        auto txn_to_commit = txn_stack_.back();
        txn_stack_.pop_back();

        if (txn_stack_.empty()) {
            for (const auto &[key, value_opt] : txn_to_commit) {
                if (value_opt.has_value()) {
                    db_[key] = value_opt.value();
                } else {
                    db_.erase(key);
                }
            }
        } else {
            for (const auto &[key, value_opt] : txn_to_commit) {
                txn_stack_.back()[key] = value_opt;
            }
        }

        return true;
    }

    /*
     * Rollback (discard) the topmost transaction.
     * - If the stack is empty, return false (nothing to rollback).
     * - Pop the top layer and discard all its changes.
     * - Return true on success.
     */
    bool rollback() {
        if (txn_stack_.empty()) {
            return false;
        }

        txn_stack_.pop_back();
        return true;
    }
};
