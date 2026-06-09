# Decisões Técnicas e Registro de Modificações

Este documento descreve **o que foi modificado** no projeto e **a justificativa
(o porquê)** de cada decisão de arquitetura e otimização. O objetivo é servir
como relatório técnico das estruturas de dados e otimizações escolhidas.

---

## 1. Visão geral da mudança

O projeto original já era funcional, porém baseado em `std::string` para tokens,
`std::unordered_map` para contagens/índice e leitura linha a linha com
`std::getline`. O refatoramento manteve **exatamente o mesmo comportamento e
saída** (rankings idênticos), mas reescreveu o núcleo de dados para reduzir o
tempo total de ~vários segundos para **~0,70 s** (média com SoA) sobre 1,24 milhão
de manchetes — ver benchmark na seção 6.

Princípios seguidos: SRP (cada classe com responsabilidade única), baixo
acoplamento, funções curtas (< 200 linhas) e gerência explícita de memória.

---

## 2. Otimizações aplicadas

### 2.1 Token IDs inteiros (`WordId = uint32_t`)
- **O que:** cada palavra única recebe um ID inteiro. As manchetes passam a
  armazenar tokens como `WordId` (inicialmente em `vector<WordId>`, depois em
  buffer flat — ver §2.8).
- **Por quê:** comparar e copiar inteiros é muito mais rápido e leve que strings,
  e remove indireção de heap. Também habilita o uso de **vetores indexados por ID**
  no lugar de tabelas hash nas etapas seguintes.
- **Arquivos:** `include/Manchete.hpp`, `src/Manchete.cpp` (ver também §2.8).

### 2.2 Dicionário hash customizado (`Dicionario`)
- **O que:** hash table com *open addressing* (linear probing) e hashing
  **FNV-1a**, com capacidade potência de 2 e fator de carga < 0,7.
- **Por quê:** atende ao requisito de "Dicionários" da especificação, mas com
  melhor localidade de cache e sem nós encadeados do `std::unordered_map`.
  Guarda também o mapeamento reverso `ID -> palavra` para a saída.
- **Arquivos:** `include/Dicionario.hpp`, `src/Dicionario.cpp`.

### 2.3 Leitura com `mmap` + `string_view`
- **O que:** o arquivo é mapeado inteiro com `mmap` (paginação sob demanda do SO)
  e cada linha é manipulada via `std::string_view` apontando direto para a memória
  mapeada — **sem cópias**.
- **Por quê:** elimina o custo de `getline` (cópia linha a linha) e de alocar
  `std::string` por token. O texto bruto **não** é materializado em RAM; apenas os
  tokens filtrados (IDs) são mantidos, respeitando a regra de memória da spec.
- **Arquivos:** `src/LeitorDados.cpp`, `src/ProcessadorTexto.cpp`.

### 2.4 Multithreading na leitura/tokenização
- **O que:** o arquivo mapeado é dividido em N blocos (N = núcleos lógicos),
  alinhados ao início de linha. Cada thread processa seu bloco com **dicionário e
  vetor de manchetes locais** (zero contenção). Ao final, um *merge* remapeia os
  IDs locais para um dicionário global.
- **Por quê:** a leitura/tokenização é a etapa dominante (I/O + CPU). Dicionários
  locais por thread evitam *locks* e *race conditions*; o merge é O(palavras + tokens)
  e barato. Mediu-se ~2,6× de aceleração (ver Experimentos no README).
- **Decisão de escopo:** a Etapa 4 (similaridade) fica **single-thread** (custa
  ~6 ms; paralelizar não compensa). As Etapas 2 e 3 foram paralelizadas **entre
  si** (ver §2.11), não internamente.
- **Arquivos:** `include/LeitorDados.hpp`, `src/LeitorDados.cpp`.

### 2.5 Análise de frequência vetorizada
- **O que:** como os IDs são densos (`0..N-1`), `freqGlobal`, `janela0` e `janela4`
  viraram `std::vector<int>` indexados pelo ID, em vez de `unordered_map`.
- **Por quê:** acesso O(1) sem hashing nem alocação de nós. A taxa de crescimento
  `C(p) = (F_J5 - F_J1) / (F_J1 + 1)` é calculada em uma única passada.
- **Arquivos:** `include/AnalisadorFrequencia.hpp`, `src/AnalisadorFrequencia.cpp`.

### 2.6 Similaridade: stamp array + poda por tamanho + min-heap
- **Jaccard com stamp array:** em vez de criar `unordered_set` por manchete, um
  array de "stamps" (carimbos) marca tokens com um contador incremental,
  calculando a interseção **sem alocar memória** por comparação.
