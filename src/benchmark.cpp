#include "maxcut.hpp"
#include "timer.hpp"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

using namespace maxcut;
namespace fs = std::filesystem;

struct Instance {
    std::string id, suite, variant, path;
    int seed, n;
    std::size_t m;
    Weight total_weight, reference;
};

struct Config {
    Algorithm algorithm;
    int epsilon_pct;
};

using Times = std::array<std::int64_t, 3>;
constexpr std::array<int, 5> start_seeds{2001, 2002, 2003, 2004, 2005};
constexpr std::array<int, 7> sweep{0, 1, 5, 10, 25, 50, 100};
constexpr std::array<Config, 3> main_configs{{
    {Algorithm::flip, 0}, {Algorithm::epsilon, 10}, {Algorithm::kl, 0}
}};

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

const char* name(Algorithm algorithm) {
    switch (algorithm) {
        case Algorithm::flip: return "flip";
        case Algorithm::epsilon: return "epsilon";
        case Algorithm::kl: return "kl";
        case Algorithm::greedy: return "greedy";
    }
    throw std::logic_error("Unknown algorithm.");
}

const char* name(EventType type) {
    switch (type) {
        case EventType::initial: return "initial";
        case EventType::flip: return "flip";
        case EventType::trial: return "trial";
        case EventType::commit: return "commit";
        case EventType::stop: return "stop";
    }
    throw std::logic_error("Unknown trace event.");
}

std::vector<Instance> read_manifest(const fs::path& folder) {
    std::ifstream file(folder / "manifest.csv");
    std::string line;
    require(static_cast<bool>(std::getline(file, line)), "Missing data manifest.");
    std::vector<Instance> instances;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        std::istringstream row(line);
        std::array<std::string, 9> fields;
        for (auto& field : fields) {
            require(static_cast<bool>(std::getline(row, field, ',')), "Invalid manifest row.");
        }
        instances.push_back({fields[0], fields[1], fields[2], fields[4],
                             std::stoi(fields[3]), std::stoi(fields[5]),
                             static_cast<std::size_t>(std::stoull(fields[6])),
                             std::stoll(fields[7]), std::stoll(fields[8])});
    }
    require(!instances.empty(), "Empty data manifest.");
    return instances;
}

bool same_route(const std::vector<Event>& a, const std::vector<Event>& b, Weight scale) {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].type != b[i].type || a[i].vertex != b[i].vertex ||
            a[i].pass != b[i].pass || a[i].step != b[i].step || a[i].cut * scale != b[i].cut) {
            return false;
        }
    }
    return true;
}

void verify(const fs::path& data, const std::vector<Instance>& instances) {
    const Graph cycle = read_graph(data / "case/cycle4.txt");
    const Partition initial{0, 0, 1, 1};
    require(exact_cut(cycle) == 10 && cut_weight(cycle, initial) == 6, "Incorrect cycle data.");
    for (std::size_t vertex = 0; vertex < initial.size(); ++vertex) {
        auto trial = initial;
        trial[vertex] ^= 1;
        require(cut_weight(cycle, trial) == 5, "Cycle is not a strict flip local optimum.");
    }
    for (const auto cfg : main_configs) {
        std::vector<Event> trace;
        const auto result = solve(cycle, initial, cfg.algorithm, cfg.epsilon_pct, &trace, true);
        require(result.cut == (cfg.algorithm == Algorithm::kl ? 10 : 6), "Wrong cycle result.");
        if (cfg.algorithm == Algorithm::kl) {
            require(trace.size() >= 4 && trace[1].cut == 5 && trace[1].vertex == 0 &&
                    trace[2].cut == 10 && trace[2].vertex == 3 &&
                    cut_weight(cycle, result.side) == 10, "Wrong KL trial or committed prefix.");
        }
    }
    std::cout << "Weighted cycle: flip = 6, epsilon = 6, KL trials 6 -> 5 -> 10 and commits 10.\n";

    int zero_checks = 0;
    int scaling_checks = 0;
    for (const auto& instance : instances) {
        if (instance.suite != "density") {
            continue;
        }
        const auto graph = read_graph(data / instance.path);
        for (const int seed : start_seeds) {
            const auto start = random_start(graph, seed);
            std::vector<Event> flip, epsilon;
            const auto a = solve(graph, start, Algorithm::flip, 0, &flip);
            const auto b = solve(graph, start, Algorithm::epsilon, 0, &epsilon);
            require(same_route(flip, epsilon, 1) && a.side == b.side,
                    "Epsilon 0 disagrees with flip.");
            ++zero_checks;
        }
        if (instance.variant != "0.05") {
            continue;
        }
        for (const Weight factor : {10, 1000}) {
            const auto scaled = read_graph(data / ("weights/scale_" + std::to_string(factor) +
                                                   "_" + std::to_string(instance.seed) + ".txt"));
            require(scaled.total_weight == factor * graph.total_weight, "Wrong scaled input.");
            for (const int seed : start_seeds) {
                const auto start = random_start(graph, seed);
                require(start == random_start(scaled, seed), "Scaling changes the initial cut.");
                for (const auto cfg : main_configs) {
                    std::vector<Event> original, multiplied;
                    const auto a = solve(graph, start, cfg.algorithm, cfg.epsilon_pct, &original, true);
                    const auto b = solve(scaled, start, cfg.algorithm, cfg.epsilon_pct, &multiplied, true);
                    require(same_route(original, multiplied, factor) && a.side == b.side,
                            "Scaling changes the search route.");
                    ++scaling_checks;
                }
            }
        }
    }
    require(zero_checks == 160 && scaling_checks == 240, "Incomplete verification inputs.");
    std::cout << zero_checks << " epsilon-zero paths match flip exactly.\n";
    std::cout << scaling_checks << " scaling checks preserve paths, partitions, and cut fractions.\n";
}

