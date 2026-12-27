#include "maxcut.hpp"
#include "timer.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>

namespace maxcut {
namespace {

struct SearchState {
    const Graph& graph;
    Partition side;
    std::vector<Weight> gain;
    Weight cut = 0;

    SearchState(const Graph& input, const Partition& initial)
        : graph(input), side(initial), gain(initial.size(), 0) {
        for (const auto& edge : graph.edges) {
            const bool crosses = side[edge.u] != side[edge.v];
            const Weight contribution = crosses ? -edge.weight : edge.weight;
            gain[edge.u] += contribution;
            gain[edge.v] += contribution;
            if (crosses) {
                cut += edge.weight;
            }
        }
    }

    int best_vertex(const std::vector<unsigned char>* locked = nullptr) const {
        int best = -1;
        for (int vertex = 0; vertex < static_cast<int>(side.size()); ++vertex) {
            if ((!locked || !(*locked)[vertex]) &&
                (best < 0 || gain[vertex] > gain[best])) {
                best = vertex;
            }
        }
        return best;
    }

    void flip(int vertex) {
        cut += gain[vertex];
        gain[vertex] = -gain[vertex];
        // An incident edge changes crossing status for both endpoints.
        for (const auto& neighbor : graph.adjacency[vertex]) {
            const Weight twice = 2 * neighbor.weight;
            gain[neighbor.vertex] += side[vertex] == side[neighbor.vertex] ? -twice : twice;
        }
        side[vertex] ^= 1;
    }
};

Weight threshold(Weight cut, Weight divisor, int epsilon_pct) {
    // ceil(epsilon_pct * cut / divisor), without a potentially large product.
    return (cut / divisor) * epsilon_pct +
           ((cut % divisor) * epsilon_pct + divisor - 1) / divisor;
}

}  // namespace

Graph read_graph(const std::filesystem::path& path) {
    std::ifstream input(path);
    int n;
    std::int64_t m;
    if (!(input >> n >> m) || n < 0 || m < 0) {
        throw std::runtime_error("Invalid edge list header: " + path.string());
    }
    Graph graph;
    graph.adjacency.resize(n);
    for (std::int64_t i = 0; i < m; ++i) {
        int u, v;
        Weight weight;
        if (!(input >> u >> v >> weight) || u < 1 || u > n || v < 1 || v > n ||
            u == v || weight <= 0 ||
            weight > std::numeric_limits<Weight>::max() / 2 - graph.total_weight) {
            throw std::runtime_error("Invalid weighted edge: " + path.string());
        }
        --u;
        --v;
        graph.edges.push_back({u, v, weight});
        graph.adjacency[u].push_back({v, weight});
        graph.adjacency[v].push_back({u, weight});
        graph.total_weight += weight;
    }
    std::string extra;
    if (input >> extra) {
        throw std::runtime_error("Extra edge-list data: " + path.string());
    }
    return graph;
}

Weight cut_weight(const Graph& graph, const Partition& side) {
    Weight cut = 0;
    for (const auto& edge : graph.edges) {
        if (side[edge.u] != side[edge.v]) {
            cut += edge.weight;
        }
    }
    return cut;
}

Partition random_start(const Graph& graph, std::uint64_t seed) {
    std::mt19937_64 random(seed);
    Partition side(graph.adjacency.size());
    for (auto& bit : side) {
        bit = static_cast<unsigned char>(random() & 1);
    }
    if (graph.total_weight && cut_weight(graph, side) == 0) {
        std::vector<Weight> degree(side.size(), 0);
        for (const auto& edge : graph.edges) {
            degree[edge.u] += edge.weight;
            degree[edge.v] += edge.weight;
        }
        std::fill(side.begin(), side.end(), 0);
        side[std::max_element(degree.begin(), degree.end()) - degree.begin()] = 1;
    }
    return side;
}

Weight exact_cut(const Graph& graph) {
    const auto n = graph.adjacency.size();
    if (n == 0) {
        return 0;
    }
    if (n > 24) {
        throw std::invalid_argument("Exact enumeration is limited to 24 vertices.");
    }
    Weight best = 0;
    // Omit complementary cuts by fixing vertex n-1 on side 0.
    for (std::uint32_t mask = 0; mask < (std::uint32_t{1} << (n - 1)); ++mask) {
        Weight cut = 0;
        for (const auto& edge : graph.edges) {
            cut += ((mask >> edge.u ^ mask >> edge.v) & 1) * edge.weight;
        }
        best = std::max(best, cut);
    }
    return best;
}

std::vector<int> random_order(const Graph& graph, std::uint64_t seed) {
    std::vector<int> order(graph.adjacency.size());
    std::iota(order.begin(), order.end(), 0);
    std::mt19937_64 random(seed);
    // Fisher-Yates with rejection sampling gives a portable permutation for each seed.
    for (std::uint64_t remaining = order.size(); remaining > 1; --remaining) {
        const auto reject_below = -remaining % remaining;
        auto draw = random();
        while (draw < reject_below) {
            draw = random();
        }
        std::swap(order[remaining - 1], order[draw % remaining]);
    }
    return order;
}

Result greedy_cut(const Graph& graph, const std::vector<int>& order) {
    const auto n = graph.adjacency.size();
    if (order.size() != n) {
        throw std::invalid_argument("Greedy order must contain each vertex once.");
    }
    constexpr unsigned char unassigned = 2;
    Result result{Partition(n, unassigned), 0, 0, 0, 0, 0};
    for (int vertex : order) {
        if (vertex < 0 || static_cast<std::size_t>(vertex) >= n ||
            result.side[vertex] != unassigned) {
            throw std::invalid_argument("Greedy order must contain each vertex once.");
        }
        std::array<Weight, 2> incident{};
        for (const auto& neighbor : graph.adjacency[vertex]) {
            const auto side = result.side[neighbor.vertex];
            if (side != unassigned) {
                incident[side] += neighbor.weight;
            }
        }
        const unsigned char side = incident[0] <= incident[1] ? 0 : 1;
        result.side[vertex] = side;
        result.cut += incident[1 - side];
    }
    return result;
}

Result solve(const Graph& graph, const Partition& initial, Algorithm algorithm,
             int epsilon_pct, std::vector<Event>* trace, bool trace_trials) {
    if (algorithm == Algorithm::greedy || initial.size() != graph.adjacency.size() ||
        epsilon_pct < 0 || epsilon_pct > 100) {
        throw std::invalid_argument("Invalid local-search algorithm, partition size, or epsilon.");
    }
    const auto begin = trace ? timing::now() : timing::Stamp{};
    SearchState state(graph, initial);
    Result result{{}, 0, 0, 0, 0, 0};
    auto record = [&](EventType type, int vertex = -1, int step = 0) {
        if (trace) {
            trace->push_back({type, timing::elapsed_ns(begin), state.cut, vertex, result.passes, step});
        }
    };
    record(EventType::initial);

    if (algorithm != Algorithm::kl) {
        const Weight divisor = 100 * static_cast<Weight>(initial.size());
        while (true) {
            const int vertex = state.best_vertex();
            if (vertex < 0 || state.gain[vertex] <= 0 ||
                (algorithm == Algorithm::epsilon &&
                 state.gain[vertex] < threshold(state.cut, divisor, epsilon_pct))) {
                break;
            }
            state.flip(vertex);
            ++result.accepted_flips;
            record(EventType::flip, vertex);
        }
    } else if (graph.total_weight) {
        std::vector<unsigned char> locked(initial.size());
        std::vector<int> moves(initial.size());
        while (true) {
            ++result.passes;
            std::fill(locked.begin(), locked.end(), 0);
            Weight best_cut = state.cut;
            std::size_t best_length = 0;
            for (std::size_t step = 0; step < moves.size(); ++step) {
                const int vertex = state.best_vertex(&locked);
                locked[vertex] = 1;
                moves[step] = vertex;
                state.flip(vertex);
                ++result.trial_flips;
                if (trace_trials) {
                    record(EventType::trial, vertex, static_cast<int>(step + 1));
                }
                if (state.cut > best_cut) {
                    best_cut = state.cut;
                    best_length = step + 1;
                }
            }
            // Undo only the suffix. When the best prefix is empty, the pass
            // has found no strict improvement and the original cut is restored.
            for (std::size_t step = moves.size(); step > best_length; --step) {
                state.flip(moves[step - 1]);
            }
            if (best_length == 0) {
                break;
            }
            ++result.improved_passes;
            result.accepted_flips += best_length;
            record(EventType::commit, -1, static_cast<int>(best_length));
        }
    }
    record(EventType::stop);
    result.cut = state.cut;
    result.side = std::move(state.side);
    return result;
}

}  // namespace maxcut