- **Poda por tamanho (size pruning):** dada uma manchete alvo com `a` tokens
  únicos, só podem atingir 70% de similaridade candidatas com tamanho na faixa
  `[ceil(a*0.7), floor(a/0.7)]`. Candidatas fora disso são descartadas antes do
  cálculo, eliminando a maioria das comparações.
- **Min-heap Top-K:** um `priority_queue` (min-heap) de tamanho fixo K=10 mantém as
  mais similares em O(n log K), em vez de ordenar todos os candidatos.
- **Índice invertido vetorizado:** `token (ID) -> posições das manchetes`, em
  `std::vector<std::vector<int>>`. Também memoriza o nº de tokens únicos por
  manchete para a poda.
- **Por quê:** transforma a busca O(n²) inviável em uma busca direcionada por
  poucos candidatos, atendendo o requisito de eficiência da spec.
- **Arquivos:** `include/AnalisadorSimilaridade.hpp`, `src/AnalisadorSimilaridade.cpp`.

### 2.7 Flags de compilação (Makefile)
- **O que:** `-O3 -march=native -pthread -DNDEBUG -funroll-loops -fomit-frame-pointer`.
- **Por quê:** `-march=native` gera código para o CPU exato; `-DNDEBUG` remove
  `assert`; `-funroll-loops`/`-fomit-frame-pointer` ajudam os *hot paths*;
  `-pthread` habilita o multithreading.
- **Arquivos:** `Makefile`.

### 2.8 Armazenamento flat dos tokens (`CorpusManchetes` — SoA)
- **O que:** em vez de ~1,2M de `std::vector<WordId>` (um por manchete), os
  tokens ficam num **único buffer contíguo** (`tokensFlat_`) e cada manchete guarda
  só metadados: `id`, `offset` e `tamanho`. Acesso via `corpus.tokens(i)`, que
  devolve uma faixa (`Span`) `[offset, offset + tamanho)`.
- **Por quê:** elimina ~1,2M alocações na heap, reduz ponteiros indiretos e melhora
  localidade de cache nas Etapas 1–3 (iteração sequencial sobre 6,3M tokens).
- **Ganho medido (A/B, 10 runs, mesma máquina):**
  - Antes (`vector` por manchete): total médio **0,812 s**
  - Depois (SoA): total médio **0,698 s**
  - **Δ ≈ 0,11 s (~14%)** — Etapa 1 −~22%; Etapa 3 −~15%
- **Complexidade para explicar:**
  - **Antes:** *"Cada manchete tem um `vector` de palavras."* — 1 frase, intuitivo.
  - **Depois:** exige SoA, offset/tamanho, buffer flat, `Span` e `adicionarRemapeado`
    no merge entre threads — **+1 camada conceitual** (~98 linhas novas).
  - **Veredicto:** bom argumento em relatório de estruturas de dados; ganho real
    porém incremental (não aparece numa execução isolada por variância do SO).
    Risco: offset errado = tokens corrompidos (bug silencioso).
- **Arquivos:** `include/Manchete.hpp`, `src/Manchete.cpp`, `LeitorDados`,
  `AnalisadorFrequencia`, `AnalisadorSimilaridade`, `main.cpp`.

### 2.9 FNV-1a calculado **durante** a tokenização
- **O que:** o hash FNV-1a de cada token é acumulado byte a byte **enquanto** o
  token é normalizado (no `ProcessadorTexto`), e passado pronto para o dicionário
  via `obterOuInserir(palavra, hash)`. Antes, o dicionário varria a palavra de
  novo só para hashear.
- **Por quê:** o tokenizador já percorre cada caractere; fundir o hash nesse mesmo
  laço torna o custo do hash praticamente **grátis** (uma operação xor+mul por
  byte que já estava sendo lido). Elimina uma segunda passada por ~6,3M tokens.
- **Cuidado de corretude:** as constantes FNV ficam centralizadas em `namespace fnv`
  (em `Dicionario.hpp`) e são usadas nos **dois** lugares. Se o tokenizador
  hasheasse diferente do dicionário, a busca falharia silenciosamente. Os bytes
  fundidos são exatamente os do `buffer` normalizado (caracteres descartáveis no
  meio da palavra não entram no buffer nem no hash), garantindo
  `hash_incremental == fnv::hash(buffer)`.
- **Arquivos:** `include/Dicionario.hpp` (`namespace fnv`, overload),
  `src/Dicionario.cpp`, `src/ProcessadorTexto.cpp`.

