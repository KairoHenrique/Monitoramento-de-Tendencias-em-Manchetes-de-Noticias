# 📰 Monitoramento de Tendências em Manchetes de Notícias 📰

<p align="center">
  <img src="https://img.shields.io/badge/status-conclu%C3%ADdo-brightgreen?style=flat-square" alt="status concluído">
  <img src="https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=c%2B%2B&logoColor=white" alt="C++17">
  <img src="https://img.shields.io/badge/platform-Linux-FCC624?style=flat-square&logo=linux&logoColor=black" alt="Linux">
  <img src="https://img.shields.io/badge/build-Make-427819?style=flat-square" alt="Make">
  <img src="https://img.shields.io/badge/AEDS%20I-CEFET--MG-8B0000?style=flat-square" alt="AEDS I CEFET-MG">
  <a href="https://github.com/KairoHenrique/Monitoramento-de-Tendencias-em-Manchetes-de-Noticias">
    <img src="https://img.shields.io/badge/reposit%C3%B3rio-GitHub-181717?style=flat-square&logo=github&logoColor=white" alt="GitHub">
  </a>
</p>

## 📃 Introdução

A cada dia, veículos de imprensa publicam milhares de manchetes, e nesse fluxo
contínuo de texto estão escondidas as **tendências do discurso público**: quais
assuntos dominam, quais termos estão ganhando tração ao longo dos anos e quais
manchetes falam essencialmente da mesma coisa. Analisar esse volume "na força
bruta" é inviável comparar todas as manchetes entre si custaria $O(n^2)$.

Este projeto ataca o problema com **estruturas de dados eficientes**: um
dicionário customizado para contagem de termos, ordenação parcial para os
rankings e um índice invertido para busca de similaridade direcionada. O
resultado processa **1,24 milhão de manchetes em menos de 1 segundo**.

## 📑 Descrição do projeto

