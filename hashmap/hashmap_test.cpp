#include <cstdlib>
#include <iostream>
#include <string>

#include "hashmap.cpp"

namespace {

int failures = 0;

void expect_equal(int actual, int expected, const std::string &description) {
    if (actual == expected) {
        std::cout << "[PASS] " << description << '\n';
        return;
    }

    std::cerr << "[FAIL] " << description << ": expected " << expected
              << ", got " << actual << '\n';
    ++failures;
}

void test_empty_map() {
    HashMap map(8);
    expect_equal(map.get(42), -1, "get returns -1 for a missing key");
}

void test_insert_and_lookup() {
    HashMap map(8);
    map.put(1, 10);
    map.put(2, 20);

    expect_equal(map.get(1), 10, "get returns the first inserted value");
    expect_equal(map.get(2), 20, "get returns another inserted value");
    expect_equal(map.get(3), -1, "inserting values does not create other keys");
}

void test_overwrite_existing_key() {
    HashMap map(8);
    map.put(5, 50);
    map.put(5, 500);

    expect_equal(map.get(5), 500, "put overwrites an existing key");
}

void test_collisions() {
    HashMap map(4);
    map.put(1, 10);
    map.put(5, 50);
    map.put(9, 90);

    expect_equal(map.get(1), 10, "first colliding key remains accessible");
    expect_equal(map.get(5), 50, "middle colliding key is accessible");
    expect_equal(map.get(9), 90, "last colliding key is accessible");
}

void test_remove() {
    HashMap map(4);
    map.put(1, 10);
    map.put(5, 50);
    map.put(9, 90);

    map.remove(5);
    expect_equal(map.get(5), -1, "remove deletes an existing key");
    expect_equal(map.get(1), 10, "removing a collision preserves earlier nodes");
    expect_equal(map.get(9), 90, "removing a collision preserves later nodes");

    map.remove(12345);
    expect_equal(map.get(1), 10, "removing a missing key is a no-op");

    map.remove(1);
    map.remove(9);
    expect_equal(map.get(1), -1, "remove deletes the head collision");
    expect_equal(map.get(9), -1, "remove deletes the tail collision");
}

void test_rehash_preserves_entire_collision_chain() {
    HashMap map(4);

    // All three keys start in bucket 1. The fourth put triggers a resize
    // because the map's load factor is already above the threshold.
    map.put(1, 10);
    map.put(5, 50);
    map.put(9, 90);
    map.put(2, 20);

    expect_equal(map.get(1), 10, "rehash preserves the first colliding key");
    expect_equal(map.get(5), 50, "rehash preserves the middle colliding key");
    expect_equal(map.get(9), 90, "rehash preserves the last colliding key");
    expect_equal(map.get(2), 20, "put inserts the key that triggered rehashing");
}

void test_operations_continue_after_multiple_rehashes() {
    HashMap map(2);

    for (int key = 0; key < 100; ++key) {
        map.put(key, key * 10);
    }

    for (int key = 0; key < 100; ++key) {
        expect_equal(map.get(key), key * 10,
                     "lookup survives multiple rehashes for key " + std::to_string(key));
    }

    map.put(42, 1234);
    expect_equal(map.get(42), 1234, "update works after rehashing");

    map.remove(42);
    expect_equal(map.get(42), -1, "remove works after rehashing");
}

}  // namespace

int main() {
    test_empty_map();
    test_insert_and_lookup();
    test_overwrite_existing_key();
    test_collisions();
    test_remove();
    test_rehash_preserves_entire_collision_chain();
    test_operations_continue_after_multiple_rehashes();

    if (failures != 0) {
        std::cerr << failures << " assertion(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "All hashmap rehashing tests passed.\n";
    return EXIT_SUCCESS;
}
