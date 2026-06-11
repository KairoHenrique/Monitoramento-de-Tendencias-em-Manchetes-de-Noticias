#!/usr/bin/env python3
"""Gera 20 consultas completas: Top-10 similares + key-words."""

from __future__ import annotations

import csv
import heapq
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CSV_PATH = ROOT / "data" / "input.csv"
EMERGENTES_PATH = ROOT / "results" / "top100_emergentes.dat"
SAIDA_DIR = ROOT / "data" / "consultas"

LIMIAR = 0.7
TOP_K = 10
META_PATH = SAIDA_DIR / "exemplos_completos_manifest.dat"


def tokenizar(texto: str) -> list[str]:
    tokens: list[str] = []
    buffer: list[str] = []
    for ch in texto.lower():
        if "a" <= ch <= "z":
            buffer.append(ch)
        elif buffer:
            palavra = "".join(buffer)
            buffer.clear()
            if len(palavra) > 3:
                tokens.append(palavra)
    if buffer:
        palavra = "".join(buffer)
        if len(palavra) > 3:
            tokens.append(palavra)
    return tokens


def carregar_emergentes() -> set[str]:
    emergentes: set[str] = set()
    with EMERGENTES_PATH.open(encoding="utf-8") as arquivo:
        next(arquivo, None)
        for linha in arquivo:
            partes = linha.strip().split(";")
            if len(partes) >= 2:
                emergentes.add(partes[1])
    return emergentes


def carregar_corpus() -> tuple[list[int], list[set[str]], list[str]]:
    ids: list[int] = []
    conjuntos: list[set[str]] = []
    textos: list[str] = []
    with CSV_PATH.open(encoding="utf-8", newline="") as arquivo:
        leitor = csv.reader(arquivo)
        next(leitor, None)
        for line_id, (_, texto) in enumerate(leitor):
            tokens = tokenizar(texto)
            if tokens:
                ids.append(line_id)
                conjuntos.append(set(tokens))
                textos.append(texto.strip())
    return ids, conjuntos, textos


def construir_indice(conjuntos: list[set[str]]) -> dict[str, list[int]]:
    indice: dict[str, list[int]] = defaultdict(list)
    for pos, tokens in enumerate(conjuntos):
        for token in tokens:
            indice[token].append(pos)
    return indice


def buscar_similares(
    pos_alvo: int,
    conjuntos: list[set[str]],
    indice: dict[str, list[int]],
) -> list[tuple[float, int]]:
    alvo = conjuntos[pos_alvo]
    if not alvo:
        return []

    tamanho_alvo = len(alvo)
    tamanho_min = (tamanho_alvo * 7 + 9) // 10
    tamanho_max = (tamanho_alvo * 10) // 7

    intersecao: dict[int, int] = defaultdict(int)
    for token in alvo:
        for pos in indice[token]:
            if pos != pos_alvo:
                intersecao[pos] += 1

    heap: list[tuple[float, int]] = []
    for pos, comum in intersecao.items():
        tamanho_cand = len(conjuntos[pos])
        if tamanho_cand < tamanho_min or tamanho_cand > tamanho_max:
            continue
        uniao = tamanho_alvo + tamanho_cand - comum
        if uniao <= 0:
            continue
        similaridade = comum / uniao
        if similaridade < LIMIAR:
            continue
        if len(heap) < TOP_K:
            heapq.heappush(heap, (similaridade, pos))
        elif similaridade > heap[0][0]:
            heapq.heapreplace(heap, (similaridade, pos))

    return sorted(heap, reverse=True)


def extrair_keywords(
    similares: list[tuple[float, int]],
    conjuntos: list[set[str]],
    emergentes: set[str],
) -> list[str]:
    vistos: set[str] = set()
    keywords: list[str] = []
    for _, pos in similares:
        for token in conjuntos[pos]:
            if token in emergentes and token not in vistos:
                vistos.add(token)
                keywords.append(token)
    return sorted(keywords)


