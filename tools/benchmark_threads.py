#!/usr/bin/env python3
"""Mede a Etapa 1 (leitura + tokenizacao) variando MONITOR_THREADS + taskset.

Uso:
    python3 tools/benchmark_threads.py
    python3 tools/benchmark_threads.py --runs 10 --warmup 2 \\
        --json-out tools/benchmark/threads.json
"""

from __future__ import annotations

import argparse
import json
import os
import re
import statistics
import subprocess
import sys
import time
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_EXECUTABLE = ROOT / "monitor"
DEFAULT_INPUT = ROOT / "data" / "input.csv"

ETAPA1_PATTERN = re.compile(r"Etapa 1 - .+?:\s+([\d.]+)s")

# (threads, cpus taskset) — limita threads reais e afinidade de CPU
CONFIGURACOES = [
    (1, "0"),
    (4, "0-3"),
    (8, "0-7"),
    (12, "0-11"),
]


def mediana(valores: list[float]) -> float:
    return statistics.median(valores) if valores else 0.0


def resumir(valores: list[float]) -> dict[str, float]:
    if not valores:
        return {}
    if len(valores) == 1:
        return {"min": valores[0], "max": valores[0], "media": valores[0], "mediana": valores[0]}
    return {
        "min": min(valores),
        "max": max(valores),
        "media": statistics.mean(valores),
        "mediana": statistics.median(valores),
        "desvio": statistics.stdev(valores),
    }


def run_once(executable: Path, input_file: Path, threads: int, cpus: str) -> float | None:
    env = os.environ.copy()
    env["MONITOR_THREADS"] = str(threads)
    cmd = ["taskset", "-c", cpus, str(executable), str(input_file)]
    completed = subprocess.run(
        cmd,
        cwd=ROOT,
        env=env,
        capture_output=True,
        text=True,
        check=False,
    )
    if completed.returncode != 0:
        return None
    match = ETAPA1_PATTERN.search(completed.stdout)
    return float(match.group(1)) if match else None


def main() -> None:
    parser = argparse.ArgumentParser(description="Benchmark de multithreading (Etapa 1).")
    parser.add_argument("--runs", type=int, default=100, help="execucoes por configuracao (padrao: 100)")
    parser.add_argument("--warmup", type=int, default=3, help="warmups por configuracao (padrao: 3)")
    parser.add_argument("--input", type=Path, default=DEFAULT_INPUT)
    parser.add_argument("--executable", type=Path, default=DEFAULT_EXECUTABLE)
    parser.add_argument("--json-out", type=Path, default=ROOT / "tools/benchmark/threads.json")
    parser.add_argument("--log-file", type=Path, default=ROOT / "tools/benchmark/threads.log")
    args = parser.parse_args()

    executable = args.executable.resolve()
    input_file = args.input.resolve()
    if not executable.is_file():
        sys.exit(f"Erro: executavel nao encontrado: {executable}")
    if not input_file.is_file():
        sys.exit(f"Erro: CSV nao encontrado: {input_file}")
    if subprocess.run(["which", "taskset"], capture_output=True).returncode != 0:
        sys.exit("Erro: taskset nao encontrado (util-linux)")

    args.json_out.parent.mkdir(parents=True, exist_ok=True)
    linhas: list[str] = []

    def log(msg: str = "") -> None:
        print(msg)
        linhas.append(msg)

    log("=" * 62)
    log(" Benchmark Multithreading — Etapa 1")
    log("=" * 62)
    log(f" Executavel : {executable}")
    log(f" Entrada    : {input_file}")
    log(f" Runs/config: {args.runs} (+ {args.warmup} warmup)")
    log(f" Inicio UTC : {datetime.now(timezone.utc).isoformat()}")
    log("=" * 62)

    resultados_threads: list[dict] = []
    baseline: float | None = None

    for threads, cpus in CONFIGURACOES:
        log(f"\n--- {threads} thread(s), taskset -c {cpus} ---")
        for w in range(1, args.warmup + 1):
            run_once(executable, input_file, threads, cpus)

        amostras: list[float] = []
        for i in range(1, args.runs + 1):
            t0 = time.perf_counter()
            etapa1 = run_once(executable, input_file, threads, cpus)
            wall = time.perf_counter() - t0
            if etapa1 is None:
                log(f"  Run {i:2d}: ERRO")
                continue
            amostras.append(etapa1)
            log(f"  Run {i:2d}: etapa1={etapa1:.4f}s  wall={wall:.4f}s")

        if not amostras:
            log(f"  Nenhuma execucao valida para {threads} threads.")
            continue

        stats = resumir(amostras)
        med = stats["mediana"]
        if baseline is None:
            baseline = med
        speedup = baseline / med if med > 0 else 0.0

        resultados_threads.append(
            {
                "threads": threads,
                "cpus": cpus,
                "rotulo": f"{threads} {'thread' if threads == 1 else 'threads'}",
                "mediana_etapa1": med,
                "min_etapa1": stats["min"],
                "max_etapa1": stats["max"],
                "media_etapa1": stats["media"],
                "desvio_etapa1": stats.get("desvio"),
                "speedup": speedup,
                "execucoes_validas": len(amostras),
            }
        )
        log(f"  Mediana: {med:.4f}s  Speedup: {speedup:.2f}x")

    if not resultados_threads:
        sys.exit("Nenhuma configuracao produziu resultados validos.")

    payload = {
        "gerado_em_utc": datetime.now(timezone.utc).isoformat(),
        "titulo": "Escalabilidade da Etapa 1 (MONITOR_THREADS + taskset)",
        "executavel": str(executable),
        "entrada": str(input_file),
        "warmup_por_config": args.warmup,
        "runs_por_config": args.runs,
        "threads": resultados_threads,
    }
    args.json_out.write_text(json.dumps(payload, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    args.log_file.write_text("\n".join(linhas) + "\n", encoding="utf-8")

    log("\n" + "=" * 62)
    log(" RESUMO")
    log("=" * 62)
    log(f" {'Threads':>8s} {'Mediana E1':>12s} {'Speedup':>10s}")
    log(" " + "-" * 34)
    for item in resultados_threads:
        log(f" {item['threads']:8d} {item['mediana_etapa1']:11.4f}s {item['speedup']:9.2f}x")
    log("=" * 62)
    log(f"\nJSON: {args.json_out}")
    log(f"Log : {args.log_file}")


if __name__ == "__main__":
    main()
