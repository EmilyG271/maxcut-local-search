# Local Search for Maximum Cut

Experimental report

### Abstract

We compare single flip, ε-threshold flip and a Kernighan-Lin (KL) neighborhood for weighted Maximum Cut. Controlled experiments use 48 small graphs with exact optima, random graphs with varied size, density and weights, and nine public Gset instances. A four-cycle shows why KL can improve a cut even when every single flip loses weight. Paired runs relate early stopping and the cost of searching a larger neighborhood to measured solution quality. We also prove a 2-approximation for sequential greedy and give a path that approaches the bound. Greedy and KL reached the exact optimum on 22.92% and 86.25% of small-graph runs, respectively. Greedy had the shortest median solve time on every Gset instance in two four-way batches, while KL had the largest median cuts.

## 1. Problem and local search methods

For an undirected graph with positive integer edge weights, weighted Maximum Cut asks for a partition with the largest total weight of crossing edges. Let *n* = |*V*|, *m* = |*E*|, *W* be total edge weight, *C* be current cut weight, and OPT be the maximum cut weight. Computing OPT is NP-hard [1].

**Single flip.** Let *s*(*v*) and *c*(*v*) be the weights incident to *v* on same-side and crossing edges. A flip exchanges these contributions, so Δ(*v*) = *s*(*v*) − *c*(*v*). Counting each edge at both ends gives Σ Δ(*v*) = 2(*W* − *C*) − 2*C* = 2*W* − 4*C*. Flip the vertex with the largest gain while it is positive. At termination Σ Δ(*v*) ≤ 0, so *C* ≥ *W*/2 ≥ OPT/2. Each accepted flip adds at least one unit, giving at most *W* − *C*<sub>0</sub> flips and an *O*(*W*) iteration bound [1].

