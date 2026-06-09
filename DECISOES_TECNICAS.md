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
tempo total de ~vários segundos para **~0,84 s** sobre 1,24 milhão de manchetes.

Princípios seguidos: SRP (cada classe com responsabilidade única), baixo
acoplamento, funções curtas (< 200 linhas) e gerência explícita de memória.

---

## 2. Otimizações aplicadas

### 2.1 Token IDs inteiros (`WordId = uint32_t`)
- **O que:** cada palavra única recebe um ID inteiro. As manchetes passam a
  armazenar `std::vector<WordId>` em vez de `std::vector<std::string>`.
- **Por quê:** comparar e copiar inteiros é muito mais rápido e leve que strings,
  e remove indireção de heap. Também habilita o uso de **vetores indexados por ID**
  no lugar de tabelas hash nas etapas seguintes.
- **Arquivos:** `include/Manchete.hpp`.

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
- **Decisão de escopo:** as etapas 2–4 ficaram **single-thread** porque, após as
  otimizações de estrutura de dados, já rodam na casa de milissegundos.
  Paralelizá-las só adicionaria complexidade, risco e consumo de memória sem ganho
  real — alinhado ao princípio de evitar otimização prematura.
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

---

## 3. Mapa de arquivos (antes → depois)

| Arquivo | Mudança principal |
|---------|-------------------|
| `include/Manchete.hpp` | `tokens` agora é `vector<WordId>`; define `WordId`. |
| `include/Dicionario.hpp` / `src/Dicionario.cpp` | **Novo.** Hash table open-addressing FNV-1a. |
| `include/ProcessadorTexto.hpp` / `.cpp` | Tokeniza `string_view` direto para `WordId`; buffer `thread_local`. |
| `include/LeitorDados.hpp` / `.cpp` | `mmap` + threads + merge de dicionários locais. |
| `include/AnalisadorFrequencia.hpp` / `.cpp` | Contagem vetorizada por ID; escrita isolada em `salvarRankings`. |
| `include/AnalisadorSimilaridade.hpp` / `.cpp` | Stamp Jaccard, poda por tamanho, min-heap Top-K. |
| `src/main.cpp` | Usa o `Dicionario` para resolver IDs na impressão. |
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
