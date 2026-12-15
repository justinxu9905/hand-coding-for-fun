#include <iostream>
#include <cassert>

#include "in_memory_kv.cpp"

static int testsPassed = 0;
static int testsFailed = 0;

void CHECK(bool condition, const std::string& testName) {
    if (condition) {
        std::cout << "  [PASS] " << testName << std::endl;
        testsPassed++;
    } else {
        std::cout << "  [FAIL] " << testName << std::endl;
        testsFailed++;
    }
}

void CHECK_VAL(std::optional<int> actual, std::optional<int> expected, const std::string& testName) {
    bool match = (actual == expected);
    std::ostringstream oss;
    oss << testName << "  (expected: ";
    if (expected.has_value()) oss << expected.value(); else oss << "nullopt";
    oss << ", got: ";
    if (actual.has_value()) oss << actual.value(); else oss << "nullopt";
    oss << ")";
    CHECK(match, oss.str());
}


// ============================================================================
// Test Cases
// ============================================================================

void test1_basic_set_get_delete() {
    std::cout << "\n=== Test 1: Basic Set / Get / Delete (No Transaction) ===" << std::endl;
    InMemoryDB db;

    // Set and get a single key
    db.set("a", 10);
    CHECK_VAL(db.get("a"), 10, "set then get 'a'");

    // Overwrite the key
    db.set("a", 20);
    CHECK_VAL(db.get("a"), 20, "overwrite 'a' to 20");

    // Get a non-existent key
    CHECK_VAL(db.get("b"), std::nullopt, "get non-existent 'b'");

    // Delete a key
    db.remove("a");
    CHECK_VAL(db.get("a"), std::nullopt, "get 'a' after delete");

    // Delete a non-existent key (should not crash)
    db.remove("z");
    CHECK_VAL(db.get("z"), std::nullopt, "delete non-existent 'z'");
}

void test2_single_transaction_commit() {
    std::cout << "\n=== Test 2: Single Transaction - Commit ===" << std::endl;
    InMemoryDB db;

    db.set("x", 1);
    db.begin();
    db.set("x", 2);
    db.set("y", 3);
    CHECK_VAL(db.get("x"), 2, "get 'x' inside txn (shadowed)");
    CHECK_VAL(db.get("y"), 3, "get 'y' inside txn (new key)");

    bool ok = db.commit();
    CHECK(ok, "commit returns true");
    CHECK_VAL(db.get("x"), 2, "get 'x' after commit");
    CHECK_VAL(db.get("y"), 3, "get 'y' after commit");
}

void test3_single_transaction_rollback() {
    std::cout << "\n=== Test 3: Single Transaction - Rollback ===" << std::endl;
    InMemoryDB db;

    db.set("x", 1);
    db.begin();
    db.set("x", 999);
    db.set("y", 888);
    CHECK_VAL(db.get("x"), 999, "get 'x' inside txn before rollback");

    bool ok = db.rollback();
    CHECK(ok, "rollback returns true");
    CHECK_VAL(db.get("x"), 1, "get 'x' after rollback (restored)");
    CHECK_VAL(db.get("y"), std::nullopt, "get 'y' after rollback (gone)");
}

void test4_delete_inside_transaction() {
    std::cout << "\n=== Test 4: Delete Inside Transaction ===" << std::endl;
    InMemoryDB db;

    db.set("a", 100);
    db.begin();
    db.remove("a");
    CHECK_VAL(db.get("a"), std::nullopt, "get 'a' after delete in txn (tombstone)");

    // Commit the delete
    db.commit();
    CHECK_VAL(db.get("a"), std::nullopt, "get 'a' after commit of delete");
}

void test5_delete_then_rollback() {
    std::cout << "\n=== Test 5: Delete Inside Transaction then Rollback ===" << std::endl;
    InMemoryDB db;

    db.set("a", 42);
    db.begin();
    db.remove("a");
    CHECK_VAL(db.get("a"), std::nullopt, "get 'a' after delete in txn");

    db.rollback();
    CHECK_VAL(db.get("a"), 42, "get 'a' after rollback (restored)");
}

