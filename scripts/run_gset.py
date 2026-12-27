"""Compile and run the four-solver comparison on the nine archived graphs."""

import argparse
import json
import platform
from shutil import copytree, copyfile
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory


ROOT = Path(__file__).resolve().parents[1]
FLAGS = ('-std=c++17', '-O2', '-DNDEBUG', '-Wall', '-Wextra', '-Wpedantic')


def processor_name():
    if platform.system() != 'Windows':
        return platform.processor() or platform.machine()
    import winreg
    with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE,
                        r'HARDWARE\DESCRIPTION\System\CentralProcessor\0') as key:
        return winreg.QueryValueEx(key, 'ProcessorNameString')[0].strip()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--compiler', default='g++')
    parser.add_argument('--output-dir', type=Path, default=ROOT / 'reproduced_gset')
    args = parser.parse_args()
    output = args.output_dir.resolve()
    output.mkdir(parents=True, exist_ok=True)
    compiler = subprocess.check_output([args.compiler, '--version'], text=True).splitlines()[0]
    windows = platform.system() == 'Windows'
    with TemporaryDirectory() as build:
        exe = Path(build) / ('maxcut.exe' if windows else 'maxcut')
        subprocess.run([args.compiler, *FLAGS, 'src/maxcut.cpp', 'src/benchmark.cpp', '-o', str(exe)],
                       cwd=ROOT, check=True)
        data = Path(build) / 'data'
        copytree(ROOT / 'data/gset', data / 'gset')
        copytree(ROOT / 'data/case', data / 'case')
        copyfile(ROOT / 'data/gset_manifest.csv', data / 'manifest.csv')
        verification = subprocess.check_output([str(exe), 'bonus', str(data), str(output)],
                                               cwd=ROOT, text=True)
    (output / 'bonus_runs.csv').replace(output / 'gset_runs.csv')
    (output / 'gset_verification.txt').write_text(verification, encoding='utf-8')
    environment = {'platform': platform.platform(), 'cpu': processor_name(), 'compiler': compiler,
                   'flags': list(FLAGS), 'repeats': 3,
                   'timer': 'QueryPerformanceCounter' if windows else 'std::chrono::steady_clock'}
    (output / 'gset_environment.json').write_text(json.dumps(environment, indent=2) + '\n', encoding='utf-8')
    print(verification, end='')


if __name__ == '__main__':
    main()
