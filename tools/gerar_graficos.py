#!/usr/bin/env python3
"""Gera graficos SVG/PDF a partir de JSON de benchmark.

Uso:
    python3 tools/gerar_graficos.py --json tools/benchmark/benchmark_100.json
    python3 tools/gerar_graficos.py --json tools/benchmark/benchmark_100.json \\
        --threads-json tools/benchmark/threads.json
"""

from __future__ import annotations

import argparse
import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DESTINO = ROOT / "docs" / "graficos"

LABELS_ETAPAS = {
    "etapa1": "Etapa 1 - Leitura + Tokenizacao",
    "etapa2": "Etapa 2 - Frequencias / janelas",
    "etapa3": "Etapa 3 - Indice invertido",
    "etapa4": "Etapa 4 - Similaridade (Jaccard)",
}


def barras_horizontais(titulo, itens, unidade, maximo, cor):
    largura = 760
    margem_esq = 250
    margem_dir = 90
    topo = 64
    altura_barra = 38
    espaco = 20
    area = largura - margem_esq - margem_dir
    altura = topo + len(itens) * (altura_barra + espaco) + 30

    partes = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{largura}" '
        f'height="{altura}" viewBox="0 0 {largura} {altura}" '
        f'font-family="Segoe UI, Helvetica, Arial, sans-serif">',
        f'<rect width="{largura}" height="{altura}" fill="#ffffff"/>',
        f'<text x="24" y="34" font-size="20" font-weight="700" '
        f'fill="#1f2933">{titulo}</text>',
    ]

    for i, (rotulo, valor) in enumerate(itens):
        y = topo + i * (altura_barra + espaco)
        comprimento = max(2.0, (valor / maximo) * area)
        partes.append(
            f'<rect x="{margem_esq}" y="{y}" width="{comprimento:.1f}" '
            f'height="{altura_barra}" rx="6" fill="{cor}"/>'
        )
        partes.append(
            f'<text x="{margem_esq - 12}" y="{y + altura_barra / 2 + 5}" '
            f'font-size="15" text-anchor="end" fill="#1f2933">{rotulo}</text>'
        )
        partes.append(
            f'<text x="{margem_esq + comprimento + 8:.1f}" '
            f'y="{y + altura_barra / 2 + 5}" font-size="15" font-weight="600" '
            f'fill="#52606d">{valor:.3f} {unidade}</text>'
        )

    partes.append("</svg>")
    return "\n".join(partes)


def etapas_de_json(caminho: Path) -> tuple[list[tuple[str, float]], str]:
    dados = json.loads(caminho.read_text(encoding="utf-8"))
    metricas = dados.get("metricas", {})
    itens: list[tuple[str, float]] = []
    for chave in ("etapa1", "etapa2", "etapa3", "etapa4"):
        if chave not in metricas:
            continue
        mediana = metricas[chave].get("mediana")
        if mediana is not None:
            itens.append((LABELS_ETAPAS[chave], float(mediana)))
    validas = dados.get("execucoes_validas", "?")
    titulo = f"Tempo por etapa — mediana de {validas} execucoes"
    return itens, titulo


def threads_de_json(caminho: Path) -> tuple[list[tuple[str, float]], str]:
    dados = json.loads(caminho.read_text(encoding="utf-8"))
    itens: list[tuple[str, float]] = []
    for entrada in dados.get("threads", []):
        rotulo = entrada.get("rotulo") or f"{entrada.get('nucleos')} nucleos"
        itens.append((rotulo, float(entrada["mediana_etapa1"])))
    titulo = dados.get("titulo", "Escalabilidade da Etapa 1 (multithreading + mmap)")
    return itens, titulo


def exportar_pdf(svg_path: Path) -> Path | None:
    pdf_path = svg_path.with_suffix(".pdf")
    try:
        subprocess.run(
            ["convert", "-density", "150", str(svg_path), str(pdf_path)],
            check=True,
            capture_output=True,
        )
        return pdf_path
    except (FileNotFoundError, subprocess.CalledProcessError):
        return None


def main() -> None:
    parser = argparse.ArgumentParser(description="Gera graficos SVG a partir de benchmark JSON.")
    parser.add_argument(
        "--json",
        type=Path,
        required=True,
        help="JSON gerado por tools/benchmark.py (--json-out)",
    )
    parser.add_argument(
        "--threads-json",
        type=Path,
        help="JSON opcional com mediana da Etapa 1 por numero de nucleos",
    )
    parser.add_argument(
        "--saida-etapas",
        type=Path,
        default=DESTINO / "grafico_etapas.svg",
        help="arquivo SVG de etapas (padrao: docs/graficos/grafico_etapas.svg)",
    )
    parser.add_argument(
        "--saida-threads",
        type=Path,
        default=DESTINO / "grafico_threads.svg",
        help="arquivo SVG de threads (padrao: docs/graficos/grafico_threads.svg)",
    )
    args = parser.parse_args()
    args.saida_etapas.parent.mkdir(parents=True, exist_ok=True)
    if args.threads_json:
        args.saida_threads.parent.mkdir(parents=True, exist_ok=True)

    etapas, titulo_etapas = etapas_de_json(args.json.resolve())
    if not etapas:
        raise SystemExit(f"JSON sem metricas de etapa: {args.json}")

    maximo = max(v for _, v in etapas) * 1.15
    svg = barras_horizontais(titulo_etapas, etapas, "s", maximo=maximo, cor="#2f80ed")
    args.saida_etapas.write_text(svg, encoding="utf-8")
    print("Grafico etapas:", args.saida_etapas)
    pdf = exportar_pdf(args.saida_etapas)
    if pdf:
        print("PDF etapas:", pdf)

    if args.threads_json:
        threads, titulo_threads = threads_de_json(args.threads_json.resolve())
        if not threads:
            raise SystemExit(f"JSON de threads vazio: {args.threads_json}")
        maximo = max(v for _, v in threads) * 1.15
        svg = barras_horizontais(titulo_threads, threads, "s", maximo=maximo, cor="#27ae60")
        args.saida_threads.write_text(svg, encoding="utf-8")
        print("Grafico threads:", args.saida_threads)
        pdf = exportar_pdf(args.saida_threads)
        if pdf:
            print("PDF threads:", pdf)


if __name__ == "__main__":
    main()