**ε-threshold flip.** Accept the best gain only when it is positive and at least ε*C*/*n*. At termination with ε > 0 and *C* > 0, each gain is below ε*C*/*n*. Hence 2*W* − 4*C* < ε*C*. Rearranging gives *C* ≥ *W*/(2 + ε/2) ≥ OPT/(2 + ε/2), implying the (2 + ε)-approximation. Each accepted flip gives *C*<sub>t+1</sub> ≥ (1 + ε/*n*)*C*<sub>t</sub>. After *t* flips, *C*<sub>0</sub>(1 + ε/*n*)<sup>t</sup> ≤ *W*. Taking logs gives *O*((*n*/ε) log(*W*/*C*<sub>0</sub>)) flips for 0 < ε ≤ 1. When ε = 0 it follows the single-flip path [1].

**Kernighan-Lin (KL).** In each pass, try the best unlocked vertex and lock it, even if the gain is negative. If *g*<sub>i</sub> is the gain evaluated just before trial *i*, the first *k* trials change the cut by *G*<sub>k</sub> = Σ<sub>i≤k</sub> *g*<sub>i</sub>. Commit the shortest prefix with maximum *G*<sub>k</sub> if it is positive, and undo the suffix. The first trial has the best single gain, so a failed pass implies all single gains are nonpositive. The same *W*/2 floor therefore applies. Each of the three solvers breaks vertex-selection ties by smallest ID [1].

![Figure 1](figures/01_kl_cycle.svg)

**Figure 1.** Every single flip at the initial cut of 6 loses one unit. KL tries vertices 0 and 3 with gains −1 and +5, and commits the two-step prefix to reach 10 = OPT.

## 2. Bonus method: sequential greedy

### Placement rule

Start with empty sets *A* and *B*. Process a fixed vertex order *v*<sub>1</sub>, …, *v*<sub>n</sub>. At step *i*, let *a*<sub>i</sub> and *b*<sub>i</sub> be the total weights from *v*<sub>i</sub> to previously placed vertices in *A* and *B*, respectively. Placing the vertex in *A* cuts *b*<sub>i</sub> of new weight. Placing it in *B* cuts *a*<sub>i</sub>. Choose the larger increase and use *A* to break ties. Each adjacency entry is scanned once, giving *O*(*n* + *m*) time and *O*(*n*) additional space.

### Proof of the 2-approximation

**Account for every edge.** Let *C*<sub>i</sub> be the cut weight among the first *i* placed vertices, so *C*<sub>0</sub> = 0 and *C*<sub>n</sub> is the final cut. An edge {*v*<sub>j</sub>, *v*<sub>i</sub>} with *j* < *i* first has both endpoints assigned at step *i*. Its weight appears in exactly one of *a*<sub>i</sub> and *b*<sub>i</sub>. Thus Σ (*a*<sub>i</sub> + *b*<sub>i</sub>) = *W*, summing over all steps.

**Sum the chosen gains.** At step *i*, earlier placements are fixed, so *C*<sub>i</sub> − *C*<sub>i−1</sub> = max(*a*<sub>i</sub>, *b*<sub>i</sub>). Using max(*a*, *b*) = (*a* + *b* + |*a* − *b*|)/2 and summing gives

**C<sub>greedy</sub> = W/2 + ½ Σ |a<sub>i</sub> − b<sub>i</sub>| ≥ W/2 ≥ OPT/2.**

The last inequality follows from nonnegative weights and OPT ≤ *W*. The proof applies to every order and any tie rule. The imbalance sum shows how an order can affect the weight above the guaranteed half.

### A path that approaches the bound

Consider the path 1-4-3-2 with weights *M*, *M*, and 1 in path order, where *M* > 0. With order (1, 2, 3, 4), vertices 1 and 2 enter *A* on ties. Vertex 3 enters *B* and cuts weight 1. Vertex 4 sees weight *M* on both sides and enters *A*, adding *M*. The path is bipartite, so all edges can cross and OPT = 2*M* + 1. The ratio OPT / *C*<sub>greedy</sub> = (2*M* + 1)/(*M* + 1) tends to 2 as *M* grows. With order (1, 4, 3, 2), each vertex after the first goes opposite its predecessor and greedy attains OPT. The archived check at *M* = 1,000 gives 1,001 versus 2,001.

## 3. Experimental design

The main experiment used 172 graph configurations, 3,528 solver/input records and 10,584 timings. Each random setting used eight graph seeds (1001-1008) and five shared partition seeds (2001-2005) to isolate the search rule. A zero cut on a graph with edges was replaced by the cut isolating a maximum-weighted-degree vertex, ensuring a positive start for ε.

**Exact optima.** We use 16 vertices so enumeration needs only 2<sup>15</sup> partitions after fixing one vertex's side. Erdős-Rényi graphs at *p* = 0.25 and 0.65 contrast sparse and dense connectivity. Random bipartite graphs with two sides of eight and cross-edge probability 0.50 provide instances where OPT = *W*. Each topology is reused for unit weights and uniform integer weights in [1, 20] to test both tied and varied gains.

**Size, density, and ε.** The size suite increases *n* from 64 to 1,024 with *p* = 16/(*n* − 1), so expected average degree stays at 16. The density suite fixes *n* = 512 and uses *p* = 0.02, 0.05, 0.10 and 0.20 to change the edge count. Both use uniform integer weights in [1, 20]. Reusing each density graph and start for ε = 0, 0.01, 0.05, 0.10, 0.25, 0.50 and 1.00 isolates early stopping. The main comparison uses ε = 0.10.

**Weight controls and mechanism.** The *p* = 0.05 graphs are reused. Multipliers 1, 10 and 1,000 change *W* while preserving the ordering of gains. Remapping the same edge quantiles to [1, 1], [1, 20] and [1, 1000] can change relative weights and ties. The fixed-start four-cycle tests whether KL can cross a one-flip local optimum.

**Public benchmarks.** The nine unit-weight Gset instances fall into three groups. G1–G3 have 800 vertices and 19,176 edges. G14–G16 have 800 vertices and about 4,700 edges. G22–G24 have 2,000 vertices and 19,990 edges [2]. Adding two graphs per group lets us check whether the original observations recur at comparable sizes.

**Four-way comparison.** The original four-way run used 123 configurations, including G1, G14 and G22. The nine-graph benchmark re-ran all four solvers together in two identical batches, separately from those timings. Each batch has 180 records and 540 measured solves. Local searches share five starts. Greedy uses five orders (seeds 3001–3005).

**Measures.** We report exact hits and gaps 100(1 − *C*/OPT) on small graphs, *C*/*W* on larger graphs, and *C*/*C*<sub>ref</sub> on Gset [3]. After warm-up, three serial repeats rotate solver order and time initialization and solving. Input preparation, independent validation and tracing run outside the timer. We summarize repeats, starts and graphs by successive medians where applicable.

**Environment.** Intel(R) Core(TM) Ultra 7 255H, Windows 10.0.26300, g++ (tdm64-1) 9.2.0, C++17 and `-O2 -DNDEBUG`. The timer was QueryPerformanceCounter.

## 4. Results for local search

### 4.1. Exact optima on small graphs

![Figure 2](figures/02_exact_gaps.svg)

**Figure 2.** Each dot is the median gap of five starts on one graph. Boxes summarize eight graphs per setting.

Single flip, ε = 0.10 and KL hit OPT on 114, 108 and 207 of 240 starts, respectively (47.50%, 45.00%, 86.25%). Their smallest observed *C*/OPT values were 70.00%, 70.00% and 86.21%, above their respective theoretical floors of 50%, about 48.78%, and 50%. Those floors constrain solution value. The hit rate counts runs at exactly 100% of OPT.

For dense unit-weight graphs, single flip hit OPT on 7/40 starts and KL on 32/40. For unit-weight bipartite graphs, with all edges across the planted partition, the counts were 33/40 and 40/40. Across all starts, KL improved on single flip in 108 runs and tied in 132. Group moves can escape traps like Figure 1, though the two searches can follow different paths and end at different local optima. The ε solver ended with lower cuts on 19 starts. On 6 of these, the omitted suffix would have reached OPT. This is the expected effect of truncating the same path.

The planted bipartition supplies a configuration that cuts all edges. In the general random graphs, odd cycles create incompatible edge choices and different cuts can be locally stable. These structural differences help explain why one guarantee can coexist with different observed hit rates across the graph families.

A 16-vertex unit-weight graph has *C* ≤ 120, so 0.10*C*/16 ≤ 0.75. Every positive integer gain clears that threshold. The ε and single-flip solvers returned the same cut on all 120 unit-weight starts. Their differences occurred on weighted graphs, where the threshold can exceed a positive gain.

### 4.2. Scale and density

![Figure 3](figures/03_scaling.svg)

**Figure 3.** Median time and interquartile range over eight graphs. Density groups are placed at their median edge count.

At 1,024 vertices, KL took 21.37 ms versus 0.784 ms for single flip (27.3×). It added 1.71 percentage points of *W* on paired runs. At the densest 512-vertex setting its gain was 0.47 points. The two suites separate more vertices to scan from more incident edges to update. Under the implemented linear scan, a KL pass does *n* selections costing *O*(*n*<sup>2</sup>) together, and its trial flips and rollback cost *O*(*m* + *n*). A failed pass incurs that work too. The iteration bounds in Section 1 allow a range of actual move counts, so timing is interpreted with graph size and the work per selection.

### 4.3. Threshold and weight controls

![Figure 4](figures/04_epsilon_tradeoff.svg)

**Figure 4.** Cells summarize paired starts. Loss is in percentage points of total edge weight and time is divided by solve time at ε = 0.

At ε = 0.10, the sparse (*p* = 0.02) and dense (*p* = 0.20) groups lost 0.47 and 0.64 points of *W*, respectively, and accepted 9.0% and 33.0% fewer flips. For the dense group at ε = 0.25, 58.3% fewer flips gave 0.65× the baseline time and 1.90 points of loss. The larger threshold shortens the same best-improvement path. Time savings also depend on the edges touched by the omitted moves and on fixed initialization costs.

![Figure 5](figures/05_weight_controls.svg)

**Figure 5.** Median committed flips over eight graphs. The run records include KL trial counts.

Under uniform scaling, every gain and the threshold ε*C*/*n* scale by the same factor. This preserves vertex choices and stopping decisions. All 240 path checks retained the same moves, final partitions, and *C*/*W*. A larger *W* makes the worst-case bound looser for these rescaled instances. With relative weights changed, single flip's median accepted count moved from 172.5 at unit weight to 197.5 at maximum weight 1,000.

### 4.4. Public benchmarks

**Table 1.** Each solver cell gives the percentage of the published reference cut and solve time in milliseconds. Both are medians over five starts or orders from the first nine-graph batch.

| Graph | Ref. | Greedy | Single flip | ε = 0.10 | KL |
| --- | :---: | :---: | :---: | :---: | :---: |
| **G1** | 11,624 | 94.70 / 0.137 | 97.25 / 0.256 | 96.64 / 0.239 | 99.06 / 6.254 |
| **G2** | 11,620 | 94.86 / 0.160 | 97.62 / 0.301 | 97.07 / 0.284 | 98.98 / 7.415 |
| **G3** | 11,622 | 94.79 / 0.172 | 97.58 / 0.338 | 96.96 / 0.282 | 99.09 / 8.694 |
| **G14** | 3,064 | 93.51 / 0.059 | 95.43 / 0.127 | 95.43 / 0.121 | 98.20 / 7.405 |
| **G15** | 3,050 | 93.51 / 0.059 | 95.05 / 0.131 | 95.05 / 0.132 | 98.03 / 5.996 |
| **G16** | 3,052 | 93.41 / 0.062 | 95.35 / 0.142 | 95.35 / 0.139 | 98.53 / 7.849 |
| **G22** | 13,359 | 92.34 / 0.259 | 95.77 / 0.933 | 95.77 / 0.865 | 98.01 / 56.692 |
| **G23** | 13,344 | 92.67 / 0.356 | 95.77 / 1.803 | 95.77 / 1.749 | 98.29 / 83.173 |
| **G24** | 13,337 | 92.70 / 0.818 | 95.65 / 3.607 | 95.65 / 3.548 | 98.39 / 223.239 |

![Figure 6](figures/06_gset_convergence.svg)

**Figure 6.** A separate traced solve on G1 from seed 2001. Markers indicate termination. Time is linear up to 0.1 ms and logarithmic thereafter.

KL had the highest median cut on all nine graphs. Its gain over single flip was 1.37–1.82, 2.77–3.18 and 2.24–2.74 percentage points of the reference across the three groups. At ε = 0.10 the median cut matched single flip on six graphs. The denser 800-vertex group G1–G3 had lower medians after early stopping. Figure 6 shows why the committed KL cut can stay flat between improvements.

The reference is a published feasible cut, so *C*<sub>ref</sub> ≤ OPT. We use Table 12 of [3] with G24 taken from the original BLS table [4]. Using 13,377 from [3] in place of 13,337 lowers G24's shares by at most 0.29 percentage points and preserves the rankings.

## 5. Bonus results: quality, order, and speed

![Figure 7](figures/07_greedy_quality_scaling.svg)

**Figure 7.** The left panel shows each small graph's median gap over five repeats. The right panel shows median solve time and the middle half of graph medians.

**Table 2.** Exact hits count individual runs. Gaps summarize per-graph medians.

| Method | Exact hits | Median gap to OPT |
| --- | :---: | :---: |
| Greedy | 55/240 (22.92%) | 6.56% |
| Single flip | 114/240 (47.50%) | 1.63% |
| ε = 0.10 | 108/240 (45.00%) | 1.87% |
| KL | 207/240 (86.25%) | 0.00% |

**Quality and order.** Greedy's lowest observed *C*/OPT on the 240 small runs was 69.78%. Its lowest *C*/*W* over all 615 runs was 55.06%. Both are above the 50% floor. The exact-hit rate in Table 2 measures how often the algorithm reaches 100% of OPT. Greedy fixes early placements, whereas local search can revise them. The median within-graph spread between the best and worst of five orders was 10.41 percentage points of OPT, consistent with the order dependence in Section 2.

**Speed and quality.** At 1,024 vertices, greedy took 0.174 ms and cut 64.91% of *W*. Single flip took 0.786 ms and cut 67.85%. The ε method took 0.720 ms for 67.29%, and KL took 26.47 ms for 69.63%. The cost difference is consistent with one adjacency scan versus repeated searches for gains. Greedy's *C*/*W* fell from 68.41% at *p* = 0.02 to 55.60% at *p* = 0.20. The identity in Section 2 implies that side imbalances accounted for a smaller share of total weight in the denser group.

### 5.1. Repeated orders and public benchmarks

**Repeated orders.** On the eight 1,024-vertex graphs, taking the best of five orders raised the median *C*/*W* from 64.82% for the first order to 65.33%. Median cumulative solve time rose from 0.177 to 0.918 ms. These are reaggregated run records, with the individual solve times summed per graph. Keeping a maximum over more orders can only improve or preserve quality. The measured increment is small in this group, and the worst-case half-weight guarantee still applies.

![Figure 8](figures/gset_quality_time.svg)

**Figure 8.** Median quality and solve time from Table 1. The dashed line marks the published reference. Lines connect graphs within each group.

Greedy was fastest on all nine instances in both batches and reached 92.34–94.86% of the published references. KL reached 98.01–99.09% and took 24.5–61.9 times as long as single flip in the first batch. For example, on G22 greedy cut 12,336 in 0.259 ms and KL cut 13,093 in 56.692 ms. All paired reruns returned the same cuts. Absolute runtimes and the speed ordering of the two flip methods varied across batches.

## 6. Discussion and conclusion

The local-search guarantees explain the minimum cut quality and termination rules. Observed exact-hit rates also depend on topology, weights and starting partition. Single flip is a low-cost starting point for comparison. ε controls how much of its path to explore. KL spends more time testing prefixes and gave the strongest median cuts in the benchmark. Its advantage varies with the graph and the cost of each pass.

Greedy gives a half-weight guarantee in one scan. It often yielded a smaller cut than the search methods, and the weighted path and repeated orders show why the processing order matters. The reported timing and quality trade-offs are for these graphs, five starts or orders per graph, and this implementation.

The random-graph settings provide controlled comparisons, and the nine Gset instances broaden the evaluation. Each Gset group has three graphs. The group comparisons describe these tested instances. The reported interquartile ranges describe variation across graphs, and the 240 small-graph starts include five observations from each of the same 48 graphs.

### References

[1] A. Gupta. CMU 15-854, Lecture 7, 2005. [Local Search: Max Cut Revisited and k-Median.](https://www.cs.cmu.edu/afs/cs/academic/class/15854-f05/www/scribe/lec07.pdf)

[2] Y. Ye. Stanford University. [Gset benchmark edge lists.](https://web.stanford.edu/~yyye/yyye/Gset/)

[3] U. U. Acikalin, A. M. Ferber, and C. P. Gomes. ICLR 2025, Table 12. [Learning to Explore and Exploit with GNNs for Unsupervised Combinatorial Optimization.](https://proceedings.iclr.cc/paper_files/paper/2025/file/e944bacecce6b06374ac39b260348db0-Paper-Conference.pdf#page=19)

[4] U. Benlic and J.-K. Hao. 2013. [Breakout Local Search for the Max-Cut Problem, Table 2.](https://leria-info.univ-angers.fr/~jinkao.hao/papers/BenlicHaoMaxCut2012.pdf#page=13)