void test6_nested_transactions_commit_all() {
    std::cout << "\n=== Test 6: Nested Transactions - Commit All ===" << std::endl;
    InMemoryDB db;

    db.set("a", 1);

    db.begin();              // txn level 1
    db.set("a", 2);
    db.set("b", 10);

    db.begin();              // txn level 2
    db.set("a", 3);
    db.set("c", 20);
    CHECK_VAL(db.get("a"), 3, "get 'a' at level 2");
    CHECK_VAL(db.get("b"), 10, "get 'b' at level 2 (from level 1)");
    CHECK_VAL(db.get("c"), 20, "get 'c' at level 2");

    db.commit();             // merge level 2 -> level 1
    CHECK_VAL(db.get("a"), 3, "get 'a' after inner commit (now in level 1)");
    CHECK_VAL(db.get("b"), 10, "get 'b' after inner commit");
    CHECK_VAL(db.get("c"), 20, "get 'c' after inner commit (merged to level 1)");

    db.commit();             // merge level 1 -> main DB
    CHECK_VAL(db.get("a"), 3, "get 'a' after all commits");
    CHECK_VAL(db.get("b"), 10, "get 'b' after all commits");
    CHECK_VAL(db.get("c"), 20, "get 'c' after all commits");
}

void test7_nested_transactions_inner_rollback() {
    std::cout << "\n=== Test 7: Nested Transactions - Inner Rollback ===" << std::endl;
    InMemoryDB db;

    db.set("a", 1);

    db.begin();              // level 1
    db.set("a", 2);

    db.begin();              // level 2
    db.set("a", 3);

    db.rollback();           // discard level 2
    CHECK_VAL(db.get("a"), 2, "get 'a' after inner rollback (level 1 value)");

    db.commit();             // commit level 1 -> main DB
    CHECK_VAL(db.get("a"), 2, "get 'a' after outer commit");
}

void test8_nested_delete_and_set() {
    std::cout << "\n=== Test 8: Nested Delete then Re-set ===" << std::endl;
    InMemoryDB db;

    db.set("a", 1);

    db.begin();              // level 1
    db.remove("a");
    CHECK_VAL(db.get("a"), std::nullopt, "get 'a' after delete at level 1");

    db.begin();              // level 2
    db.set("a", 99);
    CHECK_VAL(db.get("a"), 99, "get 'a' after re-set at level 2");

    db.commit();             // merge level 2 -> level 1
    CHECK_VAL(db.get("a"), 99, "get 'a' after commit level 2 (overrides tombstone)");

    db.commit();             // merge level 1 -> main DB
    CHECK_VAL(db.get("a"), 99, "get 'a' after all commits");
}

void test9_commit_rollback_no_transaction() {
    std::cout << "\n=== Test 9: Commit / Rollback with No Active Transaction ===" << std::endl;
    InMemoryDB db;

    CHECK(!db.commit(), "commit with no txn returns false");
    CHECK(!db.rollback(), "rollback with no txn returns false");

    // Ensure DB is still functional
    db.set("a", 5);
    CHECK_VAL(db.get("a"), 5, "DB works after failed commit/rollback");
}

