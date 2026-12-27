"""Validate the archived repetitions, summarize medians, and plot four-way Gset results."""

import argparse
from collections import defaultdict
import csv
from hashlib import sha256
from pathlib import Path
from statistics import median

import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt


ROOT = Path(__file__).resolve().parents[1]
STYLES = {
    'greedy': ('Greedy', '#C66017', 'D'),
    'flip': ('Single flip', '#1674AF', 'o'),
    'epsilon': ('ε = 0.10', '#16816D', 's'),
    'kl': ('KL', '#A33D70', '^'),
}


def read_csv(path):
    with path.open(newline='', encoding='ascii') as stream:
        return list(csv.DictReader(stream))


def summarize(results):
    sources = read_csv(ROOT / 'data/gset_references.csv')
    sources_by_graph = {row['graph']: row for row in sources}
    groups = defaultdict(list)
    raw = read_csv(results / 'gset_runs.csv')
    if len(raw) != len(sources) * len(STYLES) * 5:
        raise ValueError('Expected one result per graph, solver and start or order.')
    for run in raw:
        graph, solver = run['variant'], run['algorithm']
        src = sources_by_graph[graph]
        assert run['suite'] == 'gset' and run['instance_id'] == 'gset_' + graph
        assert all(run[k] == src[k] for k in ('n', 'm', 'reference_cut'))
        assert int(run['opt']) == -1 and int(run['total_weight']) == int(src['m'])
        assert int(run['epsilon_pct']) == (10 if solver == 'epsilon' else 0)
        assert int(run['order_seed']) == (int(run['start_seed']) + 1000 if solver == 'greedy' else 0)
        assert int(run['initial_cut']) <= int(run['cut']) <= int(src['m'])
        times = [int(run[f'time_r{i}_ns']) for i in (1, 2, 3)]
        assert min(times) > 0 and median(times) == int(run['median_ns'])
        groups[graph, solver].append(run)

    summary = []
    for src in sources:
        graph = src['graph']
        assert sha256((ROOT / f'data/gset/{graph}.txt').read_bytes()).hexdigest() == src['sha256']
        ref = int(src['reference_cut'])
        for solver in STYLES:
            runs = groups[graph, solver]
            assert sorted(int(run['start_seed']) for run in runs) == list(range(2001, 2006))
            cuts = [int(run['cut']) for run in runs]
            cut = median(cuts)
            time = median(int(run['median_ns']) for run in runs)
            summary.append({'graph': graph, 'group': src['group'], 'status': src['status'],
                            'n': int(src['n']), 'm': int(src['m']), 'reference_cut': ref,
                            'algorithm': solver, 'median_cut': cut, 'cut_percent_ref': 100 * cut / ref,
                            'median_ns': time, 'median_ms': time / 1_000_000,
                            'min_cut': min(cuts), 'max_cut': max(cuts)})
    with (results / 'gset_summary.csv').open('w', newline='', encoding='ascii') as stream:
        writer = csv.DictWriter(stream, fieldnames=summary[0])
        writer.writeheader()
        writer.writerows(summary)
    return summary


def plot(summary, figure_dir):
    figure_dir.mkdir(parents=True, exist_ok=True)
    plt.rcParams.update({'font.family': 'DejaVu Sans', 'font.size': 10, 'pdf.fonttype': 42,
                         'svg.fonttype': 'none', 'axes.spines.top': False, 'axes.spines.right': False})
    fig, axes = plt.subplots(2, 1, figsize=(7.3, 5.3), sharex=True,
                             gridspec_kw={'hspace': .38})
    slots = [0, 1, 2, 3.7, 4.7, 5.7, 7.4, 8.4, 9.4]
    for i, (key, (label, color, point)) in enumerate(STYLES.items()):
        values = [row for row in summary if row['algorithm'] == key]
        for ax, measure in zip(axes, ('cut_percent_ref', 'median_ms')):
            for start in range(0, len(values), 3):
                end = start + 3
                ax.plot(slots[start:end], [row[measure] for row in values[start:end]],
                        label=label if start == 0 else None, color=color, marker=point,
                        markersize=4.9, linewidth=1.45, zorder=3 + i)
    axes[0].set_ylabel('Published reference (%)')
    axes[0].axhline(100, color='#727a82', linewidth=.8, linestyle='--')
    y_min = min(row['cut_percent_ref'] for row in summary)
    axes[0].set_ylim(y_min - .65, 100.6)
    axes[1].set_yscale('log')
    axes[1].set_ylabel('Solve time (ms, log scale)')
    axes[1].set_xticks(slots, [row['graph'] for row in summary if row['algorithm'] == 'kl'])
    for ax in axes:
        ax.set_xlim(-.45, 9.85)
        ax.axvspan(2.85, 6.55, color='#f1f4f6', zorder=0)
        ax.grid(axis='y', color='#d6dde4', linewidth=.55, alpha=.8)
    for x, label in zip((1, 4.7, 8.4), ('800 vertices, 19,176 edges', '800 vertices, ~4,700 edges',
                                             '2,000 vertices, 19,990 edges')):
        axes[1].text(x, -.19, label, ha='center', transform=axes[1].get_xaxis_transform(), fontsize=9)
    handles, labels = axes[0].get_legend_handles_labels()
    fig.legend(handles, labels, loc='upper center', ncol=4, frameon=False, bbox_to_anchor=(.54, .995))
    fig.subplots_adjust(left=.135, right=.99, top=.88, bottom=.145)
    fig.savefig(figure_dir / 'gset_quality_time.pdf')
    fig.savefig(figure_dir / 'gset_quality_time.svg')
    plt.close(fig)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--results-dir', type=Path, default=ROOT / 'reproduced_gset')
    parser.add_argument('--figure-dir', type=Path, default=ROOT / 'reproduced_gset/figures')
    args = parser.parse_args()
    table = summarize(args.results_dir)
    plot(table, args.figure_dir)
    print(f'Wrote {len(table)} graph/algorithm summaries and two vector figure formats.')
