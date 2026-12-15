CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra

hashmap-test:
	$(CXX) $(CXXFLAGS) -o hashmap/hashmap_test hashmap/hashmap_test.cpp
	./hashmap/hashmap_test

in-memory-kv-test:
	$(CXX) $(CXXFLAGS) -o in_memory_kv/in_memory_kv_test in_memory_kv/in_memory_kv_test.cpp
	./in_memory_kv/in_memory_kv_test

lru-cache-with-ttl-test:
	$(CXX) $(CXXFLAGS) -o lru_cache_with_ttl/lru_cache_with_ttl_test lru_cache_with_ttl/lru_cache_with_ttl_test.cpp
	./lru_cache_with_ttl/lru_cache_with_ttl_test

clean:
	rm -f hashmap/hashmap_test
	rm -f in_memory_kv/in_memory_kv_test
	rm -f lru_cache_with_ttl/lru_cache_with_ttl_test
