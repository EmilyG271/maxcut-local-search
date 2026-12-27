#include "maxcut.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>

using namespace maxcut;

void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

int main() {
    const Graph cycle = read_graph("data/case/cycle4.txt");
    const Partition trap{0, 0, 1, 1};
    require(exact_cut(cycle) == 10 && cut_weight(cycle, trap) == 6, "Unexpected cycle weights");
    require(solve(cycle, trap, Algorithm::flip).cut == 6, "Single flip left a local optimum");

    std::vector<Event> trace;
    const Result kl = solve(cycle, trap, Algorithm::kl, 0, &trace, true);
    require(kl.cut == 10 && cut_weight(cycle, kl.side) == 10, "KL missed the two-flip improvement");
    std::vector<Weight> trials;
    for (const Event& event : trace) {
        if (event.type == EventType::trial) {
            trials.push_back(event.cut);
        }
    }
    require(trials.size() >= 2 && trials[0] == 5 && trials[1] == 10, "Unexpected KL trial prefix");

    for (std::uint64_t seed = 2001; seed <= 2005; ++seed) {
        const Partition start = random_start(cycle, seed);
        const Result flip = solve(cycle, start, Algorithm::flip);
        const Result epsilon = solve(cycle, start, Algorithm::epsilon, 0);
        require(flip.cut == epsilon.cut && flip.side == epsilon.side
                && flip.accepted_flips == epsilon.accepted_flips, "Epsilon zero differs from single flip");
    }

    const Graph path = read_graph("data/case/greedy_tight.txt");
    require(greedy_cut(path, {0, 1, 2, 3}).cut == 1001, "Greedy tight example changed");
    require(greedy_cut(path, {0, 3, 2, 1}).cut == exact_cut(path), "Greedy missed the path optimum");
    std::cout << "Max-Cut smoke tests passed.\n";
}