void test10_triple_nested_with_mixed_operations() {
    std::cout << "\n=== Test 10: Triple Nested with Mixed Ops ===" << std::endl;
    InMemoryDB db;

    db.set("a", 1);
    db.set("b", 2);
    db.set("c", 3);

    db.begin();              // level 1
    db.set("a", 10);
    db.remove("b");

    db.begin();              // level 2
    db.set("b", 20);        // re-set deleted key
    db.remove("c");

    db.begin();              // level 3
    db.set("d", 40);
    CHECK_VAL(db.get("a"), 10, "level 3: 'a' from level 1");
    CHECK_VAL(db.get("b"), 20, "level 3: 'b' from level 2 (re-set)");
    CHECK_VAL(db.get("c"), std::nullopt, "level 3: 'c' deleted at level 2");
    CHECK_VAL(db.get("d"), 40, "level 3: 'd' set here");

    db.rollback();           // discard level 3
    CHECK_VAL(db.get("d"), std::nullopt, "after rollback level 3: 'd' gone");
    CHECK_VAL(db.get("b"), 20, "after rollback level 3: 'b' still from level 2");

    db.commit();             // merge level 2 -> level 1
    CHECK_VAL(db.get("b"), 20, "after commit level 2: 'b' = 20");
    CHECK_VAL(db.get("c"), std::nullopt, "after commit level 2: 'c' deleted");

    db.commit();             // merge level 1 -> main DB
    CHECK_VAL(db.get("a"), 10, "final: 'a' = 10");
    CHECK_VAL(db.get("b"), 20, "final: 'b' = 20");
    CHECK_VAL(db.get("c"), std::nullopt, "final: 'c' deleted");
    CHECK_VAL(db.get("d"), std::nullopt, "final: 'd' was rolled back");
}

void test11_interleaved_begin_commit_rollback() {
    std::cout << "\n=== Test 11: Interleaved Begin / Commit / Rollback ===" << std::endl;
    InMemoryDB db;

    db.set("k", 0);

    // Transaction 1: commit
    db.begin();
    db.set("k", 1);
    db.commit();
    CHECK_VAL(db.get("k"), 1, "after first txn commit: k=1");

    // Transaction 2: rollback
    db.begin();
    db.set("k", 2);
    db.rollback();
    CHECK_VAL(db.get("k"), 1, "after second txn rollback: k=1 (unchanged)");

    // Transaction 3: commit again
    db.begin();
    db.set("k", 3);
    db.commit();
    CHECK_VAL(db.get("k"), 3, "after third txn commit: k=3");
}

void test12_set_same_key_multiple_times_in_txn() {
    std::cout << "\n=== Test 12: Set Same Key Multiple Times in Transaction ===" << std::endl;
    InMemoryDB db;

    db.begin();
    db.set("x", 1);
    db.set("x", 2);
    db.set("x", 3);
    CHECK_VAL(db.get("x"), 3, "last set wins within same txn");

    db.commit();
    CHECK_VAL(db.get("x"), 3, "after commit: x=3");
}

void test13_delete_nonexistent_key_in_txn() {
    std::cout << "\n=== Test 13: Delete Non-existent Key Inside Transaction ===" << std::endl;
    InMemoryDB db;

    db.begin();
    db.remove("phantom");
    CHECK_VAL(db.get("phantom"), std::nullopt, "deleted non-existent key is still nullopt");

    db.commit();
    CHECK_VAL(db.get("phantom"), std::nullopt, "after commit: phantom still nullopt");

    // Main DB should not have "phantom" either
    db.set("real", 1);
    CHECK_VAL(db.get("real"), 1, "DB still functional");
}


// ============================================================================
// Main
// ============================================================================

int main() {
    std::cout << "========================================" << std::endl;
    std::cout << " In-Memory KV with Transactions - Tests " << std::endl;
    std::cout << "========================================" << std::endl;

    test1_basic_set_get_delete();
    test2_single_transaction_commit();
    test3_single_transaction_rollback();
    test4_delete_inside_transaction();
    test5_delete_then_rollback();
    test6_nested_transactions_commit_all();
    test7_nested_transactions_inner_rollback();
    test8_nested_delete_and_set();
    test9_commit_rollback_no_transaction();
    test10_triple_nested_with_mixed_operations();
    test11_interleaved_begin_commit_rollback();
    test12_set_same_key_multiple_times_in_txn();
    test13_delete_nonexistent_key_in_txn();

    std::cout << "\n========================================" << std::endl;
    std::cout << " Results: " << testsPassed << " passed, "
              << testsFailed << " failed" << std::endl;
    std::cout << "========================================" << std::endl;

    return testsFailed == 0 ? 0 : 1;
}