### 2.10 Merge otimizado (reserva + reuso de hash)
- **O que:** ao unir os dicionários locais das threads no global, duas melhorias:
  1. **Pré-reserva** do dicionário global (`reservar`) pela soma das palavras
     locais (limite superior do nº de únicas), evitando vários redimensionamentos
     da hash table durante o merge.
  2. **Reuso do hash** já memorizado em cada dicionário local (`hashDe(id)`),
     passado direto ao `obterOuInserir(palavra, hash)` — sem recomputar FNV para
     cada palavra de cada thread.
- **Por quê:** o merge é serial (roda depois do `join` das threads). Cada
  redimensionamento reinsere todas as chaves; pré-reservar remove esse custo. O
  reuso de hash elimina recomputo de FNV sobre dezenas de milhares de palavras.
- **Arquivos:** `include/Dicionario.hpp` (`reservar`, `hashDe`),
  `src/Dicionario.cpp`, `src/LeitorDados.cpp`.

### 2.11 Paralelização das Etapas 2 e 3
- **O que:** as Etapas 2 (frequências) e 3 (índice invertido) rodam em **duas
  threads** simultâneas, pois são independentes — ambas apenas **leem** `corpus` e
  `dicionario`, sem escrever em estado compartilhado. O bloco passa a custar
  ~`max(Etapa2, Etapa3)` em vez de `Etapa2 + Etapa3`.
- **Por quê:** a Etapa 3 (~0,22 s) domina o bloco; sobrepor a Etapa 2 (~0,06 s)
  economiza ~0,05 s de *wall*. Sem locks: a `AnalisadorFrequencia` produz seu
  próprio `ResultadoAnalise` e a `AnalisadorSimilaridade` constrói seus próprios
  vetores; não há *data race*.
- **Detalhe de implementação:** como `AnalisadorSimilaridade` guarda uma
  referência (`const Dicionario&`) e não é reatribuível, ela é construída **dentro**
  da thread via `std::unique_ptr` (`make_unique`), e o `main` usa `*analisadorPtr`
  após o `join`.
- **Ressalva honesta:** o ganho **líquido no total** é pequeno (~0,02–0,05 s) e
  varia, porque as duas threads competem por **banda de memória** (ambas varrem os
  6,3M tokens). Foi mantida por ser barata e não regredir; em medições isoladas o
  efeito pode sumir sob o ruído do SO.
- **Arquivos:** `src/main.cpp`.

---

## 3. Mapa de arquivos (antes → depois)

| Arquivo | Mudança principal |
|---------|-------------------|
| `include/Manchete.hpp` / `src/Manchete.cpp` | **SoA:** `CorpusManchetes` com buffer flat + offset/tamanho. |
| `include/Dicionario.hpp` / `src/Dicionario.cpp` | **Novo.** Hash table open-addressing FNV-1a. |
| `include/ProcessadorTexto.hpp` / `.cpp` | Tokeniza `string_view` direto para `WordId`; buffer `thread_local`. |
| `include/LeitorDados.hpp` / `.cpp` | `mmap` + threads + merge de dicionários locais. |
| `include/AnalisadorFrequencia.hpp` / `.cpp` | Contagem vetorizada por ID; escrita isolada em `salvarRankings`. |
| `include/AnalisadorSimilaridade.hpp` / `.cpp` | Stamp Jaccard, poda por tamanho, min-heap Top-K. |
| `src/main.cpp` | Resolve IDs via `Dicionario`; paraleliza Etapas 2+3 (§2.11). |
| `Makefile` | Flags de alta performance + `-pthread`. |

---

## 4. Conformidade com a especificação

- **Pré-processamento** (minúsculas, só `a-z`, tokenização por espaço, descarte de
  tokens com ≤ 3 caracteres): preservado em `ProcessadorTexto`.
- **Dicionários, ordenação parcial e vetor de objetos:** todos presentes
  (`Dicionario`, `std::partial_sort`/min-heap, `std::vector<Manchete>`).
- **Memória — não carregar o texto bruto:** atendido. Com `mmap` o SO faz paginação
  sob demanda; nenhum buffer com o texto original de 1M linhas é mantido pelo
  programa, apenas os tokens filtrados (IDs).
- **Makefile funcional:** sim.

### Observação honesta sobre `mmap`
A spec proíbe "carregar o texto bruto original de 1 milhão de linhas". O `mmap`
**não copia** o arquivo para a RAM — o conteúdo é paginado sob demanda e nunca é
materializado num buffer pelo processo. Ainda assim, se o avaliador interpretar a
regra de forma estritamente literal (o texto fica *acessível* via ponteiro), há
risco. A decisão de usar `mmap` foi tomada explicitamente pela equipe visando
eficiência; caso necessário, é trivial voltar a uma leitura sequencial sem
materializar o texto (a interface de `LeitorDados` permanece a mesma).

