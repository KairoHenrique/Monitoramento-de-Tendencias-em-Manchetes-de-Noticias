#!/usr/bin/env python3
"""Gera os graficos (SVG) usados no relatorio/README.

Sem dependencias externas: escreve SVG puro. Os dados sao as medias das
execucoes registradas na secao de Experimentos do README.

Uso:
    python3 docs/gerar_graficos.py
"""

from pathlib import Path

DESTINO = Path(__file__).resolve().parent


def barras_horizontais(titulo, itens, unidade, maximo, cor):
    """Monta um grafico de barras horizontais como string SVG."""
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

    partes.append('</svg>')
    return "\n".join(partes)


def main():
    # Mediana de execucoes (12 nucleos) - custo de CPU por etapa do pipeline.
    # Obs.: as Etapas 2 e 3 rodam em PARALELO entre si; o tempo de parede do
    # bloco 2+3 e' ~max(E2, E3) ~= 0,22 s, nao a soma.
    etapas = [
        ("Etapa 1 - Leitura + Tokenizacao", 0.510),
        ("Etapa 2 - Frequencias / janelas", 0.060),
        ("Etapa 3 - Indice invertido", 0.220),
        ("Etapa 4 - Similaridade (Jaccard)", 0.006),
    ]
    grafico_etapas = barras_horizontais(
        "Tempo por etapa (1.24M manchetes, 12 nucleos)",
        etapas, "s", maximo=0.60, cor="#2f80ed",
    )
    (DESTINO / "grafico_etapas.svg").write_text(grafico_etapas, encoding="utf-8")

    # Escalabilidade da etapa dominante (leitura + tokenizacao) por nucleos,
    # medida com 'taskset' (mediana de 5 execucoes cada).
    threads = [
        ("1 nucleo", 1.676),
        ("4 nucleos", 0.847),
        ("12 nucleos", 0.508),
    ]
    grafico_threads = barras_horizontais(
        "Escalabilidade da Etapa 1 (multithreading + mmap)",
        threads, "s", maximo=1.80, cor="#27ae60",
    )
    (DESTINO / "grafico_threads.svg").write_text(grafico_threads, encoding="utf-8")

    print("Graficos gerados em", DESTINO)


if __name__ == "__main__":
    main()
