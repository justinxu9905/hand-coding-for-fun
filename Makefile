CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra
GO ?= $(if $(GOROOT),$(GOROOT)/bin/go,go)

.PHONY: hashmap-test
hashmap-test:
	$(CXX) $(CXXFLAGS) -o hashmap/hashmap_test hashmap/hashmap_test.cpp
	./hashmap/hashmap_test

.PHONY: in-memory-kv-test
in-memory-kv-test:
	$(CXX) $(CXXFLAGS) -o in_memory_kv/in_memory_kv_test in_memory_kv/in_memory_kv_test.cpp
	./in_memory_kv/in_memory_kv_test

.PHONY: lru-cache-with-ttl-test
lru-cache-with-ttl-test:
	$(CXX) $(CXXFLAGS) -o lru_cache_with_ttl/lru_cache_with_ttl_test lru_cache_with_ttl/lru_cache_with_ttl_test.cpp
	./lru_cache_with_ttl/lru_cache_with_ttl_test

.PHONY: thread-pool-test
thread-pool-test:
	$(CXX) $(CXXFLAGS) -pthread -o thread_pool/thread_pool_test thread_pool/thread_pool_test.cpp
	./thread_pool/thread_pool_test

.PHONY: spreadsheet-test
spreadsheet-test:
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -DBOOST_NO_CXX98_FUNCTION_BASE -o spreadsheet/spreadsheet_test spreadsheet/spreadsheet_test.cpp
	./spreadsheet/spreadsheet_test

.PHONY: raft-test
raft-test:
	"$(GO)" test -v raft/raft.go raft/raft_test.go

.PHONY: in-memory-graph-store-test
in-memory-graph-store-test:
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -o in_memory_graph_store/in_memory_graph_store_test in_memory_graph_store/in_memory_graph_store_test.cpp
	./in_memory_graph_store/in_memory_graph_store_test

clean:
	rm -f hashmap/hashmap_test
	rm -f in_memory_kv/in_memory_kv_test
	rm -f lru_cache_with_ttl/lru_cache_with_ttl_test
	rm -f thread_pool/thread_pool_test
	rm -f spreadsheet/spreadsheet_test
	rm -f in_memory_graph_store/in_memory_graph_store_test