def eh_completo(similares: list[tuple[float, int]], keywords: list[str]) -> bool:
    if len(similares) < TOP_K or not keywords:
        return False
    return all(sim < 1.0 for sim, _ in similares)


def salvar_exemplo(indice: int, exemplo: dict) -> None:
    SAIDA_DIR.mkdir(parents=True, exist_ok=True)
    nome_input = f"exemplo_{indice:02d}.dat"
    nome_info = f"exemplo_{indice:02d}_info.dat"

    (SAIDA_DIR / nome_input).write_text(
        f"{exemplo['posicao_vetor']}\n", encoding="utf-8"
    )

    with (SAIDA_DIR / nome_info).open("w", encoding="utf-8") as info:
        info.write(f"POSICAO_VETOR;{exemplo['posicao_vetor']}\n")
        info.write(f"ID;{exemplo['id']}\n")
        info.write(f"NOME;{exemplo['nome']}\n")
        info.write("SIMILARES\n")
        for rank, (sim, pos) in enumerate(exemplo["similares"], 1):
            info.write(
                f"{rank};{exemplo['ids'][pos]};{sim * 100:.2f}%;{exemplo['textos'][pos]}\n"
            )
        info.write("KEY-WORDS\n")
        for palavra in exemplo["keywords"]:
            info.write(f"{palavra}\n")


def salvar_manifesto(exemplos: list[dict]) -> None:
    SAIDA_DIR.mkdir(parents=True, exist_ok=True)
    with META_PATH.open("w", encoding="utf-8") as manifesto:
        manifesto.write(
            "Arquivo_Input;Posicao_Vetor;ID_Manchete;Nome_Manchete;Qtd_Similares;Key_Words\n"
        )
        for i, exemplo in enumerate(exemplos, 1):
            keywords = ", ".join(exemplo["keywords"])
            manifesto.write(
                f"exemplo_{i:02d}.dat;{exemplo['posicao_vetor']};{exemplo['id']};"
                f"{exemplo['nome']};{len(exemplo['similares'])};{keywords}\n"
            )


def main() -> None:
    emergentes = carregar_emergentes()
    print("Carregando corpus...", flush=True)
    ids, conjuntos, textos = carregar_corpus()
    print(f"  {len(conjuntos)} manchetes validas", flush=True)

    indice = construir_indice(conjuntos)

    candidatos = [
        (len(conjuntos[pos] & emergentes), pos)
        for pos in range(len(conjuntos))
        if conjuntos[pos] & emergentes
    ]
    candidatos.sort(reverse=True)
    print(f"  {len(candidatos)} candidatos com termos emergentes", flush=True)

    exemplos: list[dict] = []
    textos_vistos: set[str] = set()

    for passo, (_, pos) in enumerate(candidatos, 1):
        nome = textos[pos]
        if nome in textos_vistos:
            continue

        similares = buscar_similares(pos, conjuntos, indice)
        keywords = extrair_keywords(similares, conjuntos, emergentes)
        if not eh_completo(similares, keywords):
            continue

        exemplo = {
            "posicao_vetor": pos,
            "id": ids[pos],
            "nome": nome,
            "similares": similares,
            "keywords": keywords,
            "ids": ids,
            "textos": textos,
        }
        exemplos.append(exemplo)
        textos_vistos.add(nome)
        salvar_exemplo(len(exemplos), exemplo)
        salvar_manifesto(exemplos)

        print(
            f"[{len(exemplos):02d}/20] pos={pos} id={ids[pos]} kw={keywords}",
            flush=True,
        )

        if len(exemplos) == 20:
            break

        if passo % 5000 == 0:
            print(f"  ... analisados {passo}/{len(candidatos)}", flush=True)

    if len(exemplos) < 20:
        print(f"Apenas {len(exemplos)} exemplos encontrados.", flush=True)
        sys.exit(1)

    print(f"\nPronto: {SAIDA_DIR}", flush=True)
    print(f"Manifesto: {META_PATH}", flush=True)


if __name__ == "__main__":
    main()
