#include <cstdlib>
#include <iostream>
#include <string>

#include "lru_cache_with_ttl.cpp"

namespace {

int failures = 0;

// Check one cache result and report the expected value when it differs.
void expect_equal(int actual, int expected, const std::string& description) {
    if (actual == expected) {
        std::cout << "[PASS] " << description << '\n';
        return;
    }

    std::cerr << "[FAIL] " << description << ": expected " << expected
              << ", got " << actual << '\n';
    ++failures;
}

// A value is available before its deadline and expires at the deadline.
void test_expiration_boundary() {
    LRUCacheTTL cache(2);

    expect_equal(cache.get(1, 0), -1, "missing key returns -1");
    cache.put(1, 10, 1, 5);
    expect_equal(cache.get(1, 1), 10, "value is available at insertion time");
    expect_equal(cache.get(1, 5), 10, "value is available before expiration");
    expect_equal(cache.get(1, 6), -1, "value expires at now + ttl");
}

// Reading an item changes its LRU position but does not extend its TTL.
void test_get_updates_recency_without_refreshing_ttl() {
    LRUCacheTTL cache(2);

    cache.put(1, 10, 1, 3);
    cache.put(2, 20, 2, 10);
    expect_equal(cache.get(1, 3), 10, "get finds the older item");
    expect_equal(cache.get(1, 4), -1, "get does not extend expiration");
    expect_equal(cache.get(2, 4), 20, "other item remains available");
}

// An update replaces the value and deadline; the old expiry record is ignored.
void test_put_refreshes_value_and_ttl() {
    LRUCacheTTL cache(2);

    cache.put(1, 10, 1, 3);
    cache.put(1, 11, 3, 5);
    expect_equal(cache.get(1, 4), 11, "old deadline does not remove updated value");
    expect_equal(cache.get(1, 7), 11, "updated value lasts until new deadline");
    expect_equal(cache.get(1, 8), -1, "updated value expires at new deadline");
}

// An update can move the deadline earlier as well as later.
void test_put_can_shorten_ttl() {
    LRUCacheTTL cache(1);

    cache.put(1, 10, 1, 10);
    cache.put(1, 11, 2, 2);
    expect_equal(cache.get(1, 3), 11, "updated value is available before shorter deadline");
    expect_equal(cache.get(1, 4), -1, "shorter deadline replaces original deadline");
}

// A read and an update both make an item more recent for capacity eviction.
void test_lru_eviction() {
    LRUCacheTTL cache(2);

    cache.put(1, 10, 1, 20);
    cache.put(2, 20, 2, 20);
    expect_equal(cache.get(1, 3), 10, "reading key 1 makes it recent");
    cache.put(3, 30, 4, 20);
    expect_equal(cache.get(2, 4), -1, "put evicts the least recent key");
    expect_equal(cache.get(1, 4), 10, "recent key survives capacity eviction");

    cache.put(3, 31, 5, 20);
    cache.put(4, 40, 6, 20);
    expect_equal(cache.get(1, 6), -1, "updating key 3 makes it recent");
    expect_equal(cache.get(3, 6), 31, "updated key keeps its new value");
    expect_equal(cache.get(4, 6), 40, "new key is available");
}

// Expired entries are removed before a put chooses a live LRU victim.
void test_expired_item_frees_capacity() {
    LRUCacheTTL cache(2);

    cache.put(1, 10, 1, 2);
    cache.put(2, 20, 2, 10);
    expect_equal(cache.get(1, 2), 10, "soon-expiring key becomes most recent");
    cache.put(3, 30, 3, 10);
    expect_equal(cache.get(1, 3), -1, "expired recent key is removed");
    expect_equal(cache.get(2, 3), 20, "live least recent key is preserved");
    expect_equal(cache.get(3, 3), 30, "new key uses freed capacity");
}

// An expiry record for an evicted key cannot remove a later insertion of that key.
void test_reinserted_key_ignores_old_expiry() {
    LRUCacheTTL cache(1);

    cache.put(1, 10, 1, 4);
    cache.put(2, 20, 2, 10);
    cache.put(1, 11, 3, 10);
    expect_equal(cache.get(1, 5), 11, "old expiry does not remove reinserted key");
    expect_equal(cache.get(1, 12), 11, "reinserted key lasts until its own deadline");
    expect_equal(cache.get(1, 13), -1, "reinserted key expires at its own deadline");
}

// A zero TTL value cannot be read even at its insertion timestamp.
void test_zero_ttl() {
    LRUCacheTTL cache(1);

    cache.put(1, 10, 1, 0);
    expect_equal(cache.get(1, 1), -1, "zero TTL expires immediately");
    cache.put(2, 20, 2, 5);
    expect_equal(cache.get(2, 2), 20, "cache can be reused after expiration");
}

}  // namespace

int main() {
    test_expiration_boundary();
    test_get_updates_recency_without_refreshing_ttl();
    test_put_refreshes_value_and_ttl();
    test_put_can_shorten_ttl();
    test_lru_eviction();
    test_expired_item_frees_capacity();
    test_reinserted_key_ignores_old_expiry();
    test_zero_ttl();

    if (failures != 0) {
        std::cerr << failures << " assertion(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "All LRU cache with TTL tests passed.\n";
    return EXIT_SUCCESS;
}
