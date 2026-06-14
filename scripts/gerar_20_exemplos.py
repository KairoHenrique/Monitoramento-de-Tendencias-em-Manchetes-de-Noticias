#!/usr/bin/env python3
"""Gera 10 consultas de teste com cenarios variados de similaridade."""

from __future__ import annotations

import csv
import heapq
import random
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CSV_PATH = ROOT / "data" / "input.csv"
EMERGENTES_PATH = ROOT / "results" / "top100_emergentes.dat"
SAIDA_DIR = ROOT / "data" / "consultas"
IDS_PATH = SAIDA_DIR / "ids.dat"
NOMES_PATH = SAIDA_DIR / "nomes.dat"

LIMIAR = 0.7
TOP_K = 10
SEED = 42

CATEGORIAS_FIXAS = [
    "top10_com_keywords",
    "top10_sem_keywords",
    "parcial_com_keywords",
    "parcial_sem_keywords",
    "nenhum_similar",
]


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


def classificar(n_similares: int, tem_keywords: bool) -> str | None:
    if n_similares == 0:
        return "nenhum_similar"
    if n_similares == TOP_K and tem_keywords:
        return "top10_com_keywords"
    if n_similares == TOP_K and not tem_keywords:
        return "top10_sem_keywords"
    if 3 <= n_similares < TOP_K and tem_keywords:
        return "parcial_com_keywords"
    if 3 <= n_similares < TOP_K and not tem_keywords:
        return "parcial_sem_keywords"
    return None


def salvar_consultas(exemplos: list[dict]) -> None:
    SAIDA_DIR.mkdir(parents=True, exist_ok=True)
    with IDS_PATH.open("w", encoding="utf-8") as ids_arquivo:
        for exemplo in exemplos:
            ids_arquivo.write(f"{exemplo['id']}\n")
    with NOMES_PATH.open("w", encoding="utf-8") as nomes_arquivo:
        for exemplo in exemplos:
            nomes_arquivo.write(f"{exemplo['nome']}\n")


def escolher_aleatorios(
    pool: list[dict],
    quantidade: int,
    usados: set[str],
) -> list[dict]:
    com_kw = [e for e in pool if e["keywords"] and e["nome"] not in usados]
    sem_kw = [e for e in pool if not e["keywords"] and e["nome"] not in usados]
    random.shuffle(com_kw)
    random.shuffle(sem_kw)

    escolhidos: list[dict] = []
    alternar = True
    while len(escolhidos) < quantidade and (com_kw or sem_kw):
        if alternar and com_kw:
            escolhidos.append(com_kw.pop())
        elif sem_kw:
            escolhidos.append(sem_kw.pop())
        elif com_kw:
            escolhidos.append(com_kw.pop())
        else:
            break
        alternar = not alternar

    if len(escolhidos) < quantidade:
        restantes = [e for e in pool if e["nome"] not in usados and e not in escolhidos]
        random.shuffle(restantes)
        for item in restantes:
            if len(escolhidos) == quantidade:
                break
            escolhidos.append(item)

    return escolhidos[:quantidade]


def main() -> None:
    random.seed(SEED)
    emergentes = carregar_emergentes()

    print("Carregando corpus...", flush=True)
    ids, conjuntos, textos = carregar_corpus()
    print(f"  {len(conjuntos)} manchetes validas", flush=True)

    indice = construir_indice(conjuntos)
    ordem = list(range(len(conjuntos)))
    random.shuffle(ordem)

    buckets: dict[str, list[dict]] = {cat: [] for cat in CATEGORIAS_FIXAS}
    pool_aleatorio: list[dict] = []
    textos_vistos: set[str] = set()

    print("Varrendo corpus...", flush=True)
    for passo, pos in enumerate(ordem, 1):
        nome = textos[pos]
        if nome in textos_vistos:
            continue

        similares = buscar_similares(pos, conjuntos, indice)
        keywords = extrair_keywords(similares, conjuntos, emergentes)
        n_sim = len(similares)
        tem_kw = bool(keywords)

        entrada = {
            "posicao_vetor": pos,
            "id": ids[pos],
            "nome": nome,
            "n_similares": n_sim,
            "keywords": keywords,
            "max_similaridade": similares[0][0] if similares else 0.0,
        }

        categoria = classificar(n_sim, tem_kw)
        if categoria and len(buckets[categoria]) < 3:
            buckets[categoria].append(entrada)

        if n_sim >= 1:
            pool_aleatorio.append(entrada)

        if passo % 100000 == 0:
            faltam = [c for c in CATEGORIAS_FIXAS if not buckets[c]]
            print(f"  ... {passo}/{len(ordem)} faltam={faltam}", flush=True)

        if all(buckets[c] for c in CATEGORIAS_FIXAS) and len(pool_aleatorio) >= 40:
            break

    for cat in CATEGORIAS_FIXAS:
        if not buckets[cat]:
            print(f"Erro: nao encontrou exemplo para '{cat}'", flush=True)
            sys.exit(1)

    fixos: list[dict] = []
    usados: set[str] = set()
    for cat in CATEGORIAS_FIXAS:
        escolha = buckets[cat][0]
        fixos.append({**escolha, "categoria": cat})
        usados.add(escolha["nome"])

    aleatorios = escolher_aleatorios(pool_aleatorio, 5, usados)
    if len(aleatorios) < 5:
        print(f"Erro: apenas {len(aleatorios)} aleatorios encontrados.", flush=True)
        sys.exit(1)

    for item in aleatorios:
        item["categoria"] = "aleatorio"

    exemplos = fixos + aleatorios
    salvar_consultas(exemplos)

    print("\n=== 10 EXEMPLOS GERADOS ===", flush=True)
    for i, ex in enumerate(exemplos, 1):
        kw = ",".join(ex["keywords"]) if ex["keywords"] else "-"
        print(
            f"{i:02d} [{ex['categoria']}] id={ex['id']} sim={ex['n_similares']} kw={kw}",
            flush=True,
        )
    print(f"\n{IDS_PATH}", flush=True)
    print(f"{NOMES_PATH}", flush=True)


if __name__ == "__main__":
    main()
