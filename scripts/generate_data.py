"""Write the exact edge lists and manifest used by the benchmark."""

import argparse
import csv
from pathlib import Path
import random
from urllib.request import urlopen


ROOT = Path(__file__).resolve().parents[1]
GSET = "https://web.stanford.edu/~yyye/yyye/Gset/"
REFERENCES = {"G1": 11624, "G14": 3064, "G22": 13359}
GRAPH_SEEDS = range(1001, 1009)


def topology(n, probability, seed, bipartite=False):
    """Use independent streams for edge inclusion and weight quantiles."""
    links = random.Random(seed)
    weights = random.Random(seed + 10_000)
    return [
        (u, v, weights.random())
        for u in range(1, n + 1)
        for v in range(u + 1, n + 1)
        if (not bipartite or u <= n // 2 < v) and links.random() < probability
    ]


def weighted(edges, maximum, multiplier=1):
    return [(u, v, multiplier * (1 + int(q * maximum))) for u, v, q in edges]


def write_graph(path, n, edges):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", encoding="ascii", newline="\n") as stream:
        stream.write(f"{n} {len(edges)}\n")
        stream.writelines(f"{u} {v} {w}\n" for u, v, w in edges)


def read_gset(path, name):
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        with urlopen(GSET + name, timeout=25) as response:
            raw = response.read()
    else:
        raw = path.read_bytes()
    lines = raw.decode("ascii").splitlines()
    n, m = map(int, lines[0].split())
    edges = [tuple(map(int, line.split())) for line in lines[1:] if line.strip()]
    if len(edges) != m or any(not (1 <= u <= n and 1 <= v <= n and u != v and w == 1) for u, v, w in edges):
        raise ValueError(f"Unexpected Gset edge list for {name}")
    if not path.exists():
        path.write_bytes(raw)
    return n, edges


def generate(folder):
    manifest = []

    def add(suite, variant, seed, n, edges, *, existing=None, reference=0):
        name = f"{variant}_{seed}" if seed else variant
        path = existing or f"{suite}/{name}.txt"
        if existing is None:
            write_graph(folder / path, n, edges)
        manifest.append((f"{suite}_{name}", suite, variant, seed, path, n,
                         len(edges), sum(edge[2] for edge in edges), reference))
        return path

    for seed in GRAPH_SEEDS:
        for label, p in [("er25", .25), ("er65", .65), ("bipartite", .50)]:
            edges = topology(16, p, seed, bipartite=label == "bipartite")
            for weights, maximum in [("unit", 1), ("weighted", 20)]:
                add("small", f"{label}_{weights}", seed, 16, weighted(edges, maximum))
        for n in (64, 128, 256, 512, 1024):
            edges = topology(n, 16 / (n - 1), seed)
            add("size", str(n), seed, n, weighted(edges, 20))
        for density in ("0.02", "0.05", "0.10", "0.20"):
            edges = topology(512, float(density), seed)
            base_path = add("density", density, seed, 512, weighted(edges, 20))
            if density == "0.05":
                for factor in (1, 10, 1000):
                    add("weights", f"scale_{factor}", seed, 512, weighted(edges, 20, factor),
                        existing=base_path if factor == 1 else None)
                for maximum in (1, 20, 1000):
                    add("weights", f"range_{maximum}", seed, 512, weighted(edges, maximum),
                        existing=base_path if maximum == 20 else None)

    for name, reference in REFERENCES.items():
        path = f"gset/{name}.txt"
        n, edges = read_gset(folder / path, name)
        add("gset", name, 0, n, edges, existing=path, reference=reference)

    add("case", "cycle4", 0, 4, [(1, 2, 2), (2, 3, 3), (3, 4, 2), (1, 4, 3)])
    write_graph(folder / "case/greedy_tight.txt", 4, [(1, 4, 1000), (2, 3, 1), (3, 4, 1000)])
    with (folder / "manifest.csv").open("w", encoding="ascii", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow(["instance_id", "suite", "variant", "graph_seed", "path",
                         "n", "m", "total_weight", "reference_cut"])
        writer.writerows(manifest)
    print(f"Prepared {len(manifest)} configurations from {len({row[4] for row in manifest})} edge lists.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=ROOT / "data")
    generate(parser.parse_args().output)
