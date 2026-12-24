<p align="center"><a href="README.md">🇧🇷 Português</a> · <b>🇺🇸 English</b> · <a href="README.es.md">🇪🇸 Español</a></p>

# 📰 Trend Monitoring in News Headlines 📰

<p align="center">
  <img src="https://img.shields.io/badge/status-completed-brightgreen?style=flat-square" alt="status completed">
  <img src="https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=c%2B%2B&logoColor=white" alt="C++17">
  <img src="https://img.shields.io/badge/platform-Linux-FCC624?style=flat-square&logo=linux&logoColor=black" alt="Linux">
  <img src="https://img.shields.io/badge/build-Make-427819?style=flat-square" alt="Make">
  <img src="https://img.shields.io/badge/AEDS%20I-CEFET--MG-8B0000?style=flat-square" alt="AEDS I CEFET-MG">
  <a href="https://github.com/KairoHenrique/Monitoramento-de-Tendencias-em-Manchetes-de-Noticias">
    <img src="https://img.shields.io/badge/repository-GitHub-181717?style=flat-square&logo=github&logoColor=white" alt="GitHub">
  </a>
</p>

## 📃 Introduction

Every day, news outlets publish thousands of headlines, and hidden inside this
continuous stream of text are the **trends of public discourse**: which topics
dominate, which terms are gaining traction over the years, and which headlines
essentially talk about the same thing. Analyzing this volume by "brute force" is
infeasible — comparing all headlines against each other would cost $O(n^2)$.

This project tackles the problem with **efficient data structures**: a custom
dictionary for term counting, partial sorting for rankings, and an inverted
index for targeted similarity search. As a result, it processes **1.24 million
headlines in about 0.59 seconds** (median of 100 runs in the test environment
below).

## 📑 Project Description

