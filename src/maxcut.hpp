#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

namespace maxcut {

using Weight = std::int64_t;
using Partition = std::vector<unsigned char>;

struct Edge {
    int u, v;
    Weight weight;
};

struct Neighbor {
    int vertex;
    Weight weight;
};

struct Graph {
    std::vector<Edge> edges;
    std::vector<std::vector<Neighbor>> adjacency;
    Weight total_weight = 0;
};

enum class Algorithm { flip, epsilon, kl, greedy };
enum class EventType { initial, flip, trial, commit, stop };

struct Event {
    EventType type;
    std::int64_t elapsed_ns;
    Weight cut;
    int vertex;
    std::int64_t pass;
    int step;
};

struct Result {
    Partition side;
    Weight cut;
    std::int64_t accepted_flips;
    std::int64_t passes;
    std::int64_t improved_passes;
    std::int64_t trial_flips;
};

Graph read_graph(const std::filesystem::path& path);
Weight cut_weight(const Graph& graph, const Partition& side);
Partition random_start(const Graph& graph, std::uint64_t seed);
Weight exact_cut(const Graph& graph);

// Greedy assigns each vertex once, breaking ties in favor of side A (0).
std::vector<int> random_order(const Graph& graph, std::uint64_t seed);
Result greedy_cut(const Graph& graph, const std::vector<int>& order);

// Epsilon is represented in hundredths to keep threshold tests exact.
// Set trace_trials only when an audit needs KL's provisional states.
Result solve(const Graph& graph, const Partition& initial, Algorithm algorithm,
             int epsilon_pct = 0, std::vector<Event>* trace = nullptr,
             bool trace_trials = false);

}  // namespace maxcut
