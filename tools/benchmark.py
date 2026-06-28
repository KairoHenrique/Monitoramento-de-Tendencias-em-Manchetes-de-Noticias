#!/usr/bin/env python3
"""Executa o monitor N vezes e calcula estatisticas de tempo.

Uso:
    python3 tools/benchmark.py
    python3 tools/benchmark.py --runs 20
    python3 tools/benchmark.py --runs 100 --warmup 3 --quiet \\
        --log-file tools/benchmark/benchmark_100.log \\
        --json-out tools/benchmark/benchmark_100.json
"""

from __future__ import annotations

import argparse
import json
import re
import statistics
import subprocess
import sys
import time
from dataclasses import dataclass, field
from datetime import datetime, timezone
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


class LogWriter:
    def __init__(self, path: Path | None) -> None:
        self.path = path
        self.handle = path.open("w", encoding="utf-8") if path else None

    def write(self, text: str = "", *, also_stdout: bool = True) -> None:
        if also_stdout:
            print(text)
        if self.handle:
            self.handle.write(text + "\n")
            self.handle.flush()

    def close(self) -> None:
        if self.handle:
            self.handle.close()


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


def print_header(log: LogWriter, runs: int, executable: Path, input_file: Path, warmup: int) -> None:
    log.write("=" * 62)
    log.write(" Benchmark - Monitoramento de Tendencias")
    log.write("=" * 62)
    log.write(f" Executavel : {executable}")
    log.write(f" Entrada    : {input_file}")
    log.write(f" Warmup     : {warmup}")
    log.write(f" Execucoes  : {runs}")
    log.write(f" Inicio UTC : {datetime.now(timezone.utc).isoformat()}")
    log.write("=" * 62)


def print_run(log: LogWriter, result: RunResult, quiet: bool) -> None:
    if quiet:
        total = result.times.get("total")
        wall = result.times.get("wall")
        if result.error:
            log.write(f"  Run {result.run_number:3d}: ERRO - {result.error}")
        else:
            log.write(
                f"  Run {result.run_number:3d}: "
                f"e1={result.times.get('etapa1', 0):.4f}s "
                f"e2={result.times.get('etapa2', 0):.4f}s "
                f"e3={result.times.get('etapa3', 0):.4f}s "
                f"e4={result.times.get('etapa4', 0):.4f}s "
                f"total={total:.4f}s wall={wall:.4f}s"
            )
        return

    if result.error:
        log.write(f"\nRun {result.run_number}: ERRO - {result.error}")
        return

    log.write(f"\nRun {result.run_number}:")
    for key in ("etapa1", "etapa2", "etapa3", "etapa4", "total", "wall"):
        if key in result.times:
            log.write(f"  {LABELS[key]:42s} {result.times[key]:.6f}s")


def build_summary_payload(results: list[RunResult], runs: int, warmup: int,
                          executable: Path, input_file: Path) -> dict:
    ok = [r for r in results if not r.error and "total" in r.times]
    failed = [r for r in results if r.error]

    keys = ("etapa1", "etapa2", "etapa3", "etapa4", "total", "wall")
    metricas: dict[str, dict[str, float]] = {}
    for key in keys:
        values = [r.times[key] for r in ok if key in r.times]
        stats = summarize(values)
        if stats:
            metricas[key] = stats

    return {
        "gerado_em_utc": datetime.now(timezone.utc).isoformat(),
        "executavel": str(executable),
        "entrada": str(input_file),
        "warmup": warmup,
        "execucoes_solicitadas": runs,
        "execucoes_validas": len(ok),
        "execucoes_com_erro": len(failed),
        "metricas": metricas,
        "runs": [
            {
                "run": r.run_number,
                "ok": not bool(r.error),
                "error": r.error,
                "times": r.times,
            }
            for r in results
        ],
    }


def print_summary(log: LogWriter, results: list[RunResult]) -> dict | None:
    ok = [r for r in results if not r.error and "total" in r.times]
    failed = [r for r in results if r.error]

    if failed:
        log.write(f"\nExecucoes com erro: {len(failed)}/{len(results)}")
        for r in failed:
            log.write(f"  Run {r.run_number}: {r.error}")

    if not ok:
        log.write("\nNenhuma execucao valida para calcular media.")
        return None

    log.write("\n" + "=" * 62)
    log.write(" RESUMO")
    log.write("=" * 62)
    log.write(f" Execucoes validas: {len(ok)}/{len(results)}")
    log.write("")
    log.write(
        f" {'Metrica':42s} {'Min':>10s} {'Media':>10s} {'Mediana':>10s} {'Max':>10s} {'Desvio':>10s}"
    )
    log.write(" " + "-" * 94)

    keys = ("etapa1", "etapa2", "etapa3", "etapa4", "total", "wall")
    metricas: dict[str, dict[str, float]] = {}
    for key in keys:
        values = [r.times[key] for r in ok if key in r.times]
        if not values:
            continue
        stats = summarize(values)
        metricas[key] = stats
        desvio = stats.get("desvio")
        desvio_txt = f"{desvio:10.4f}" if desvio is not None else f"{'-':>10s}"
        log.write(
            f" {LABELS[key]:42s} "
            f"{stats['min']:10.4f} "
            f"{stats['media']:10.4f} "
            f"{stats['mediana']:10.4f} "
            f"{stats['max']:10.4f} "
            f"{desvio_txt}"
        )

    log.write("=" * 62)
    return metricas


def main() -> None:
    parser = argparse.ArgumentParser(description="Benchmark do executavel monitor.")
    parser.add_argument("--runs", type=int, default=20, help="numero de execucoes (padrao: 20)")
    parser.add_argument("--warmup", type=int, default=0, help="execucoes de aquecimento (nao entram na media)")
    parser.add_argument("--input", type=Path, default=DEFAULT_INPUT, help="arquivo CSV de entrada")
    parser.add_argument("--executable", type=Path, default=DEFAULT_EXECUTABLE, help="caminho do binario")
    parser.add_argument("--quiet", action="store_true", help="mostra apenas uma linha por execucao")
    parser.add_argument("--log-file", type=Path, help="salva saida completa neste arquivo")
    parser.add_argument("--json-out", type=Path, help="salva resumo estatistico em JSON")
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

    if args.log_file:
        args.log_file.parent.mkdir(parents=True, exist_ok=True)
    if args.json_out:
        args.json_out.parent.mkdir(parents=True, exist_ok=True)

    log = LogWriter(args.log_file.resolve() if args.log_file else None)
    try:
        print_header(log, args.runs, executable, input_file, args.warmup)

        for i in range(1, args.warmup + 1):
            if not args.quiet:
                log.write(f"\nWarmup {i}/{args.warmup}...")
            warmup_result = run_once(executable, input_file, i)
            if warmup_result.error and not args.quiet:
                log.write(f"  Warmup falhou: {warmup_result.error}")

        results: list[RunResult] = []
        for i in range(1, args.runs + 1):
            result = run_once(executable, input_file, i)
            results.append(result)
            print_run(log, result, args.quiet)

        print_summary(log, results)

        if args.json_out:
            payload = build_summary_payload(
                results, args.runs, args.warmup, executable, input_file
            )
            args.json_out.write_text(
                json.dumps(payload, indent=2, ensure_ascii=False) + "\n",
                encoding="utf-8",
            )
            log.write(f"\nJSON salvo em: {args.json_out}")
    finally:
        log.close()

    ok = [r for r in results if not r.error and "total" in r.times]
    if not ok:
        sys.exit(1)


if __name__ == "__main__":
    main()
