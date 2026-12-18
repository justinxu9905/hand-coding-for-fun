#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>

class InMemoryGraphStore {
public:
    using PropMap = std::unordered_map<std::string, std::string>;

    // Each edge contains its source ID, relation, target ID, and properties.
    using Edge = std::tuple<std::string, std::string, std::string, PropMap>;

    // Insert a node or merge its properties. New values replace matching keys.
    void upsert(const std::string& /* id */, const PropMap& /* properties */ = {}) {}

    // Return a copy of the node's properties, or an empty map if the node is missing.
    PropMap getNode(const std::string& /* id */) const {
        return {};
    }

    // Insert a directed edge or merge its properties. Return true in either case.
    // Return false and leave the graph unchanged if either node is missing.
    // The (sourceId, relation, targetId) triple is unique. Self-loops are allowed.
    // Relation names are non-empty.
    bool connect(const std::string& /* sourceId */,
                 const std::string& /* relation */,
                 const std::string& /* targetId */,
                 const PropMap& /* properties */ = {}) {
        return false;
    }

    // Remove the specified edge. Return true if removed, or false if absent.
    // Aim for O(1) average time.
    bool disconnect(const std::string& /* sourceId */,
                    const std::string& /* relation */,
                    const std::string& /* targetId */) {
        return false;
    }

    // Check whether the specified edge exists in O(1) average time.
    bool hasEdge(const std::string& /* sourceId */,
                 const std::string& /* relation */,
                 const std::string& /* targetId */) const {
        return false;
    }

    // Return copies of edges from sourceId in any order.
    // An empty relation matches all relations. Return an empty vector if none match.
    // Aim for O(1 + k) average time, plus the cost of copying properties,
    // where k is the number of edges returned.
    std::vector<Edge> outgoing(const std::string& /* sourceId */,
                               const std::string& /* relation */ = "") const {
        return {};
    }

    // Optional follow-up. Return copies of edges into targetId using the same
    // filtering and time bounds as outgoing. Reflect every connect and disconnect.
    std::vector<Edge> incoming(const std::string& /* targetId */,
                               const std::string& /* relation */ = "") const {
        return {};
    }
};
