#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <queue>
#include <boost/algorithm/string.hpp>

std::vector<std::string> split(std::string_view str, char delimiter, bool compress_tokens = false) {
    std::vector<std::string> tokens;
    if (str.empty()) {
        return tokens;
    }

    auto mode = compress_tokens ? boost::token_compress_on : boost::token_compress_off;
    boost::split(tokens, str, [delimiter](char c) { return c == delimiter; }, mode);
    return tokens;
}

class Spreadsheet {
private:
    std::unordered_map<std::string, std::vector<std::string>> map_; // cell -> children (cell/integer)
    std::unordered_map<std::string, std::unordered_set<std::string>> adj_; // adjacent list to cells that depned on it
    std::unordered_map<std::string, std::string> cache_; // cached value per cell

    bool is_cell(const std::string& str) {
        return !str.empty() && isalpha(str[0]);
    }

    bool is_integer(const std::string& str) {
        return !str.empty() && isdigit(str[0]);
    }

    std::string calculate(const std::string& cell) {
        if (cache_.find(cell) != cache_.end()) return cache_[cell];

        int sum = 0;
        for (const auto& child : map_[cell]) {
            if (is_cell(child)) {
                sum += std::stoi(calculate(child));
            } else {
                sum += std::stoi(child);
            }
        }

        return cache_[cell] = std::to_string(sum);
    }

public:
    Spreadsheet() {

    }

    // assuming the cell is well-formed like "A1", "B2", and "C10"
    // where the column is limited from A to Z
    // and the row is an integer within 10^5.
    // the value is well-formed as well and it could be
    // 1. an integer like "5"
    // 2. a formula like "= 2 + 3 + 10"
    // 3. a formula using other cells like "= A1 + B2 + 5"
    void set(const std::string& cell, const std::string& value) {
        // remove the cell from previous dependents' adj list
        for (const auto& child : map_[cell]) {
            adj_[child].erase(cell);
        }

        // update the cell's children and its current dependents' adj list
        std::vector<std::string> children;
        auto tokens = split(value, ' ');
        for (const auto& token : tokens) {
            if (is_cell(token) || is_integer(token)) {
                children.push_back(token);
            }
            
            if (is_cell(token)) {
                adj_[token].insert(cell);
            }
        }
        map_[cell] = std::move(children);

        // recalculate the cell's value and all cells that depend on it
        std::queue<std::string> q;
        q.push(cell);
        while (!q.empty()) {
            auto c = q.front();
            q.pop();

            cache_.erase(c);
            calculate(c);
            for (auto nc : adj_[c]) {
                q.push(nc);
            }
        }
    }

    std::string get(const std::string &cell) {
        return calculate(cell);
    }
};
