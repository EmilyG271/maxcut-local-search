"""Compile, verify, and rerun the benchmark on the archived edge lists."""

import argparse
import json
from pathlib import Path
import platform
import subprocess


ROOT = Path(__file__).resolve().parents[1]
FLAGS = ["-std=c++17", "-O2", "-DNDEBUG", "-Wall", "-Wextra", "-Wpedantic"]


def cpu_name():
    if platform.system() == "Windows":
        import winreg
        with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE,
                            r"HARDWARE\DESCRIPTION\System\CentralProcessor\0") as key:
            return winreg.QueryValueEx(key, "ProcessorNameString")[0].strip()
    return platform.processor() or platform.machine()


def main(compiler, bonus, output_dir):
    windows = platform.system() == "Windows"
    build = ROOT / "build"
    results = output_dir or ROOT / ("reproduced_bonus" if bonus else "reproduced_main")
    build.mkdir(exist_ok=True)
    results.mkdir(exist_ok=True)
    executable = build / ("maxcut.exe" if windows else "maxcut")
    subprocess.run([compiler, *FLAGS, "src/maxcut.cpp", "src/benchmark.cpp",
                    "-o", str(executable)], cwd=ROOT, check=True)
    version = subprocess.check_output([compiler, "--version"], text=True).splitlines()[0]
    if bonus:
        verification = subprocess.check_output(
            [str(executable), "bonus", "data", "results"], cwd=ROOT, text=True,
        )
        (results / "bonus_verification.txt").write_text(verification, encoding="utf-8")
        print(verification, end="", flush=True)
    else:
        verification = subprocess.check_output(
            [str(executable), "verify", "data"], cwd=ROOT, text=True,
        )
        (results / "verification.txt").write_text(verification, encoding="utf-8")
        print(verification, end="", flush=True)
        subprocess.run([str(executable), "run", "data", "results"], cwd=ROOT, check=True)
    environment = {
        "cpu": cpu_name(),
        "os": f"{platform.system()} {platform.version()}",
        "compiler": version,
        "options": " ".join(FLAGS),
        "timer": "QueryPerformanceCounter" if windows else "std::chrono::steady_clock",
        "repetitions": 3,
    }
    environment_file = "bonus_environment.json" if bonus else "environment.json"
    (results / environment_file).write_text(
        json.dumps(environment, indent=2) + "\n", encoding="utf-8",
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", default="g++")
    parser.add_argument("--bonus", action="store_true",
                        help="Compare sequential greedy with the three local searches.")
    parser.add_argument("--output-dir", type=Path)
    opts = parser.parse_args()
    main(opts.compiler, opts.bonus, opts.output_dir)
