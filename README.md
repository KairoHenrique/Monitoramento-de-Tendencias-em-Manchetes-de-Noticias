# 📰 Monitoramento de Tendências em Manchetes de Notícias 📰

## 📃 Introdução

A cada dia, veículos de imprensa publicam milhares de manchetes, e nesse fluxo
contínuo de texto estão escondidas as **tendências do discurso público**: quais
assuntos dominam, quais termos estão ganhando tração ao longo dos anos e quais
manchetes falam essencialmente da mesma coisa. Analisar esse volume "na força
bruta" é inviável — comparar todas as manchetes entre si custaria $O(n^2)$.

Este projeto ataca o problema com **estruturas de dados eficientes**: um
dicionário customizado para contagem de termos, ordenação parcial para os
rankings e um índice invertido para busca de similaridade direcionada. O
resultado processa **1,24 milhão de manchetes em menos de 1 segundo**.

## 📑 Descrição do projeto

O sistema lê a base [*A Million News Headlines*](https://www.kaggle.com/datasets/therohk/million-headlines)
(`data/input.csv`, formato `YYYYMMDD,texto`) e responde a três perguntas:

1. **Quais são as palavras mais frequentes?** (Top-100 global)
2. **Quais termos são emergentes?** — palavras que mais cresceram entre a primeira
   e a última janela temporal, pela taxa
   $C(p) = \dfrac{F_{J5}(p) - F_{J1}(p)}{F_{J1}(p) + 1}$ (Top-100).
3. **Dada uma manchete alvo, quais são as 10 mais similares** (Índice de Jaccard
   $\geq 70\%$) e quais palavras emergentes aparecem nesse contexto (*key-words*)?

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

### 📌 2. Estruturas de dados obrigatórias (e como foram atendidas)

| Requisito | Implementação neste projeto |
|-----------|-----------------------------|
| **Dicionários** | `Dicionario`: hash table customizada (*open addressing* + FNV-1a). |
| **Ordenação parcial** | `std::partial_sort` (Top-100) e min-heap `priority_queue` (Top-10). |
| **Vetor de Objetos** | `std::vector<Manchete>`, com tokens em IDs inteiros. |

## 📁 Estrutura Geral do Projeto

```
Monitoramento-de-Tendencias-em-Manchetes-de-Noticias/
├── Makefile                      # Automação da compilação (flags de performance)
├── README.md                     # Este arquivo
├── DECISOES_TECNICAS.md          # Modificações, decisões e justificativas
├── include/                      # Cabeçalhos (.hpp)
│   ├── Manchete.hpp              # Struct da manchete + tipo WordId
│   ├── Dicionario.hpp           # Hash table customizada (palavra <-> ID)
│   ├── ProcessadorTexto.hpp     # Normalização e tokenização
│   ├── LeitorDados.hpp          # Leitura (mmap + multithreading)
│   ├── AnalisadorFrequencia.hpp # Frequências e termos emergentes
│   └── AnalisadorSimilaridade.hpp # Índice invertido + Jaccard
├── src/                          # Implementações (.cpp)
│   ├── main.cpp                  # Orquestração e medição de tempos
│   ├── Dicionario.cpp
│   ├── ProcessadorTexto.cpp
│   ├── LeitorDados.cpp
│   ├── AnalisadorFrequencia.cpp
│   └── AnalisadorSimilaridade.cpp
├── data/                         # input.csv (base de manchetes)
├── docs/                         # Gráficos do relatório + gerador
├── results/                      # Rankings gerados (top100_frequentes.txt, top100_emergentes.txt)
└── misc/                         # Especificação do trabalho (pratica.pdf)
```

## 👨‍💻 Implementação

O fluxo de execução é uma **pipeline de 4 etapas**, cada uma encapsulada em uma
classe com responsabilidade única:

```mermaid
flowchart TD
    A["input.csv<br/>(1,24M linhas)"] --> B["Etapa 1 — LeitorDados<br/>mmap + N threads<br/>normaliza, tokeniza, gera WordId"]
    B --> C["Vetor de Manchetes<br/>tokens como uint32_t<br/>+ Dicionário global"]
    C --> D["Etapa 2 — AnalisadorFrequencia<br/>contagem por janelas (J1..J5)<br/>Top-100 frequentes e emergentes"]
    C --> E["Etapa 3 — AnalisadorSimilaridade<br/>constrói índice invertido<br/>(token → manchetes)"]
    D --> F["Etapa 4 — Similaridade da manchete alvo<br/>poda por tamanho + Jaccard (stamp)<br/>min-heap Top-10 + key-words"]
    E --> F
    D --> G["results/top100_frequentes.txt<br/>results/top100_emergentes.txt"]
    F --> H["Top-10 similares + key-words<br/>(saída no terminal)"]
```

**O que cada etapa faz, em detalhe:**

1. **Leitura e pré-processamento** — o arquivo é mapeado com `mmap` e dividido em
   blocos por thread. Cada thread normaliza, tokeniza e converte cada palavra em um
   `WordId` (inteiro) usando um dicionário local; ao final, os dicionários locais
   são mesclados em um global. **Nenhuma cópia do texto bruto** é mantida.
2. **Frequências e emergentes** — uma única passada conta a frequência global e nas
   janelas temporais (vetores indexados por ID), calcula $C(p)$ e extrai os
   Top-100 por `partial_sort`.
3. **Índice invertido** — mapeia cada token (ID) para as posições das manchetes que
   o contêm, permitindo achar candidatos sem varrer toda a base.
4. **Similaridade** — para a manchete alvo, busca candidatos pelo índice, aplica
   **poda por tamanho**, calcula o Jaccard com **array de carimbos** (sem alocação)
   e mantém as 10 melhores em um **min-heap**; por fim cruza com as emergentes.

> 📌 Os detalhes de cada decisão de projeto e otimização estão em
> **[`DECISOES_TECNICAS.md`](DECISOES_TECNICAS.md)**.

## 🧪 Experimentos e Resultados

Para entender **o que o algoritmo de fato faz** em termos de custo, instrumentamos
cada etapa com `std::chrono` e medimos sobre a base completa (**1.243.846**
manchetes válidas, **98.226** palavras únicas, **6.300.075** tokens). Os números
abaixo são a **média de 5 execuções** na máquina de teste.

### Onde o tempo é gasto

![Tempo médio por etapa](docs/grafico_etapas.svg)

| Etapa | Tempo médio | % do total |
|-------|------------:|-----------:|
| 1 — Leitura + Tokenização | 0,572 s | ~68% |
| 2 — Frequências / janelas | 0,049 s | ~6% |
| 3 — Índice invertido | 0,211 s | ~25% |
| 4 — Similaridade (Jaccard) | 0,006 s | ~1% |
| **Total** | **~0,844 s** | 100% |

**Discussão.** O custo é claramente dominado pela **Etapa 1** (I/O + tokenização):
ela toca *todos* os 6,3 milhões de tokens e constrói o dicionário. A Etapa 4, que
seria $O(n^2)$ na abordagem ingênua, custa **~6 ms** — graças ao índice invertido
e à poda por tamanho, que reduzem o espaço de busca a poucas dezenas de candidatos
em vez de 1,24 milhão. Isso confirma a tese do trabalho: **a escolha das estruturas
de dados é o que torna o problema tratável**.

### Impacto do multithreading

Como a Etapa 1 é a dominante, ela foi paralelizada. Medindo a mesma etapa variando
o número de núcleos disponíveis (via `taskset`):

![Escalabilidade da Etapa 1](docs/grafico_threads.svg)

| Núcleos | Etapa 1 | Aceleração |
|--------:|--------:|-----------:|
| 1 | 1,49 s | 1,0× |
| 4 | 0,78 s | 1,9× |
| 12 | 0,58 s | **2,6×** |

**Discussão.** O ganho é real, porém **sublinear**: a leitura via `mmap` envolve
*page faults* tratados pelo kernel e a tokenização é limitada por **largura de
banda de memória**, não só por CPU. Ainda assim, paralelizar a etapa certa derruba
o tempo total de ~1,7 s (1 núcleo) para ~0,84 s (12 núcleos). As demais etapas não
foram paralelizadas de propósito: já custam milissegundos, e adicionar threads ali
traria risco e consumo de memória sem retorno prático.

> Para reproduzir os gráficos: `python3 docs/gerar_graficos.py` (apenas biblioteca
> padrão do Python). Os tempos são impressos ao final de cada execução do programa.

## 💬 Análises e Conclusões

- O **maior salto de desempenho** veio de trocar `std::string` por **IDs inteiros**
  e `std::unordered_map` por **vetores indexados/hash customizada** — menos
  alocações, melhor cache e comparações mais baratas.
- A **eficiência da similaridade** não veio de "força bruta paralela", e sim de
  **algoritmo**: índice invertido + poda por tamanho + Jaccard sem alocação.
- A corretude foi validada: o `results/top100_frequentes.txt` é idêntico à versão anterior
  e o `results/top100_emergentes.txt` mantém os mesmos valores (variando apenas a ordem de
  empates, já que `partial_sort` não é estável).

## ⏱️ Análise Assintótica

Sejam: $n$ = nº de manchetes, $T$ = nº total de tokens, $V$ = nº de palavras
únicas, $P$ = nº de threads, $K$ = tamanho do Top-K.

| Etapa | Tempo | Espaço |
|-------|-------|--------|
| Leitura + tokenização | $O(T / P)$ (merge $O(T + V)$) | $O(T + V)$ |
| Frequências + emergentes | $O(T + V \log 100)$ | $O(V)$ |
| Construção do índice invertido | $O(T)$ | $O(T)$ |
| Similaridade (1 alvo) | $O(C \log K)$, $C$ = candidatos | $O(n)$ |
| **Total** | $\approx O(T)$ | $O(T + V)$ |

O `Dicionario` (open addressing) oferece inserção/busca **$O(1)$ amortizado**, e a
ordenação parcial evita o custo $O(V \log V)$ de ordenar o dicionário inteiro.

## ⚙️ Instalação e Configuração

**Pré-requisitos:** compilador C++ com C++17 (g++ recomendado), `make` e ambiente
Linux (o `mmap`/`pthread` são POSIX).

```bash
# 1. Clonar o repositório
git clone <url-do-repositorio>
cd Monitoramento-de-Tendencias-em-Manchetes-de-Noticias

# 2. Garantir a base em data/input.csv (formato: YYYYMMDD,texto)

# 3. Compilar (use 'make clean' antes para recompilar do zero)
make

# 4. Executar (usa data/input.csv por padrão)
make run
# ou informando outro arquivo:
./monitor caminho/para/arquivo.csv
```

**Saídas geradas:**
- `results/top100_frequentes.txt` — `Rank;Palavra;Frequencia_Global`
- `results/top100_emergentes.txt` — `Rank;Palavra;Taxa_Crescimento;Frequencia_Global`
- Top-10 similares + *key-words* + resumo de tempos no terminal.

## 💻 Ambiente de teste

- **Processador:** 12th Gen Intel® Core™ i7-1255U (12 *threads* lógicas)
- **Memória RAM:** 40 GB
- **Sistema Operacional:** Debian GNU/Linux 13
- **Compilador:** GCC (g++), C++17

## ⚙️ Recursos Utilizados

`C++17` · `mmap` / `pthread` (POSIX) · `Make` · `Visual Studio Code` ·
`Python 3` (apenas para gerar os gráficos do relatório)

## 👥 Equipe

Trabalho desenvolvido para a disciplina de AEDS I (CEFET-MG, Campus Divinópolis).

<div align="center" style="display: flex; justify-content: space-around; flex-wrap: wrap; gap: 30px;">
  <div align="center">
    <a href="https://github.com/KairoHenrique">
      <img src="https://github.com/KairoHenrique.png" width="100" height="100" style="border-radius: 50%;">
    </a>
    <br>
    <a href="https://github.com/KairoHenrique"><b>Kairo Henrique<br>Ferreira Martins</b></a>
    <br>
    <a href="https://github.com/KairoHenrique">github.com/KairoHenrique</a>
  </div>
  <div align="center">
    <a href="https://github.com/1g0rX">
      <img src="https://github.com/1g0rX.png" width="100" height="100" style="border-radius: 50%;">
    </a>
    <br>
    <a href="https://github.com/1g0rX"><b>Igor Moreira Lopes</b></a>
    <br>
    <a href="https://github.com/1g0rX">github.com/1g0rX</a>
  </div>
  <div align="center">
    <a href="https://github.com/HeitorHenriqueZ">
      <img src="https://github.com/HeitorHenriqueZ.png" width="100" height="100" style="border-radius: 50%;">
    </a>
    <br>
    <a href="https://github.com/HeitorHenriqueZ"><b>Heitor Henrique Zonho</b></a>
    <br>
    <a href="https://github.com/HeitorHenriqueZ">github.com/HeitorHenriqueZ</a>
  </div>
</div>

