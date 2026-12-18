#include <iostream>
#include <stdexcept>

#include "in_memory_graph_store.cpp"

namespace {

using Edge = InMemoryGraphStore::Edge;
using PropMap = InMemoryGraphStore::PropMap;

void expect(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

const Edge* findEdge(const std::vector<Edge>& edges,
                     const std::string& sourceId,
                     const std::string& relation,
                     const std::string& targetId) {
    for (const Edge& edge : edges) {
        const auto& [source, type, target, properties] = edge;
        if (source == sourceId && type == relation && target == targetId) {
            return &edge;
        }
    }

    return nullptr;
}

void testNodeUpsert() {
    InMemoryGraphStore graph;
    expect(graph.getNode("alice").empty(), "a missing node should return an empty map");

    PropMap input{{"name", "Alice"}, {"score", "1"}};
    graph.upsert("alice", input);
    input.at("score") = "99";
    expect(graph.getNode("alice") == PropMap{{"name", "Alice"}, {"score", "1"}},
           "changing the input map should leave the graph unchanged");

    graph.upsert("alice", {{"score", "2"}, {"active", "yes"}});
    graph.upsert("alice");
    const PropMap expected{{"name", "Alice"}, {"score", "2"}, {"active", "yes"}};
    auto node = graph.getNode("alice");
    expect(node == expected, "upsert should merge keys and replace supplied values");

    node.clear();
    expect(graph.getNode("alice") == expected, "getNode should return an independent copy");

    graph.upsert("bob");
    expect(graph.getNode("bob").empty(), "a node can have an empty property map");
}

void testMissingEndpoints() {
    InMemoryGraphStore graph;
    graph.upsert("alice");

    expect(!graph.connect("alice", "follows", "bob"), "connect should reject a missing target");
    expect(!graph.connect("bob", "follows", "alice"), "connect should reject a missing source");
    expect(!graph.hasEdge("alice", "follows", "bob") && !graph.hasEdge("bob", "follows", "alice"),
           "a rejected connect should leave the edge absent");

    graph.getNode("bob");
    expect(!graph.connect("alice", "follows", "bob"), "bob should still be missing");

    graph.upsert("bob");
    expect(graph.connect("alice", "follows", "bob"), "connect should succeed with both nodes present");
}

void testDirectedEdgesAndFilters() {
    InMemoryGraphStore graph;
    graph.upsert("alice");
    graph.upsert("bob");
    graph.upsert("carol");

    graph.connect("alice", "follows", "bob");
    graph.connect("alice", "follows", "carol");
    graph.connect("alice", "blocks", "bob");

    expect(graph.hasEdge("alice", "follows", "bob"), "the connected edge should exist");
    expect(!graph.hasEdge("bob", "follows", "alice"), "edges should be directed");
    expect(!graph.hasEdge("alice", "blocks", "carol"), "lookups should match the full triple");

    const auto all = graph.outgoing("alice");
    expect(all.size() == 3 && findEdge(all, "alice", "blocks", "bob"),
           "outgoing should include edges of every relation");

    const auto follows = graph.outgoing("alice", "follows");
    expect(follows.size() == 2 && findEdge(follows, "alice", "follows", "bob") &&
               findEdge(follows, "alice", "follows", "carol"),
           "filtered outgoing should include exactly the matching edges");

    expect(graph.outgoing("alice", "likes").empty(), "an absent relation should return no edges");
    expect(graph.outgoing("bob").empty(), "a node without outgoing edges should return no edges");
    expect(graph.outgoing("missing").empty(), "a missing source should return no edges");
}

void testEdgeUpdatesAndCopies() {
    InMemoryGraphStore graph;
    graph.upsert("alice");
    graph.upsert("bob");

    PropMap input{{"since", "2024"}, {"muted", "no"}};
    expect(graph.connect("alice", "follows", "bob", input), "connect should insert an edge");
    input.at("since") = "2026";
    expect(graph.connect("alice", "follows", "bob", {{"muted", "yes"}, {"weight", "0.5"}}),
           "connect should succeed when updating an edge");
    expect(graph.connect("alice", "follows", "bob"), "connect should accept an empty update");

    const PropMap expected{{"since", "2024"}, {"muted", "yes"}, {"weight", "0.5"}};
    auto edges = graph.outgoing("alice", "follows");
    expect(edges.size() == 1, "reconnecting the same triple should keep one edge");
    expect(std::get<PropMap>(edges.front()) == expected, "reconnecting should merge edge properties");

    std::get<PropMap>(edges.front()).clear();
    const auto again = graph.outgoing("alice", "follows");
    expect(again.size() == 1 && std::get<PropMap>(again.front()) == expected,
           "outgoing should return independent edge copies");
}

void testDisconnectAndReconnect() {
    InMemoryGraphStore graph;
    graph.upsert("alice");
    graph.upsert("bob");
    graph.connect("alice", "follows", "bob", {{"since", "2024"}});
    graph.connect("alice", "blocks", "bob");
    graph.connect("bob", "follows", "alice");
    graph.connect("alice", "follows", "alice");

    expect(graph.hasEdge("alice", "follows", "alice"), "a self-loop should exist");
    expect(graph.disconnect("alice", "follows", "bob"), "disconnect should remove an edge");
    expect(!graph.disconnect("alice", "follows", "bob"), "disconnect should return false on retry");
    expect(!graph.disconnect("missing", "follows", "bob"), "a missing source has no edge to remove");
    expect(!graph.hasEdge("alice", "follows", "bob"), "the removed edge should be absent");
    expect(graph.hasEdge("alice", "blocks", "bob") && graph.hasEdge("bob", "follows", "alice"),
           "disconnect should preserve edges with a different relation or direction");

    const auto follows = graph.outgoing("alice", "follows");
    expect(follows.size() == 1 && findEdge(follows, "alice", "follows", "alice"),
           "the self-loop should be the only remaining follows edge from alice");
    expect(graph.disconnect("alice", "follows", "alice"), "disconnect should remove a self-loop");
    expect(graph.outgoing("alice", "follows").empty(), "an emptied relation should return no edges");

    graph.connect("alice", "follows", "bob");
    const auto reconnected = graph.outgoing("alice", "follows");
    expect(reconnected.size() == 1 && std::get<PropMap>(reconnected.front()).empty(),
           "reconnecting should create a fresh edge with no old properties");
}

void testIncoming() {
    InMemoryGraphStore graph;
    graph.upsert("alice");
    graph.upsert("bob");
    graph.upsert("carol");

    graph.connect("alice", "follows", "bob", {{"since", "2024"}});
    graph.connect("alice", "follows", "bob", {{"muted", "yes"}});
    graph.connect("carol", "follows", "bob");
    graph.connect("alice", "blocks", "bob");
    graph.connect("alice", "follows", "carol");
    graph.connect("bob", "follows", "bob");

    const auto all = graph.incoming("bob");
    expect(all.size() == 4 && findEdge(all, "alice", "blocks", "bob"),
           "incoming should include edges of every relation into the target");

    auto follows = graph.incoming("bob", "follows");
    expect(follows.size() == 3 && findEdge(follows, "carol", "follows", "bob") &&
               findEdge(follows, "bob", "follows", "bob"),
           "filtered incoming should include every matching source and the self-loop");
    const PropMap expected{{"since", "2024"}, {"muted", "yes"}};
    const Edge* alice = findEdge(follows, "alice", "follows", "bob");
    expect(alice && std::get<PropMap>(*alice) == expected, "incoming should reflect merged properties");

    for (auto& edge : follows) {
        std::get<PropMap>(edge).clear();
    }
    const auto again = graph.incoming("bob", "follows");
    alice = findEdge(again, "alice", "follows", "bob");
    expect(alice && std::get<PropMap>(*alice) == expected, "incoming should return independent copies");

    expect(graph.disconnect("alice", "follows", "bob"), "the followed edge should be removed");
    const auto remaining = graph.incoming("bob", "follows");
    expect(remaining.size() == 2 && findEdge(remaining, "carol", "follows", "bob") &&
               findEdge(remaining, "bob", "follows", "bob"),
           "incoming should reflect disconnects and preserve other edges");
    expect(graph.incoming("bob", "likes").empty(), "an absent relation should return no edges");
    expect(graph.incoming("alice").empty(), "a node without incoming edges should return no edges");
    expect(graph.incoming("missing").empty(), "a missing target should return no edges");
}

bool runTest(const char* name, void (*test)()) {
    try {
        test();
        std::cout << "[PASS] " << name << '\n';
        return true;
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << name << " - " << error.what() << '\n';
        return false;
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc > 2 || (argc == 2 && std::string(argv[1]) != "--incoming")) {
        std::cerr << "Usage: " << argv[0] << " [--incoming]\n";
        return 2;
    }

    int failed = 0;
    failed += !runTest("Node upsert", testNodeUpsert);
    failed += !runTest("Missing endpoints", testMissingEndpoints);
    failed += !runTest("Directed edges and filters", testDirectedEdgesAndFilters);
    failed += !runTest("Edge updates and copies", testEdgeUpdatesAndCopies);
    failed += !runTest("Disconnect and reconnect", testDisconnectAndReconnect);

    if (argc == 2) {
        failed += !runTest("Incoming edges", testIncoming);
    }

    return failed == 0 ? 0 : 1;
}