O sistema lê a base [*A Million News Headlines*](https://www.kaggle.com/datasets/therohk/million-headlines)
(`data/*.csv`, formato `YYYYMMDD,texto`) e responde a três perguntas:

1. **Quais são as palavras mais frequentes?** (Top-100 global)
2. **Quais termos são emergentes?** — palavras que mais cresceram entre a primeira
   e a última janela temporal, pela taxa
   $C(p) = \dfrac{F_{J5}(p) - F_{J1}(p)}{F_{J1}(p) + 1}$ (Top-100).
3. **Dada uma manchete alvo (texto de consulta), quais são as 10 mais similares**
   (maior Índice de Jaccard entre as candidatas) e quais palavras emergentes
   aparecem nesse contexto (*key-words*)?

Trabalho proposto pelo professor **Michel Pires Silva**, da disciplina
*Algoritmos e Estruturas de Dados I*, do Centro Federal de Educação Tecnológica
de Minas Gerais (CEFET-MG), Campus V — Divinópolis.

### 📌 1. Pré-processamento de cada manchete

Para que "Apple", "apple!" e "apple" contem como o mesmo termo, cada linha passa por:

1. **Normalização de caixa:** tudo para minúsculas.
2. **Limpeza de ruído:** mantém apenas caracteres `a–z`; pontuação, dígitos e
   símbolos são descartados (via tabela de *lookup* pré-computada de 256 entradas).
3. **Tokenização:** segmentação por espaços.
4. **Restrição de comprimento:** descarta tokens com **≤ 3 caracteres**.

> Exemplo: `"The 2023 Olympics are AMAZING!"` → `[olympics, amazing]`

O pré-processador **não remove manchetes repetidas** do corpus: a mesma manchete
pode aparecer em datas diferentes no dataset (cada linha tem um ID único e conta
para frequência/emergentes). Na Etapa 4, o Top-10 deduplica internamente por
**texto tokenizado**; na **saída** (`output.dat`), cada similar é relida do CSV
original via `offsetArquivo` (seek), preservando palavras curtas e pontuação.

### 📌 2. Estruturas de dados obrigatórias (e como foram atendidas)

| Requisito | Implementação neste projeto |
|-----------|-----------------------------|
| **Dicionários** | `Dicionario`: hash table customizada (*open addressing* + FNV-1a). |
| **Ordenação parcial** | `std::partial_sort` (Top-100) e min-heap `priority_queue` (Top-10). |
| **Vetor de Objetos** | `CorpusManchetes`: vetor de `Manchete` + buffer **flat** de tokens (IDs inteiros) numa só área contígua (*Structure of Arrays*). |

## 📁 Estrutura Geral do Projeto

```
Monitoramento-de-Tendencias-em-Manchetes-de-Noticias/
├── Makefile                      # Automação da compilação (flags de performance)
├── README.md                     # Este arquivo (único .md versionado)
├── include/                      # Cabeçalhos (.hpp)
│   ├── Manchete.hpp              # Manchete (id/offset/tokens/offsetArquivo) + CorpusManchetes (SoA)
│   ├── Dicionario.hpp            # Hash table customizada (palavra <-> ID) + helpers FNV
│   ├── ProcessadorTexto.hpp      # Normalização e tokenização
│   ├── LeitorDados.hpp           # Leitura do corpus (mmap + multithreading)
│   ├── LeitorIndices.hpp         # Leitura de textos de consulta (.dat em data/)
│   ├── AnalisadorFrequencia.hpp  # Frequências e termos emergentes
│   └── AnalisadorSimilaridade.hpp # Índice invertido + Jaccard + output.dat
├── src/                          # Implementações (.cpp)
│   ├── main.cpp                  # Orquestração e medição de tempos
│   ├── Manchete.cpp              # Corpus flat (buffer contíguo de tokens)
│   ├── Dicionario.cpp
│   ├── ProcessadorTexto.cpp
│   ├── LeitorDados.cpp
│   ├── LeitorIndices.cpp
│   ├── AnalisadorFrequencia.cpp
│   └── AnalisadorSimilaridade.cpp
├── scripts/
│   ├── benchmark.py              # Mediana de tempos por etapa (N execuções)
│   └── gerar_20_exemplos.py      # Gera 10 consultas de teste em data/consultas/
├── data/                         # corpus (.csv) + consultas (.dat) — nomes livres
│   ├── .gitkeep
│   ├── input.csv                 # não versionado — baixar do Kaggle (ver abaixo)
│   └── input.dat                 # 10 consultas de exemplo (versionado)
├── docs/                         # Gráficos do relatório + gerador
├── results/                      # Saídas .dat (exemplos versionados)
│   ├── .gitkeep
│   ├── top100_frequentes.dat
│   ├── top100_emergentes.dat
│   └── output.dat
└── misc/                         # Especificação do trabalho (pratica.pdf)
```

## 👨‍💻 Implementação

O fluxo de execução é uma **pipeline de 4 etapas**, cada uma encapsulada em uma
classe com responsabilidade única:

```mermaid
flowchart TD
    A["data/*.csv<br/>(1,24M linhas)"] --> B["Etapa 1 — LeitorDados<br/>mmap + N threads<br/>tokeniza + grava offsetArquivo (seek)<br/>munmap — texto bruto descartado"]
    B --> C["CorpusManchetes (SoA)<br/>tokens WordId + offset por linha<br/>+ Dicionário global"]
    C --> D["Etapa 2 — AnalisadorFrequencia<br/>Top-100 frequentes e emergentes"]
    C --> E["Etapa 3 — AnalisadorSimilaridade<br/>índice invertido (token → manchetes)"]
    I["data/*.dat<br/>(consultas)"] --> F
    A --> F
    D --> F["Etapa 4 — Similaridade<br/>Jaccard por tokens + Top-10 + key-words"]
    E --> F
    F --> H["results/output.dat<br/>seek no CSV → título original<br/>(ex.: 1 in 12 qld drivers...)"]
    D --> G["results/top100_*.dat"]
```

**O que cada etapa faz, em detalhe:**

1. **Leitura e pré-processamento** — o arquivo é mapeado com `mmap` e dividido em
   blocos por thread. Cada thread normaliza, tokeniza e converte cada palavra em um
   `WordId` (inteiro); o **hash FNV-1a é calculado durante a tokenização**. Para cada
   linha válida, grava-se `offsetArquivo` (posição de *seek* no CSV). Após o merge,
   o `munmap` descarta o texto bruto da RAM — ficam só tokens + offsets.
2. **Frequências e emergentes** — uma única passada conta a frequência global e nas
   janelas temporais (vetores indexados por ID), calcula $C(p)$ e extrai os
   Top-100 por `partial_sort`.
3. **Índice invertido** — mapeia cada token (ID) para as posições das manchetes que
   o contêm, permitindo achar candidatos sem varrer toda a base.
4. **Similaridade** — lê consultas em `data/*.dat`, tokeniza com o mesmo pipeline,
   busca candidatos pelo índice invertido, aplica poda por tamanho e Jaccard com
   *stamp array*, mantém Top-10 em *min-heap* (`LIMIAR_SIMILARIDADE = 0.0`).
   Ao gravar `output.dat`, **`LeitorDados::lerMancheteOriginal`** faz *seek* no CSV
   e imprime o **título original** de cada similar (consulta continua sendo o texto
   do `.dat`).

## 🧪 Experimentos e Resultados

Para entender **o que o algoritmo de fato faz** em termos de custo, instrumentamos
cada etapa com `std::chrono` sobre a base completa (**1.243.846** manchetes válidas,
**98.226** palavras únicas, **6.300.075** tokens, média **5,065** tokens/manchete).

**Execução de referência** (`make run`, Debian 13, i5-10210U, 8 threads, *page cache*
quente):

| Etapa | Tempo (CPU) | % do total |
|-------|------------:|-----------:|
| 1 — Leitura + Tokenização | 0,599 s | ~54% |
| 2 — Frequências / janelas | 0,056 s | ~5% |
| 3 — Índice invertido | 0,199 s | ~18% |
| 4 — Similaridade (10 consultas) | 0,251 s | ~23% |
| **Total** | **1,105 s** | 100% |

Para comparações estáveis entre versões, use a **mediana de N execuções**
(`python3 scripts/benchmark.py --runs 20`). Os gráficos abaixo usam mediana histórica.

### Onde o tempo é gasto

![Tempo por etapa](docs/grafico_etapas.svg)

| Etapa | Tempo (CPU) | Observação |
|-------|------------:|-----------|
| 1 — Leitura + Tokenização | ~0,60 s | dominante (~54% do total) |
| 2 — Frequências / janelas | ~0,06 s | ~5% |
| 3 — Índice invertido | ~0,20 s | ~18% |
| 4 — Similaridade (Jaccard) | ~0,25 s (10 consultas) | ~23% |
| **Total** | **~1,10 s** | 100% |

**Discussão.** O custo continua dominado pela **Etapa 1** (I/O + tokenização).
A Etapa 4 inclui *seek* no CSV para cada similar impresso (~10 leituras por consulta),
custo desprezível frente ao índice invertido. Paralelizar as Etapas 2 e 3 **foi
testado e descartado** (contenção de memória; sem ganho líquido).

> ⚠️ Execuções isoladas variam (±0,1 s) por causa de *page cache* e processos em
> segundo plano; por isso reportamos a **mediana de 20 execuções**, não uma corrida
> solta.

### Impacto do multithreading

Como a Etapa 1 é a dominante, ela foi paralelizada. Medindo a mesma etapa variando
o número de núcleos disponíveis (via `taskset`):

![Escalabilidade da Etapa 1](docs/grafico_threads.svg)

| Núcleos | Etapa 1 | Aceleração |
|--------:|--------:|-----------:|
| 1 | 1,676 s | 1,0× |
| 4 | 0,847 s | 2,0× |
| 8 | 0,508 s | **3,3×** |

> Medido com `taskset -c` (mediana de 5 execuções por configuração).

**Discussão.** O ganho é real, porém **sublinear**: a leitura via `mmap` envolve
*page faults* tratados pelo kernel e a tokenização é limitada por **largura de
banda de memória**, não só por CPU. Ainda assim, paralelizar a **Etapa 1** derruba
o tempo dela de ~1,68 s (1 núcleo) para ~0,51 s (8 núcleos). As Etapas 2–4
permanecem **sequenciais** de propósito: já custam dezenas/centenas de ms, e
paralelizar 2+3 foi testado sem ganho (contenção de memória).

> Para reproduzir os gráficos: `python3 docs/gerar_graficos.py` (apenas biblioteca
> padrão do Python). Os tempos são impressos ao final de cada execução do programa.

## 💬 Análises e Conclusões

- O **maior salto de desempenho** veio de trocar `std::string` por **IDs inteiros**
  e `std::unordered_map` por **vetores indexados/hash customizada** — menos
  alocações, melhor cache e comparações mais baratas.
- Guardar os tokens num **buffer flat contíguo** (`CorpusManchetes`, *Structure of
  Arrays*) em vez de um `vector` por manchete eliminou ~1,2 milhão de alocações e
  melhorou a localidade de cache (~14% no total).
- Calcular o **hash FNV durante a tokenização** e otimizar o *merge* dos dicionários
  (reserva + reuso de hash) enxugaram a Etapa 1.
- A **eficiência da similaridade** não veio de "força bruta paralela", e sim de
  **algoritmo**: índice invertido + poda por tamanho + Jaccard sem alocação.
- A corretude foi validada: os rankings `.dat` mantêm os mesmos valores da versão
  anterior (variando apenas a ordem de empates, já que `partial_sort` não é estável).
- O Top-10 de similares **nunca repete o mesmo texto** na saída: deduplicação em
  `buscarSimilares` + barreira em `salvarOutputDat`.
- **`offsetArquivo` + seek:** similaridade só com tokens; títulos no `output.dat`
  vêm do CSV original (palavras ≤3 letras e pontuação preservadas na exibição).
- A Etapa 4 segue a especificação do PDF: consultas por **texto**, não por ID
  numérico — o programa tokeniza a consulta e busca similares diretamente no corpus.

## ⏱️ Análise Assintótica

Sejam: $n$ = nº de manchetes, $T$ = nº total de tokens, $V$ = nº de palavras
únicas, $P$ = nº de threads, $K$ = tamanho do Top-K.

| Etapa | Tempo | Espaço |
|-------|-------|--------|
| Leitura + tokenização | $O(T / P)$ (merge $O(T + V)$) | $O(T + V)$ |
| Frequências + emergentes | $O(T + V \log 100)$ | $O(V)$ |
| Construção do índice invertido | $O(T)$ | $O(T)$ |
| Similaridade (1 consulta) | $O(C \log K)$, $C$ = candidatos | $O(n)$ |
| Similaridade (N consultas) | $O(N \cdot C \log K)$ | $O(n)$ |
| **Total** | $\approx O(T)$ | $O(T + V)$ |

O `Dicionario` (open addressing) oferece inserção/busca **$O(1)$ amortizado**, e a
ordenação parcial evita o custo $O(V \log V)$ de ordenar o dicionário inteiro.

## ⚙️ Instalação e Configuração

**Pré-requisitos:** compilador C++ com C++17 (g++ recomendado), `make` e ambiente
Linux (o `mmap`/`pthread` são POSIX).

```bash
# 1. Clonar o repositório
git clone https://github.com/KairoHenrique/Monitoramento-de-Tendencias-em-Manchetes-de-Noticias.git
cd Monitoramento-de-Tendencias-em-Manchetes-de-Noticias

# 2. Baixar o corpus (não está no Git — ~60 MB)
#    https://www.kaggle.com/datasets/therohk/million-headlines
#    Salvar como data/input.csv (ou qualquer nome .csv em data/)

# 3. Consultas: o repositório traz data/input.dat (10 manchetes de teste).
#    O programa detecta automaticamente o .csv e o .dat em data/.
#    Para gerar outras consultas:
#    python3 scripts/gerar_20_exemplos.py   # requer input.csv + results/top100_emergentes.dat

# 4. Compilar
make clean && make

# 5. Executar
make run
# ou, com caminhos explícitos:
./monitor data/input.csv data/input.dat results/output.dat
```

O programa usa por padrão o **primeiro `.csv` e o primeiro `.dat`** encontrados em
`data/` (nomes livres). Argumentos na linha de comando sobrescrevem essa detecção.

O repositório inclui **`results/`** com saídas de exemplo (`top100_*.dat` e
`output.dat`) para validação sem rodar o corpus completo.

### Teste rápido (checklist)

| Passo | Comando / arquivo | Resultado esperado |
|-------|-------------------|--------------------|
| Compilar | `make` | gera `./monitor` |
| Rodar | `make run` | ~0,58 s total, sem erro |
| Rankings | `results/top100_frequentes.dat` | 100 linhas `Rank;Palavra;Freq` (versionado) |
| Emergentes | `results/top100_emergentes.dat` | 100 linhas com taxa $C(p)$ (versionado) |
| Similaridade | `results/output.dat` | 10 blocos (consulta + similares + key-words, versionado) |

Exemplo de bloco em `results/output.dat` (títulos **originais** relidos do CSV):

```
1 in 12 qld drivers test positive to drugs
80.00%;hundreds of qld drivers test positive for drugs
50.00%;two truck drivers test positive in queensland
--- KEY-WORDS ---
drugs
============
```

**Entrada de consultas (`data/*.dat`):** cada linha é o **texto da manchete
alvo** (conforme especificação do PDF). Linhas em branco e separadores compostos
apenas por `=` e espaços são ignorados. A consulta passa pelo mesmo
pré-processamento do corpus (minúsculas, apenas `a–z`, tokens com > 3 caracteres).

Para gerar 10 consultas **alternativas** (cenários com/sem similares e key-words):

```bash
make run   # gera top100_emergentes.dat na 1ª execução
python3 scripts/gerar_20_exemplos.py
cp data/consultas/nomes.dat data/input.dat
make run
```

**Saídas** (em `results/`, regeneradas a cada execução; exemplos versionados no Git):
- `results/top100_frequentes.dat` — `Rank;Palavra;Frequencia_Global`
- `results/top100_emergentes.dat` — `Rank;Palavra;Taxa_Crescimento;Frequencia_Global`
- `results/output.dat` — blocos por consulta no formato:

```
<texto da manchete alvo (consulta)>
<percentual>%;<texto similar>
--- KEY-WORDS ---
<palavra emergente>
============
```

Cada bloco traz até 10 similares com **textos distintos** (sem duplicatas),
ordenados por Jaccard decrescente. Se não houver candidatas, aparece
`Nenhuma manchete atingiu 70% de similaridade.`. Resumo de tempos por etapa é
impresso no terminal.

## 💻 Ambiente de teste

- **Processador:** 10th Gen Intel® Core™ i5-10210U (8 *threads* lógicas)
- **Memória RAM:** 7,5 GB
- **Sistema Operacional:** Debian GNU/Linux 13
- **Compilador:** GCC (g++), C++17

## ⚙️ Recursos Utilizados

`C++17` · `mmap` / `pthread` (POSIX) · `Make` · `Visual Studio Code` ·
`Python 3` (apenas para gerar os gráficos do relatório)

## 👥 Equipe

Trabalho desenvolvido para a disciplina de AEDS I (CEFET-MG, Campus Divinópolis).

<table>
  <tr>
    <td align="center" width="33%">
      <a href="https://github.com/KairoHenrique">
        <img src="https://github.com/KairoHenrique.png" width="100" height="100" style="border-radius: 50%;" alt="Kairo Henrique">
      </a>
      <br>
      <b>Kairo Henrique<br>Ferreira Martins</b>
      <br>
      <a href="https://github.com/KairoHenrique">github.com/KairoHenrique</a>
    </td>
    <td align="center" width="33%">
      <a href="https://github.com/1g0rX">
        <img src="https://github.com/1g0rX.png" width="100" height="100" style="border-radius: 50%;" alt="Igor Moreira Lopes">
      </a>
      <br>
      <b>Igor Moreira Lopes</b>
      <br>
      <a href="https://github.com/1g0rX">github.com/1g0rX</a>
    </td>
    <td align="center" width="33%">
      <a href="https://github.com/HeitorHenriqueZ">
        <img src="https://github.com/HeitorHenriqueZ.png" width="100" height="100" style="border-radius: 50%;" alt="Heitor Henrique Zonho">
      </a>
      <br>
      <b>Heitor Henrique Zonho</b>
      <br>
      <a href="https://github.com/HeitorHenriqueZ">github.com/HeitorHenriqueZ</a>
    </td>
  </tr>
</table>

