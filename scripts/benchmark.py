#!/usr/bin/env python3
"""Executa o monitor N vezes e calcula estatisticas de tempo.

Uso:
    python3 scripts/benchmark.py
    python3 scripts/benchmark.py --runs 20
    python3 scripts/benchmark.py --runs 10 --input data/input.csv
    python3 scripts/benchmark.py --warmup 1 --runs 20 --quiet
"""

from __future__ import annotations

import argparse
import re
import statistics
import subprocess
import sys
import time
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_EXECUTABLE = ROOT / "monitor"
DEFAULT_INPUT = ROOT / "data" / "input.csv"

PATTERNS = {
    "etapa1": re.compile(r"Etapa 1 - .+?:\s+([\d.]+)s"),
    "etapa2": re.compile(r"Etapa 2 - .+?:\s+([\d.]+)s"),
    "etapa3": re.compile(r"Etapa 3 - .+?:\s+([\d.]+)s"),
    "etapa4": re.compile(r"Etapa 4 - .+?:\s+([\d.]+)s"),
    "total": re.compile(r"TEMPO TOTAL:\s+([\d.]+)s"),
}

LABELS = {
    "etapa1": "Etapa 1 - Leitura/Pre-processamento",
    "etapa2": "Etapa 2 - Analise de frequencias",
    "etapa3": "Etapa 3 - Indice invertido",
    "etapa4": "Etapa 4 - Analise de similaridade",
    "total": "TEMPO TOTAL",
    "wall": "Tempo de parede (subprocess)",
}


@dataclass
class RunResult:
    run_number: int
    times: dict[str, float] = field(default_factory=dict)
    return_code: int = 0
    error: str = ""


def parse_times(output: str) -> dict[str, float]:
    times: dict[str, float] = {}
    for key, pattern in PATTERNS.items():
        match = pattern.search(output)
        if match:
            times[key] = float(match.group(1))
    return times


def run_once(executable: Path, input_file: Path, run_number: int) -> RunResult:
    cmd = [str(executable), str(input_file)]
    start = time.perf_counter()
    completed = subprocess.run(
        cmd,
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=False,
    )
    wall = time.perf_counter() - start

    result = RunResult(run_number=run_number, return_code=completed.returncode)
    if completed.returncode != 0:
        result.error = completed.stderr.strip() or "execucao falhou"
        return result

    result.times = parse_times(completed.stdout)
    result.times["wall"] = wall
    if "total" not in result.times:
        result.error = "nao encontrou TEMPO TOTAL na saida"
    return result


def summarize(values: list[float]) -> dict[str, float]:
    if not values:
        return {}
    if len(values) == 1:
        return {"min": values[0], "max": values[0], "media": values[0], "mediana": values[0]}
    return {
        "min": min(values),
        "max": max(values),
        "media": statistics.mean(values),
        "mediana": statistics.median(values),
        "desvio": statistics.stdev(values),
    }


def print_header(runs: int, executable: Path, input_file: Path, warmup: int) -> None:
    print("=" * 62)
    print(" Benchmark - Monitoramento de Tendencias")
    print("=" * 62)
    print(f" Executavel : {executable}")
    print(f" Entrada    : {input_file}")
    print(f" Warmup     : {warmup}")
    print(f" Execucoes  : {runs}")
    print("=" * 62)


def print_run(result: RunResult, quiet: bool) -> None:
    if quiet:
        total = result.times.get("total")
        wall = result.times.get("wall")
        if result.error:
            print(f"  Run {result.run_number:2d}: ERRO - {result.error}")
        else:
            print(f"  Run {result.run_number:2d}: total={total:.4f}s  wall={wall:.4f}s")
        return

    if result.error:
        print(f"\nRun {result.run_number}: ERRO - {result.error}")
        return

    print(f"\nRun {result.run_number}:")
    for key in ("etapa1", "etapa2", "etapa3", "etapa4", "total", "wall"):
        if key in result.times:
            print(f"  {LABELS[key]:42s} {result.times[key]:.6f}s")


def print_summary(results: list[RunResult]) -> None:
    ok = [r for r in results if not r.error and "total" in r.times]
    failed = [r for r in results if r.error]

    if failed:
        print(f"\nExecucoes com erro: {len(failed)}/{len(results)}")
        for r in failed:
            print(f"  Run {r.run_number}: {r.error}")

    if not ok:
        print("\nNenhuma execucao valida para calcular media.")
        sys.exit(1)

    print("\n" + "=" * 62)
    print(" RESUMO")
    print("=" * 62)
    print(f" Execucoes validas: {len(ok)}/{len(results)}")
    print()
    print(f" {'Metrica':42s} {'Min':>10s} {'Media':>10s} {'Mediana':>10s} {'Max':>10s} {'Desvio':>10s}")
    print(" " + "-" * 94)

    keys = ("etapa1", "etapa2", "etapa3", "etapa4", "total", "wall")
    for key in keys:
        values = [r.times[key] for r in ok if key in r.times]
        if not values:
            continue
        stats = summarize(values)
        desvio = stats.get("desvio")
        desvio_txt = f"{desvio:10.4f}" if desvio is not None else f"{'-':>10s}"
        print(
            f" {LABELS[key]:42s} "
            f"{stats['min']:10.4f} "
            f"{stats['media']:10.4f} "
            f"{stats['mediana']:10.4f} "
            f"{stats['max']:10.4f} "
            f"{desvio_txt}"
        )

    print("=" * 62)


def main() -> None:
    parser = argparse.ArgumentParser(description="Benchmark do executavel monitor.")
    parser.add_argument("--runs", type=int, default=20, help="numero de execucoes (padrao: 20)")
    parser.add_argument("--warmup", type=int, default=0, help="execucoes de aquecimento (nao entram na media)")
    parser.add_argument("--input", type=Path, default=DEFAULT_INPUT, help="arquivo CSV de entrada")
    parser.add_argument("--executable", type=Path, default=DEFAULT_EXECUTABLE, help="caminho do binario")
    parser.add_argument("--quiet", action="store_true", help="mostra apenas uma linha por execucao")
    args = parser.parse_args()

    executable = args.executable.resolve()
    input_file = args.input.resolve()

    if not executable.is_file():
        print(f"Erro: executavel nao encontrado: {executable}")
        print("Compile antes: make")
        sys.exit(1)
    if not input_file.is_file():
        print(f"Erro: arquivo de entrada nao encontrado: {input_file}")
        sys.exit(1)
    if args.runs < 1:
        print("Erro: --runs deve ser >= 1")
        sys.exit(1)

    print_header(args.runs, executable, input_file, args.warmup)

    for i in range(1, args.warmup + 1):
        if not args.quiet:
            print(f"\nWarmup {i}/{args.warmup}...")
        warmup_result = run_once(executable, input_file, i)
        if warmup_result.error and not args.quiet:
            print(f"  Warmup falhou: {warmup_result.error}")

    results: list[RunResult] = []
    for i in range(1, args.runs + 1):
        result = run_once(executable, input_file, i)
        results.append(result)
        print_run(result, args.quiet)

    print_summary(results)


if __name__ == "__main__":
    main()