---

## 5. Corretude (validação)

A saída foi comparada com a versão anterior do projeto:

- `top100_frequentes.txt`: **idêntico**.
- `top100_emergentes.txt`: mesmos valores; difere apenas na ordem de **empates**
  (palavras com a mesma taxa de crescimento), pois a ordem de iteração passou a ser
  por `WordId`. Como `std::partial_sort` não é estável, isso é esperado e não afeta
  a corretude dos valores.

---

## 6. Roadmap de otimizações (prioridade × esforço × ganho)

Legenda de **status:** ✅ implementado · 🧪 testado e descartado · ⏳ pendente

| # | Otimização | Esforço | Ganho (medido/estimado) | Complexidade p/ explicar | Status |
|:-:|------------|:-------:|:------------------------:|:------------------------:|:------:|
| 1 | **Paralelizar Etapas 2 + 3** (freq ∥ índice invertido) | Baixo | ~0,02–0,05 s no total (limitado por banda de memória) | Média — 2 threads, `unique_ptr`, join antes da Etapa 4 | ✅ implementado |
| 2 | **FNV durante tokenização** (hash no scan, zero recomputo) | Baixo | parte da melhora da Etapa 1 (some o 2º scan de ~6,3M tokens) | Baixa — 1 detalhe no `ProcessadorTexto` | ✅ implementado |
| 3 | **Otimizar merge** (reserva + reuso de hash) | Médio | reduz redimensionamentos + recomputo de FNV no merge | Média — fase de merge mais inteligente | ✅ implementado |
| 4 | **Flat storage (SoA)** — `CorpusManchetes` | Médio/alto | **~0,11 s (~14%)** total; Etapa 1 −22%, Etapa 3 −15% | **Alta** — SoA, offset, span, merge remapeado | ✅ implementado |
| 5 | **Índice invertido na leitura** (funde Etapa 1 + 3) | Alto | ~0,17 s (elimina Etapa 3 separada) | **Muito alta** — merge do índice entre threads | ⏳ não feito (a pedido) |
| 6 | **PGO + `-flto`** no Makefile | Mínimo | ~0–0,05 s (marginal neste workload I/O-bound) | Baixa — só flags de build | 🧪 descartado |

### Itens fora do código (decisão consciente)

- **#5 Índice invertido na leitura:** deixado de fora a pedido. Seria o maior
  refactor (fundir construção do índice no laço de leitura, com merge do índice
  entre threads) para ~0,17 s — alto risco/complexidade para o ganho.
- **#6 PGO + `-flto`:** testado; ganho marginal (workload é I/O-bound) e o PGO
  exige um passo de build em duas fases. Não compensou a complexidade no Makefile.

### Baseline atual (todas as otimizações ativas)

| Otimização | Ganho aproximado | Complexidade | §  |
|------------|------------------:|:------------:|:--:|
| Token IDs (`WordId`) | Alto | Média | 2.1 |
| Dicionário hash customizado | Médio | Média | 2.2 |
| `mmap` + `string_view` | Alto | Média (risco spec) | 2.3 |
| Multithreading na leitura | ~2,6× na Etapa 1 | Alta | 2.4 |
| Frequência vetorizada | Médio | Baixa | 2.5 |
| Stamp Jaccard + poda + min-heap | Etapa 4 ~6 ms | Média | 2.6 |
| Flags de compilação | Baixo | Baixa | 2.7 |
| SoA (`CorpusManchetes`) | ~14% total | Alta | 2.8 |
| FNV durante tokenização | parte da Etapa 1 | Baixa | 2.9 |
| Merge otimizado | parte da Etapa 1 | Média | 2.10 |
| Paralelizar Etapas 2+3 | ~0,02–0,05 s | Média | 2.11 |

**Tempo total atual:** ~**0,68 s** (média, 15–20 runs) sobre 1,24M manchetes.

### Como medir ganhos de forma confiável

Execuções isoladas variam **±0,08 s** (page cache, apps em background). Usar:

```bash
make clean && make
python3 scripts/benchmark.py --runs 20 --quiet
```

Comparar **média/mediana** de 20 runs, não uma execução solta.

### Texto pronto para apresentação (SoA)

> Em vez de 1,2 milhão de `vector` pequenos na heap, usamos um único buffer
> contíguo de tokens (`tokensFlat`) e cada manchete guarda apenas `offset` +
> `tamanho` (Structure of Arrays). Isso reduz alocações e melhora a localidade
> de cache. Medimos ~0,11 s de ganho (~14%) na base completa, com custo de
> explicar um conceito a mais na arquitetura de dados.