The system reads the [*A Million News Headlines*](https://www.kaggle.com/datasets/therohk/million-headlines)
dataset (`data/*.csv`, `YYYYMMDD,text` format) and answers three questions:

1. **What are the most frequent words?** (Global Top-100)
2. **Which terms are emerging?** — words that grew the most between the first
   and last time windows, using the growth rate
   $C(p) = \dfrac{F_{J5}(p) - F_{J1}(p)}{F_{J1}(p) + 1}$ (Top-100).
3. **Given a target headline (query text), what are the 10 most similar ones**
   (highest Jaccard Index among candidates) and which emerging words appear in
   that context (*key-words*)?

Assignment proposed by Professor **Michel Pires Silva**, for the *Algorithms and
Data Structures I* (*Algoritmos e Estruturas de Dados I*) course at the Federal
Center for Technological Education of Minas Gerais (CEFET-MG), Campus V —
Divinópolis.

### 📌 1. Preprocessing of Each Headline

So that "Apple", "apple!", and "apple" count as the same term, each line goes
through:

1. **Case normalization:** everything to lowercase.
2. **Noise removal:** keeps only `a–z` characters; punctuation, digits, and
   symbols are discarded (via a precomputed 256-entry *lookup* table).
3. **Tokenization:** splitting by spaces.
4. **Length constraint:** discards tokens with **≤ 3 characters**.

> Example: `"The 2023 Olympics are AMAZING!"` → `[olympics, amazing]`

The preprocessor **does not remove duplicate headlines** from the corpus: the
same headline may appear on different dates in the dataset (each line has a
unique ID and counts toward frequencies/emerging terms). In Stage 4, the Top-10
deduplicates internally by **tokenized text**; in the **output** (`output.dat`),
each similar headline is re-read from the original CSV via `offsetArquivo`
(seek), preserving short words and punctuation.

### 📌 2. Required Data Structures (and How They Were Implemented)

| Requirement | Implementation in this project |
|-------------|--------------------------------|
| **Dictionaries** | `Dicionario`: custom hash table (*open addressing* + FNV-1a). |
| **Partial sorting** | `std::partial_sort` (Top-100) and min-heap `priority_queue` (Top-10). |
| **Array of Objects** | `CorpusManchetes`: vector of `Manchete` + **flat** token buffer (integer IDs) in a single contiguous area (*Structure of Arrays*). |

## 📁 Overall Project Structure

Each directory has **a clear role**: source code in `src/`/`include/`, program
outputs in `results/`, documentation in `docs/`, and auxiliary tools in
`tools/`.

```
Monitoramento-de-Tendencias-em-Manchetes-de-Noticias/
├── Makefile                      # Build configuration (performance flags)
├── README.md                     # Original README (tracked in Git)
├── include/                      # Header files (.hpp)
├── src/                          # Implementations (.cpp) + main.cpp
├── data/                         # Corpus (.csv) + queries (.dat)
│   ├── input.csv                 # untracked — download from Kaggle
│   └── input.dat                 # 10 sample queries (tracked)
├── results/                      # Output from the monitor executable (*.dat)
│   ├── top100_frequentes.dat
│   ├── top100_emergentes.dat
│   └── output.dat
├── docs/                         # Academic documentation
│   ├── relatorio.tex             # LaTeX report (source)
│   ├── relatorio.pdf             # Generated PDF (keep alongside .tex)
│   ├── graficos/                 # SVG/PDF figures (generated by tools/)
│   └── especificacao/            # Assignment specification (pratica.txt)
└── tools/                        # Auxiliary scripts (not part of the binary)
    ├── benchmark.py              # Median timings per stage
    ├── preparar_benchmark.sh     # Compiles and prepares the benchmark environment
    ├── gerar_graficos.py         # Generates docs/graficos/grafico_etapas.* from JSON
    ├── gerar_consultas.py        # Generates test queries in data/consultas/
    └── benchmark/                # Benchmark JSON and logs (generated locally)
```

> **PDF Report:** compile with `cd docs && pdflatex relatorio.tex` (twice to
> update the table of contents). Keep only `relatorio.tex` and `relatorio.pdf` in
> the repository; auxiliary files (`.aux`, `.log`, `.out`, `.toc`) are
> generated locally and ignored by Git.

## 👨‍💻 Implementation

The execution flow is a **4-stage pipeline**, each encapsulated in a class with
a single responsibility:

```mermaid
flowchart TD
    A["data/*.csv<br/>(1.24M lines)"] --> B["Stage 1 — LeitorDados<br/>mmap + N threads<br/>tokenizes + records offsetArquivo (seek)<br/>munmap — raw text discarded"]
    B --> C["CorpusManchetes (SoA)<br/>WordId tokens + offset per line<br/>+ global Dictionary"]
    C --> D["Stage 2 — AnalisadorFrequencia<br/>Top-100 frequent and emerging terms"]
    C --> E["Stage 3 — AnalisadorSimilaridade<br/>inverted index (token → headlines)"]
    I["data/*.dat<br/>(queries)"] --> F
    A --> F
    D --> F["Stage 4 — Similarity<br/>Token-based Jaccard + Top-10 + key-words"]
    E --> F
    F --> H["results/output.dat<br/>seek in CSV → original title<br/>(e.g.: 1 in 12 qld drivers...)"]
    D --> G["results/top100_*.dat"]
```

**What each stage does, in detail:**

1. **Reading and preprocessing** — the file is mapped with `mmap` and split into
   chunks across threads. Each thread normalizes, tokenizes, and converts each
   word into a `WordId` (integer); the **FNV-1a hash is computed during
   tokenization**. For each valid line, `offsetArquivo` (CSV *seek* position) is
   stored. After merging, `munmap` discards the raw text from RAM — only tokens
   + offsets remain.
2. **Frequencies and emerging terms** — a single pass counts global frequency
   and frequencies across time windows (ID-indexed vectors), computes $C(p)$,
   and extracts the Top-100 using `partial_sort`.
3. **Inverted index** — maps each token (ID) to the positions of headlines that
   contain it, making it possible to find candidates without scanning the entire
   dataset.
4. **Similarity** — reads queries from `data/*.dat`, tokenizes them with the
   same pipeline, fetches candidates via the inverted index, computes Jaccard
   with an intersection vector and *stamp array*, keeps the Top-10 in a
   *min-heap* (`LIMIAR_SIMILARIDADE = 0.0`), and deduplicates by text.
   When writing `output.dat`, **`LeitorDados::lerMancheteOriginal`** seeks into
   the CSV and prints the **original title** of each similar headline (the query
   remains the text from `.dat`).

## 🧪 Experiments and Results

To understand **what the algorithm actually does** in terms of cost, we
instrumented each stage with `std::chrono` over the full dataset (**1,243,846**
valid headlines, **98,226** unique words, **6,300,075** tokens, average
**5.065** tokens/headline).

**Reference run** (`tools/benchmark.py --runs 100 --warmup 3`, Intel Core
i7-1255U, 12 threads, 38 GB RAM, Debian GNU/Linux, warm *page cache*):

| Stage | Time (CPU) | % of total |
|-------|-----------:|-----------:|
| 1 — Reading + Tokenization | 0.260 s | ~44% |
| 2 — Frequencies / windows | 0.037 s | ~6% |
| 3 — Inverted index | 0.118 s | ~20% |
| 4 — Similarity (10 queries) | 0.178 s | ~30% |
| **Total** | **0.593 s** | 100% |

Observed range (100 runs): total between **0.572 s** and **0.666 s**
(standard deviation ≈ 0.022 s).

For stable comparisons across versions, use the **median of N runs**
(`python3 tools/benchmark.py --runs 100`). SVG charts are generated locally
from the JSON — see [Reproducible benchmark](#-benchmark).

### Where the Time Is Spent

![Time per stage — median of 100 runs](docs/graficos/grafico_etapas.svg)

| Stage | Median (CPU) | Notes |
|-------|-------------:|-------|
| 1 — Reading + Tokenization | 0.260 s | dominant (~44% of total) |
| 2 — Frequencies / windows | 0.037 s | ~6% |
| 3 — Inverted index | 0.118 s | ~20% |
| 4 — Similarity (Jaccard) | 0.178 s (10 queries) | ~30% |
| **Total** | **0.593 s** | 100% |

**Discussion.** Cost continues to be dominated by **Stage 1** (I/O +
tokenization). Stage 4 includes CSV *seeks* for each printed similar headline
(~10 reads per query), a negligible cost compared to the inverted index.
Parallelizing Stages 2 and 3 **was tested and discarded** (memory contention;
no net gain).

> ⚠️ Single runs vary due to *page cache* and background processes; that is why
> we report the **median of 100 runs**, not a one-off run.

### Impact of Multithreading

Stage 1 uses `std::thread::hardware_concurrency()` threads (12 in the reference
environment). During development, we measured how reading/tokenization time
scales with 1, 4, 8, and 12 threads — **reference results** below (not
reproducible with the current repository, which fixes parallelism to hardware
concurrency):

![Stage 1 scalability](docs/graficos/grafico_threads.svg)

| Threads | Stage 1 (median) | Speedup |
|--------:|-----------------:|--------:|
| 1 | 0.712 s | 1.0× |
| 4 | 0.392 s | 1.8× |
| 8 | 0.298 s | 2.4× |
| 12 | 0.281 s | **2.5×** |

**Discussion.** The speedup is real, though **sublinear**: reading via `mmap`
involves *page faults* handled by the kernel, and tokenization is limited by
**memory bandwidth**, not just CPU. In normal program execution, Stage 1 uses
all available logical threads (~0.26 s on this machine). Stages 2–4 remain
**sequential** on purpose; parallelizing 2+3 was tested with no gain (memory
contention).

## 📊 Benchmark

To measure timings reliably (with minimal interference), close other heavy
programs, compile in release mode, and run **100 executions** with warmup:

```bash
make clean && make

mkdir -p tools/benchmark

python3 tools/benchmark.py \
  --runs 100 \
  --warmup 3 \
  --quiet \
  --log-file tools/benchmark/benchmark_100.log \
  --json-out tools/benchmark/benchmark_100.json
```

The command above:

- executes 3 *warmups* (discarded) + 100 valid measurements;
- saves the full log to `tools/benchmark/benchmark_100.log`;
- saves statistics (min/mean/median/max/stddev) in JSON.

After running it, generate the stage timing chart:

```bash
python3 tools/gerar_graficos.py \
  --json tools/benchmark/benchmark_100.json
# output: docs/graficos/grafico_etapas.svg (+ PDF for docs/relatorio.tex)
```

The multithreading scalability chart (`docs/graficos/grafico_threads.svg`) is
versioned as a **reference** from the development analysis; there is no script
in the repository to reproduce it.

**Tip:** with `data/input.csv` present, the benchmark uses the full corpus
(~1.24M headlines). Without the CSV, the command fails — download the Kaggle
dataset first.

## 💬 Analyses and Conclusions

- The **biggest performance leap** came from replacing `std::string` with
  **integer IDs** and `std::unordered_map` with **indexed vectors/custom hash
  tables** — fewer allocations, better cache locality, and cheaper comparisons.
- Storing tokens in a **contiguous flat buffer** (`CorpusManchetes`, *Structure
  of Arrays*) instead of one `vector` per headline eliminated ~1.2 million
  allocations and improved cache locality (~14% overall).
- Computing the **FNV hash during tokenization** and optimizing dictionary
  *merging* (capacity reservation + hash reuse) trimmed Stage 1 further.
- **Similarity efficiency** did not come from "parallel brute force", but from
  the **algorithm**: inverted index + Jaccard + text deduplication, with zero
  per-candidate allocations.
- Correctness was validated: the `.dat` rankings retain the same values as the
  previous version (only tie ordering differs, since `partial_sort` is not
  stable).
- The Top-10 similar headlines **never repeat the same text** in the output:
  deduplication in `buscarSimilares` + guard in `salvarOutputDat`.
- **`offsetArquivo` + seek:** similarity uses only tokens; titles in
  `output.dat` come from the original CSV (words ≤3 letters and punctuation are
  preserved in display).
- Stage 4 follows the PDF specification: queries by **text**, not numeric ID —
  the program tokenizes the query and searches for similar headlines directly
  in the corpus.

## ⏱️ Asymptotic Analysis

Let: $n$ = number of headlines, $T$ = total number of tokens, $V$ = number of
unique words, $P$ = number of threads, $K$ = Top-K size.

| Stage | Time | Space |
|-------|------|-------|
| Reading + tokenization | $O(T / P)$ (merge $O(T + V)$) | $O(T + V)$ |
| Frequencies + emerging | $O(T + V \log 100)$ | $O(V)$ |
| Inverted index construction | $O(T)$ | $O(T)$ |
| Similarity (1 query) | $O(C \log K)$, $C$ = candidates | $O(n)$ |
| Similarity (N queries) | $O(N \cdot C \log K)$ | $O(n)$ |
| **Total** | $\approx O(T)$ | $O(T + V)$ |

`Dicionario` (open addressing) provides **$O(1)$ amortized** insertion/lookup,
and partial sorting avoids the $O(V \log V)$ cost of sorting the entire
dictionary.

## ⚙️ Installation and Setup

**Prerequisites:** C++ compiler with C++17 support (g++ recommended), `make`,
and a Linux environment (`mmap`/`pthread` are POSIX).

```bash
# 1. Clone the repository
git clone https://github.com/KairoHenrique/Monitoramento-de-Tendencias-em-Manchetes-de-Noticias.git
cd Monitoramento-de-Tendencias-em-Manchetes-de-Noticias

# 2. Download the corpus (not in Git — ~60 MB)
#    https://www.kaggle.com/datasets/therohk/million-headlines
#    Save as data/input.csv (or any .csv filename in data/)

# 3. Queries: the repository includes data/input.dat (10 test headlines).
#    The program automatically detects the .csv and .dat files in data/.
#    To generate additional queries:
#    python3 tools/gerar_consultas.py   # requires input.csv + results/top100_emergentes.dat

# 4. Build
make clean && make

# 5. Run
make run
# or, with explicit paths:
./monitor data/input.csv data/input.dat results/output.dat
```

By default, the program uses the **first `.csv` and the first `.dat`** found in
`data/` (any filename). Command-line arguments override this auto-detection.

The repository includes **`results/`** with sample outputs (`top100_*.dat` and
`output.dat`) for validation without running the full corpus.

### Quick Test (Checklist)

| Step | Command / file | Expected result |
|------|----------------|-----------------|
| Build | `make` | generates `./monitor` |
| Run | `make run` | ~0.59 s total (median), no errors |
| Rankings | `results/top100_frequentes.dat` | 100 lines `Rank;Palavra;Freq` (tracked) |
| Emerging | `results/top100_emergentes.dat` | 100 lines with growth rate $C(p)$ (tracked) |
| Similarity | `results/output.dat` | 10 blocks (query + similar + key-words, tracked) |

Example block in `results/output.dat` (**original** titles re-read from the
CSV):

```
1 in 12 qld drivers test positive to drugs
80.00%;hundreds of qld drivers test positive for drugs
50.00%;two truck drivers test positive in queensland
--- KEY-WORDS ---
drugs
============
```

**Query input (`data/*.dat`):** each line is the **text of the target headline**
(per the PDF specification). Blank lines and separators made only of `=` and
spaces are ignored. The query goes through the same preprocessing as the corpus
(lowercase, `a–z` only, tokens > 3 characters).

To generate 10 **alternative** queries (scenarios with/without similar headlines
and key-words):

```bash
make run   # generates top100_emergentes.dat on the 1st run
python3 tools/gerar_consultas.py
cp data/consultas/nomes.dat data/input.dat
make run
```

**Outputs** (in `results/`, regenerated on every run; sample outputs tracked in
Git):
- `results/top100_frequentes.dat` — `Rank;Palavra;Frequencia_Global`
- `results/top100_emergentes.dat` — `Rank;Palavra;Taxa_Crescimento;Frequencia_Global`
- `results/output.dat` — blocks per query in the format:

```
<target headline text (query)>
<percentage>%;<similar text>
--- KEY-WORDS ---
<emerging word>
============
```

Each block contains up to 10 similar headlines with **distinct texts** (no
duplicates), sorted by descending Jaccard score. If no candidates are found,
`Nenhuma manchete similar encontrada.` is printed. A per-stage timing summary is
printed to the terminal.

## 💻 Test Environment

- **Processor:** 12th Gen Intel® Core™ i7-1255U (12 logical *threads*)
- **RAM:** 38 GB
- **Operating System:** Debian GNU/Linux (trixie/sid)
- **Compiler:** GCC (g++), C++17
- **Benchmark:** median of **100 runs** + 3 *warmups* (`tools/benchmark/benchmark_100.json`, Jun/2026)

## ⚙️ Technologies Used

`C++17` · `mmap` / `pthread` (POSIX) · `Make` · `Visual Studio Code` ·
`Python 3` (benchmarking, chart generation, and query generation in `tools/`)

## 👥 Team

Project developed for the AEDS I course (CEFET-MG, Campus Divinópolis).

<table>
  <tr>
    <td align="center" width="33%">
      <a href="https://github.com/HeitorHenriqueZ">
        <img src="https://github.com/HeitorHenriqueZ.png" width="100" height="100" style="border-radius: 50%;" alt="Heitor Henrique Zonho">
      </a>
      <br>
      <b>Heitor Henrique Zonho</b>
      <br>
      <a href="https://github.com/HeitorHenriqueZ">github.com/HeitorHenriqueZ</a>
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
      <a href="https://github.com/KairoHenrique">
        <img src="https://github.com/KairoHenrique.png" width="100" height="100" style="border-radius: 50%;" alt="Kairo Henrique">
      </a>
      <br>
      <b>Kairo Henrique<br>Ferreira Martins</b>
      <br>
      <a href="https://github.com/KairoHenrique">github.com/KairoHenrique</a>
    </td>
  </tr>
</table>