void verify_greedy(const fs::path& data) {
    const auto path = read_graph(data / "case/greedy_tight.txt");
    const auto ordered = greedy_cut(path, {0, 1, 2, 3});
    const auto along_path = greedy_cut(path, {0, 3, 2, 1});
    const auto optimum = exact_cut(path);
    require(ordered.side == Partition{0, 0, 1, 0} &&
            ordered.cut == cut_weight(path, ordered.side) && ordered.cut == 1001 &&
            along_path.cut == optimum && optimum == 2001,
            "Greedy placement, tie break, or order sensitivity is incorrect.");
    require(greedy_cut(Graph{}, {}).cut == 0, "Empty greedy instance failed.");
    std::cout << "Weighted path: greedy cuts 1001 in order 1,2,3,4 and reaches the "
                 "optimum 2001 in order 1,4,3,2. Empty graph also passed.\n";
}

Weight maximum_gain(const Graph& graph, const Partition& side) {
    if (side.empty()) {
        return 0;
    }
    std::vector<Weight> gains(side.size(), 0);
    for (const auto& edge : graph.edges) {
        const Weight delta = side[edge.u] != side[edge.v] ? -edge.weight : edge.weight;
        gains[edge.u] += delta;
        gains[edge.v] += delta;
    }
    return *std::max_element(gains.begin(), gains.end());
}

void validate(const Instance& instance, const Graph& graph, Weight initial, Weight opt,
              Config cfg, const Result& result) {
    require(result.cut == cut_weight(graph, result.side) &&
            initial <= result.cut && result.cut <= graph.total_weight,
            "Invalid final cut on " + instance.id);
    if (cfg.algorithm == Algorithm::greedy) {
        require(2 * result.cut >= graph.total_weight && (opt < 0 || result.cut <= opt),
                "Greedy approximation or exact optimum check failed on " + instance.id);
        return;
    }
    const auto gain = maximum_gain(graph, result.side);
    require(gain <= 0 || (cfg.algorithm == Algorithm::epsilon &&
                         gain * 100 * instance.n < cfg.epsilon_pct * result.cut),
            "Search terminated before its stopping condition on " + instance.id);
    if (opt >= 0) {
        require(result.cut <= opt && result.cut * (200 + cfg.epsilon_pct) >= 100 * opt,
                "Exact optimum check failed on " + instance.id);
    }
    if (cfg.algorithm == Algorithm::kl && graph.total_weight) {
        require(result.trial_flips == result.passes * instance.n &&
                result.passes == result.improved_passes + 1, "Invalid KL counters.");
    }
}

