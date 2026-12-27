"""Fetch the nine Gset inputs from Stanford and verify every SHA-256 digest."""

import argparse
import csv
from hashlib import sha256
from pathlib import Path
from urllib.request import urlopen


ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=ROOT / 'data/gset')
    output = parser.parse_args().output
    output.mkdir(parents=True, exist_ok=True)
    with (ROOT / 'data/gset_references.csv').open(newline='', encoding='ascii') as stream:
        for row in csv.DictReader(stream):
            target = output / (row['graph'] + '.txt')
            if target.is_file():
                data = target.read_bytes()
            else:
                with urlopen(row['data_url'], timeout=35) as response:
                    data = response.read()
            if sha256(data).hexdigest() != row['sha256']:
                raise ValueError(f'{target.name} has a different digest from the benchmark input.')
            if not target.is_file():
                target.write_bytes(data)
            print(f'Verified {target.name}')


if __name__ == '__main__':
    main()