void benchmark(const fs::path& data, const fs::path& output,
               const std::vector<Instance>& instances, bool bonus = false) {
    fs::create_directories(output);
    std::ofstream rows(output / (bonus ? "bonus_runs.csv" : "runs.csv"));
    std::ofstream events;
    if (!bonus) {
        events.open(output / "traces.csv");
        events << "instance_id,start_seed,algorithm,epsilon_pct,event,elapsed_ns,cut,vertex,pass,step\n";
    }
    require(rows.good() && events.good(), "Could not open benchmark outputs.");
    rows << "instance_id,suite,variant,graph_seed,start_seed,algorithm,epsilon_pct,n,m,total_weight,"
            "initial_cut,cut,opt,reference_cut,accepted_flips,kl_passes,kl_improved_passes,"
            "kl_trial_flips,time_r1_ns,time_r2_ns,time_r3_ns,median_ns"
         << (bonus ? ",order_seed\n" : "\n");
    int row_count = 0;
    int instance_count = 0;
    for (const auto& instance : instances) {
        if (bonus && instance.suite != "small" && instance.suite != "size" &&
            instance.suite != "density" && instance.suite != "gset") {
            continue;
        }
        ++instance_count;
        const auto graph = read_graph(data / instance.path);
        require(graph.adjacency.size() == static_cast<std::size_t>(instance.n) &&
                graph.edges.size() == instance.m && graph.total_weight == instance.total_weight,
                "Graph disagrees with manifest: " + instance.id);
        const bool is_case = instance.suite == "case";
        const Weight opt = is_case || instance.suite == "small" ? exact_cut(graph) : -1;
        std::vector<Config> configs(main_configs.begin(), main_configs.end());
        if (bonus) {
            configs.push_back({Algorithm::greedy, 0});
        } else if (instance.suite == "density") {
            for (const int eps : sweep) {
                if (eps != 10) {
                    configs.push_back({Algorithm::epsilon, eps});
                }
            }
        }
        const auto count = configs.size();
        for (std::size_t s = 0; s < (is_case ? 1 : start_seeds.size()); ++s) {
            const int seed = is_case ? 0 : start_seeds[s];
            const auto start = is_case ? Partition{0, 0, 1, 1} : random_start(graph, seed);
            const auto initial = cut_weight(graph, start);
            const int order_seed = 3001 + static_cast<int>(s);
            const auto order = bonus ? random_order(graph, order_seed) : std::vector<int>{};
            const auto run = [&](const Config cfg) {
                return cfg.algorithm == Algorithm::greedy
                    ? greedy_cut(graph, order) : solve(graph, start, cfg.algorithm, cfg.epsilon_pct);
            };
            std::vector<Result> results(count);
            std::vector<Times> timings(count);
            for (std::size_t i = 0; i < count; ++i) {
                const auto cfg = configs[i];
                results[i] = run(cfg);
            }
            // Rotate the order of the three timed repetitions on each start.
            for (std::size_t r = 0; r < Times{}.size(); ++r) {
                for (std::size_t j = 0; j < count; ++j) {
                    const auto i = (j + r + s) % count;
                    const auto cfg = configs[i];
                    const auto begin = timing::now();
                    const auto measured = run(cfg);
                    timings[i][r] = timing::elapsed_ns(begin);
                    require(measured.cut == results[i].cut && measured.side == results[i].side,
                            "Timed repeat is not deterministic.");
                }
            }
            for (std::size_t i = 0; i < count; ++i) {
                const auto cfg = configs[i];
                const auto& result = results[i];
                const bool greedy = cfg.algorithm == Algorithm::greedy;
                const auto starting_cut = greedy ? 0 : initial;
                validate(instance, graph, starting_cut, opt, cfg, result);
                auto sorted = timings[i];
                std::sort(sorted.begin(), sorted.end());
                require(is_case || sorted[1] > 0, "Timer resolution is too low.");
                rows << instance.id << ',' << instance.suite << ',' << instance.variant << ','
                     << instance.seed << ',' << seed << ',' << name(cfg.algorithm) << ','
                     << cfg.epsilon_pct << ',' << instance.n << ',' << instance.m << ','
                     << instance.total_weight << ',' << starting_cut << ',' << result.cut << ','
                     << opt << ',' << instance.reference << ',' << result.accepted_flips << ','
                     << result.passes << ',' << result.improved_passes << ',' << result.trial_flips
                     << ',' << timings[i][0] << ',' << timings[i][1] << ',' << timings[i][2]
                     << ',' << sorted[1];
                if (bonus) {
                    rows << ',' << (greedy ? order_seed : 0);
                }
                rows << '\n';
                ++row_count;
                if (!bonus && (is_case || (instance.id == "gset_G1" && s == 0))) {
                    std::vector<Event> trace;
                    const auto logged = solve(graph, start, cfg.algorithm, cfg.epsilon_pct, &trace, is_case);
                    require(logged.cut == result.cut && logged.side == result.side,
                            "Instrumented solve changed the answer.");
                    for (const auto& event : trace) {
                        events << instance.id << ',' << seed << ',' << name(cfg.algorithm) << ','
                               << cfg.epsilon_pct << ',' << name(event.type) << ',' << event.elapsed_ns
                               << ',' << event.cut << ',' << event.vertex << ',' << event.pass
                               << ',' << event.step << '\n';
                    }
                }
            }
        }
    }
    require(rows.good() && events.good(), "Writing benchmark outputs failed.");
    std::cout << "Produced " << row_count << " validated results from " << instance_count
              << " configurations and " << row_count * Times{}.size() << " timed solves.\n";
}

}  // namespace

int main(int argc, char** argv) {
    try {
        if (argc == 3 && std::string(argv[1]) == "verify") {
            verify(argv[2], read_manifest(argv[2]));
        } else if (argc == 4 && std::string(argv[1]) == "run") {
            benchmark(argv[2], argv[3], read_manifest(argv[2]));
        } else if (argc == 4 && std::string(argv[1]) == "bonus") {
            verify_greedy(argv[2]);
            benchmark(argv[2], argv[3], read_manifest(argv[2]), true);
        } else {
            std::cerr << "Usage: maxcut verify DATA_DIR | maxcut (run | bonus) DATA_DIR RESULTS_DIR\n";
            return 2;
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
