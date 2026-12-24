<p align="center"><a href="README.md">🇧🇷 Português</a> · <a href="README.en.md">🇺🇸 English</a> · <b>🇪🇸 Español</b></p>

# 📰 Monitoreo de Tendencias en Titulares de Noticias 📰

<p align="center">
  <img src="https://img.shields.io/badge/estado-completado-brightgreen?style=flat-square" alt="estado completado">
  <img src="https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=c%2B%2B&logoColor=white" alt="C++17">
  <img src="https://img.shields.io/badge/platform-Linux-FCC624?style=flat-square&logo=linux&logoColor=black" alt="Linux">
  <img src="https://img.shields.io/badge/build-Make-427819?style=flat-square" alt="Make">
  <img src="https://img.shields.io/badge/AEDS%20I-CEFET--MG-8B0000?style=flat-square" alt="AEDS I CEFET-MG">
  <a href="https://github.com/KairoHenrique/Monitoramento-de-Tendencias-em-Manchetes-de-Noticias">
    <img src="https://img.shields.io/badge/repositorio-GitHub-181717?style=flat-square&logo=github&logoColor=white" alt="GitHub">
  </a>
</p>

## 📃 Introducción

Cada día, los medios de comunicación publican miles de titulares, y en ese flujo
continuo de texto se ocultan las **tendencias del discurso público**: qué temas
dominan, qué términos están ganando tracción a lo largo de los años y qué
titulares hablan esencialmente de lo mismo. Analizar este volumen "por fuerza
bruta" es inviable: comparar todos los titulares entre sí costaría $O(n^2)$.

Este proyecto aborda el problema con **estructuras de datos eficientes**: un
diccionario personalizado para el conteo de términos, ordenamiento parcial para
los rankings y un índice invertido para la búsqueda dirigida de similitud. Como
resultado, procesa **1,24 millones de titulares en aproximadamente 0,59 segundos**
(mediana de 100 ejecuciones en el entorno de prueba descrito abajo).

## 📑 Descripción del proyecto

El sistema lee la base [*A Million News Headlines*](https://www.kaggle.com/datasets/therohk/million-headlines)
(`data/*.csv`, formato `YYYYMMDD,texto`) y responde a tres preguntas:

1. **¿Cuáles son las palabras más frecuentes?** (Top-100 global)
2. **¿Qué términos son emergentes?** — palabras que más crecieron entre la
   primera y la última ventana temporal, según la tasa
   $C(p) = \dfrac{F_{J5}(p) - F_{J1}(p)}{F_{J1}(p) + 1}$ (Top-100).
3. **Dado un titular objetivo (texto de consulta), ¿cuáles son los 10 más
   similares** (mayor Índice de Jaccard entre los candidatos) y qué palabras
   emergentes aparecen en ese contexto (*key-words*)?

Trabajo propuesto por el profesor **Michel Pires Silva**, de la asignatura
*Algoritmos y Estructuras de Datos I* (*Algoritmos e Estruturas de Dados I*), del
Centro Federal de Educación Tecnológica de Minas Gerais (CEFET-MG), Campus V —
Divinópolis.

### 📌 1. Preprocesamiento de cada titular

Para que "Apple", "apple!" y "apple" cuenten como el mismo término, cada línea
pasa por:

1. **Normalización de mayúsculas/minúsculas:** todo a minúsculas.
2. **Limpieza de ruido:** mantiene únicamente caracteres `a–z`; puntuación,
   dígitos y símbolos se descartan (mediante una tabla de *lookup*
   precomputada de 256 entradas).
3. **Tokenización:** segmentación por espacios.
4. **Restricción de longitud:** descarta tokens con **≤ 3 caracteres**.

> Ejemplo: `"The 2023 Olympics are AMAZING!"` → `[olympics, amazing]`

El preprocesador **no elimina titulares repetidos** del corpus: el mismo titular
puede aparecer en fechas distintas en el dataset (cada línea tiene un ID único y
cuenta para frecuencia/emergentes). En la Etapa 4, el Top-10 deduplica
internamente por **texto tokenizado**; en la **salida** (`output.dat`), cada
similar se relee del CSV original mediante `offsetArquivo` (seek), preservando
palabras cortas y puntuación.

### 📌 2. Estructuras de datos obligatorias (y cómo se implementaron)

| Requisito | Implementación en este proyecto |
|-----------|---------------------------------|
| **Diccionarios** | `Dicionario`: tabla hash personalizada (*open addressing* + FNV-1a). |
| **Ordenamiento parcial** | `std::partial_sort` (Top-100) y min-heap `priority_queue` (Top-10). |
| **Vector de Objetos** | `CorpusManchetes`: vector de `Manchete` + buffer **flat** de tokens (IDs enteros) en una sola área contigua (*Structure of Arrays*). |

## 📁 Estructura General del Proyecto

Cada carpeta tiene **un rol claro**: código en `src/`/`include/`, salida del
programa en `results/`, documentación en `docs/` y herramientas auxiliares en
`tools/`.

```
Monitoramento-de-Tendencias-em-Manchetes-de-Noticias/
├── Makefile                      # Compilación (flags de rendimiento)
├── README.md                     # README original (versionado en Git)
├── include/                      # Archivos de cabecera (.hpp)
├── src/                          # Implementaciones (.cpp) + main.cpp
├── data/                         # Corpus (.csv) + consultas (.dat)
│   ├── input.csv                 # no versionado — descargar de Kaggle
│   └── input.dat                 # 10 consultas de ejemplo (versionado)
├── results/                      # Salida del ejecutable monitor (*.dat)
│   ├── top100_frequentes.dat
│   ├── top100_emergentes.dat
│   └── output.dat
├── docs/                         # Documentación académica
│   ├── relatorio.tex             # Informe en LaTeX (fuente)
│   ├── relatorio.pdf             # PDF generado (mantener junto al .tex)
│   ├── graficos/                 # Figuras SVG/PDF (generadas por tools/)
│   └── especificacao/            # Enunciado del trabajo (pratica.txt)
└── tools/                        # Scripts auxiliares (no forman parte del binario)
    ├── benchmark.py              # Mediana de tiempos por etapa
    ├── preparar_benchmark.sh     # Compila y prepara el entorno de medición
    ├── gerar_graficos.py         # Genera docs/graficos/grafico_etapas.* a partir del JSON
    ├── gerar_consultas.py        # Genera consultas de prueba en data/consultas/
    └── benchmark/                # JSON y logs de benchmark (generados localmente)
```

> **Informe en PDF:** compila con `cd docs && pdflatex relatorio.tex` (dos veces
> para actualizar el índice). Mantén solo `relatorio.tex` y `relatorio.pdf` en el
> repositorio; los archivos auxiliares (`.aux`, `.log`, `.out`, `.toc`) se
> generan localmente y Git los ignora.

## 👨‍💻 Implementación

El flujo de ejecución es una **pipeline de 4 etapas**, cada una encapsulada en
una clase con responsabilidad única:

```mermaid
flowchart TD
    A["data/*.csv<br/>(1,24M líneas)"] --> B["Etapa 1 — LeitorDados<br/>mmap + N hilos<br/>tokeniza + guarda offsetArquivo (seek)<br/>munmap — texto en bruto descartado"]
    B --> C["CorpusManchetes (SoA)<br/>tokens WordId + offset por línea<br/>+ Diccionario global"]
    C --> D["Etapa 2 — AnalisadorFrequencia<br/>Top-100 frecuentes y emergentes"]
    C --> E["Etapa 3 — AnalisadorSimilaridade<br/>índice invertido (token → titulares)"]
    I["data/*.dat<br/>(consultas)"] --> F
    A --> F
    D --> F["Etapa 4 — Similitud<br/>Jaccard por tokens + Top-10 + key-words"]
    E --> F
    F --> H["results/output.dat<br/>seek en CSV → título original<br/>(ej.: 1 in 12 qld drivers...)"]
    D --> G["results/top100_*.dat"]
```

**Qué hace cada etapa, en detalle:**

1. **Lectura y preprocesamiento** — el archivo se mapea con `mmap` y se divide en
   bloques por hilo. Cada hilo normaliza, tokeniza y convierte cada palabra en un
   `WordId` (entero); el **hash FNV-1a se calcula durante la tokenización**. Para
   cada línea válida se registra `offsetArquivo` (posición de *seek* en el CSV).
   Tras la fusión (*merge*), `munmap` descarta el texto en bruto de la RAM: solo
   quedan tokens + offsets.
2. **Frecuencias y emergentes** — una única pasada cuenta la frecuencia global y
   en las ventanas temporales (vectores indexados por ID), calcula $C(p)$ y
   extrae los Top-100 mediante `partial_sort`.
3. **Índice invertido** — mapea cada token (ID) hacia las posiciones de los
   titulares que lo contienen, permitiendo encontrar candidatos sin recorrer toda
   la base.
4. **Similitud** — lee consultas en `data/*.dat`, tokeniza con el mismo
   pipeline, busca candidatos mediante el índice invertido, calcula Jaccard con
   un vector de intersección y *stamp array*, mantiene el Top-10 en un
   *min-heap* (`LIMIAR_SIMILARIDADE = 0.0`) y deduplica por texto.
   Al escribir `output.dat`, **`LeitorDados::lerMancheteOriginal`** realiza un
   *seek* en el CSV e imprime el **título original** de cada similar (la
   consulta sigue siendo el texto del `.dat`).

## 🧪 Experimentos y Resultados

Para comprender **qué hace realmente el algoritmo** en términos de costo,
instrumentamos cada etapa con `std::chrono` sobre la base completa
(**1.243.846** titulares válidos, **98.226** palabras únicas, **6.300.075**
tokens, promedio **5,065** tokens/titular).

**Ejecución de referencia** (`tools/benchmark.py --runs 100 --warmup 3`,
Intel Core i7-1255U, 12 hilos, 38 GB RAM, Debian GNU/Linux, *page cache*
caliente):

| Etapa | Tiempo (CPU) | % del total |
|-------|-------------:|------------:|
| 1 — Lectura + Tokenización | 0,260 s | ~44% |
| 2 — Frecuencias / ventanas | 0,037 s | ~6% |
| 3 — Índice invertido | 0,118 s | ~20% |
| 4 — Similitud (10 consultas) | 0,178 s | ~30% |
| **Total** | **0,593 s** | 100% |

Rango observado (100 ejecuciones): total entre **0,572 s** y **0,666 s**
(desviación estándar ≈ 0,022 s).

Para comparaciones estables entre versiones, usa la **mediana de N ejecuciones**
(`python3 tools/benchmark.py --runs 100`). Los gráficos SVG se generan
localmente a partir del JSON — consulta [Benchmark reproducible](#-benchmark).

### Dónde se invierte el tiempo

![Tiempo por etapa — mediana de 100 ejecuciones](docs/graficos/grafico_etapas.svg)

| Etapa | Mediana (CPU) | Observación |
|-------|--------------:|-------------|
| 1 — Lectura + Tokenización | 0,260 s | dominante (~44% del total) |
| 2 — Frecuencias / ventanas | 0,037 s | ~6% |
| 3 — Índice invertido | 0,118 s | ~20% |
| 4 — Similitud (Jaccard) | 0,178 s (10 consultas) | ~30% |
| **Total** | **0,593 s** | 100% |

**Discusión.** El costo sigue dominado por la **Etapa 1** (E/S + tokenización).
La Etapa 4 incluye *seek* en el CSV para cada similar impreso (~10 lecturas por
consulta), un costo despreciable frente al índice invertido. Paralelizar las
Etapas 2 y 3 **se probó y descartó** (contención de memoria; sin ganancia neta).

> ⚠️ Las ejecuciones aisladas varían debido al *page cache* y a procesos en
> segundo plano; por eso reportamos la **mediana de 100 ejecuciones**, no una
> ejecución suelta.

### Impacto del multihilo

La Etapa 1 utiliza `std::thread::hardware_concurrency()` hilos (12 en el entorno
de referencia). Durante el desarrollo, medimos cómo varía el tiempo de
lectura/tokenización con 1, 4, 8 y 12 hilos — **resultados de referencia** abajo
(no reproducibles con el repositorio actual, que fija el paralelismo según el
hardware):

![Escalabilidad de la Etapa 1](docs/graficos/grafico_threads.svg)

| Hilos | Etapa 1 (mediana) | Aceleración |
|------:|------------------:|------------:|
| 1 | 0,712 s | 1,0× |
| 4 | 0,392 s | 1,8× |
| 8 | 0,298 s | 2,4× |
| 12 | 0,281 s | **2,5×** |

**Discusión.** La ganancia es real, aunque **sublineal**: la lectura mediante
`mmap` implica *page faults* gestionados por el kernel y la tokenización está
limitada por el **ancho de banda de memoria**, no solo por la CPU. En la
ejecución normal del programa, la Etapa 1 usa todos los hilos lógicos
disponibles (~0,26 s en esta máquina). Las Etapas 2–4 permanecen **secuenciales**
a propósito; paralelizar 2+3 se probó sin ganancia (contención de memoria).

## 📊 Benchmark

Para medir los tiempos de forma fiable (con la mínima interferencia posible),
cierra otros programas pesados, compila en modo release y ejecuta **100
corridas** con calentamiento:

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

El comando anterior:

- ejecuta 3 *warmups* (descartados) + 100 mediciones válidas;
- guarda el log completo en `tools/benchmark/benchmark_100.log`;
- guarda las estadísticas (mín/media/mediana/máx/desviación) en JSON.

Después de ejecutarlo, genera el gráfico de tiempos por etapa:

```bash
python3 tools/gerar_graficos.py \
  --json tools/benchmark/benchmark_100.json
# salida: docs/graficos/grafico_etapas.svg (+ PDF para docs/relatorio.tex)
```

El gráfico de escalabilidad multihilo (`docs/graficos/grafico_threads.svg`) está
versionado como **referencia** del análisis de desarrollo; no existe un script en
el repositorio para reproducirlo.

**Consejo:** con `data/input.csv` presente, el benchmark utiliza el corpus
completo (~1,24M titulares). Sin el CSV, el comando falla — descarga antes el
dataset de Kaggle.

## 💬 Análisis y Conclusiones

- El **mayor salto de rendimiento** provino de reemplazar `std::string` por
  **IDs enteros** y `std::unordered_map` por **vectores indexados/hash
  personalizado**: menos asignaciones, mejor caché y comparaciones más baratas.
- Almacenar los tokens en un **buffer flat contiguo** (`CorpusManchetes`,
  *Structure of Arrays*) en lugar de un `vector` por titular eliminó ~1,2
  millones de asignaciones y mejoró la localidad de caché (~14% en total).
- Calcular el **hash FNV durante la tokenización** y optimizar la fusión
  (*merge*) de los diccionarios (reserva + reutilización de hash) redujeron aún
  más la Etapa 1.
- La **eficiencia de la similitud** no provino de la "fuerza bruta paralela",
  sino del **algoritmo**: índice invertido + Jaccard + deduplicación por texto,
  sin asignaciones por candidato.
- La corrección fue validada: los rankings `.dat` mantienen los mismos valores de
  la versión anterior (variando solo el orden en empates, ya que `partial_sort`
  no es estable).
- El Top-10 de similares **nunca repite el mismo texto** en la salida:
  deduplicación en `buscarSimilares` + barrera en `salvarOutputDat`.
- **`offsetArquivo` + seek:** la similitud usa solo tokens; los títulos en
  `output.dat` provienen del CSV original (palabras ≤3 letras y puntuación se
  preservan al mostrarse).
- La Etapa 4 sigue la especificación del PDF: consultas por **texto**, no por ID
  numérico — el programa tokeniza la consulta y busca similares directamente en
  el corpus.

## ⏱️ Análisis Asintótico

Sean: $n$ = n.º de titulares, $T$ = n.º total de tokens, $V$ = n.º de palabras
únicas, $P$ = n.º de hilos, $K$ = tamaño del Top-K.

| Etapa | Tiempo | Espacio |
|-------|--------|---------|
| Lectura + tokenización | $O(T / P)$ (merge $O(T + V)$) | $O(T + V)$ |
| Frecuencias + emergentes | $O(T + V \log 100)$ | $O(V)$ |
| Construcción del índice invertido | $O(T)$ | $O(T)$ |
| Similitud (1 consulta) | $O(C \log K)$, $C$ = candidatos | $O(n)$ |
| Similitud (N consultas) | $O(N \cdot C \log K)$ | $O(n)$ |
| **Total** | $\approx O(T)$ | $O(T + V)$ |

`Dicionario` (open addressing) ofrece inserción/búsqueda **$O(1)$ amortizado**,
y el ordenamiento parcial evita el costo $O(V \log V)$ de ordenar el diccionario
completo.

## ⚙️ Instalación y Configuración

**Requisitos previos:** compilador de C++ con C++17 (se recomienda g++), `make`
y entorno Linux (`mmap`/`pthread` son POSIX).

```bash
# 1. Clonar el repositorio
git clone https://github.com/KairoHenrique/Monitoramento-de-Tendencias-em-Manchetes-de-Noticias.git
cd Monitoramento-de-Tendencias-em-Manchetes-de-Noticias

# 2. Descargar el corpus (no está en Git — ~60 MB)
#    https://www.kaggle.com/datasets/therohk/million-headlines
#    Guardar como data/input.csv (o cualquier nombre .csv en data/)

# 3. Consultas: el repositorio incluye data/input.dat (10 titulares de prueba).
#    El programa detecta automáticamente el .csv y el .dat en data/.
#    Para generar otras consultas:
#    python3 tools/gerar_consultas.py   # requiere input.csv + results/top100_emergentes.dat

# 4. Compilar
make clean && make

# 5. Ejecutar
make run
# o, con rutas explícitas:
./monitor data/input.csv data/input.dat results/output.dat
```

El programa usa por defecto el **primer `.csv` y el primer `.dat`** encontrados
en `data/` (nombres libres). Los argumentos de línea de comandos sobrescriben
esta detección.

El repositorio incluye **`results/`** con salidas de ejemplo (`top100_*.dat` y
`output.dat`) para validar sin ejecutar el corpus completo.

### Prueba rápida (lista de verificación)

| Paso | Comando / archivo | Resultado esperado |
|------|-------------------|--------------------|
| Compilar | `make` | genera `./monitor` |
| Ejecutar | `make run` | ~0,59 s total (mediana), sin errores |
| Rankings | `results/top100_frequentes.dat` | 100 líneas `Rank;Palavra;Freq` (versionado) |
| Emergentes | `results/top100_emergentes.dat` | 100 líneas con tasa $C(p)$ (versionado) |
| Similitud | `results/output.dat` | 10 bloques (consulta + similares + key-words, versionado) |

Ejemplo de bloque en `results/output.dat` (títulos **originales** releídos del
CSV):

```
1 in 12 qld drivers test positive to drugs
80.00%;hundreds of qld drivers test positive for drugs
50.00%;two truck drivers test positive in queensland
--- KEY-WORDS ---
drugs
============
```

**Entrada de consultas (`data/*.dat`):** cada línea es el **texto del titular
objetivo** (según la especificación del PDF). Las líneas en blanco y separadores
compuestos solo por `=` y espacios son ignorados. La consulta pasa por el mismo
preprocesamiento que el corpus (minúsculas, solo `a–z`, tokens con > 3
caracteres).

Para generar 10 consultas **alternativas** (escenarios con/sin similares y
key-words):

```bash
make run   # genera top100_emergentes.dat en la 1.ª ejecución
python3 tools/gerar_consultas.py
cp data/consultas/nomes.dat data/input.dat
make run
```

**Salidas** (en `results/`, regeneradas en cada ejecución; ejemplos versionados
en Git):
- `results/top100_frequentes.dat` — `Rank;Palavra;Frequencia_Global`
- `results/top100_emergentes.dat` — `Rank;Palavra;Taxa_Crescimento;Frequencia_Global`
- `results/output.dat` — bloques por consulta con el formato:

```
<texto del titular objetivo (consulta)>
<porcentaje>%;<texto similar>
--- KEY-WORDS ---
<palabra emergente>
============
```

Cada bloque incluye hasta 10 similares con **textos distintos** (sin duplicados),
ordenados por Jaccard descendente. Si no hay candidatos, aparece
`Nenhuma manchete similar encontrada.`. En la terminal se imprime un resumen de
tiempos por etapa.

## 💻 Entorno de prueba

- **Procesador:** 12th Gen Intel® Core™ i7-1255U (12 *hilos* lógicos)
- **Memoria RAM:** 38 GB
- **Sistema Operativo:** Debian GNU/Linux (trixie/sid)
- **Compilador:** GCC (g++), C++17
- **Benchmark:** mediana de **100 ejecuciones** + 3 *warmups* (`tools/benchmark/benchmark_100.json`, jun/2026)

## ⚙️ Recursos Utilizados

`C++17` · `mmap` / `pthread` (POSIX) · `Make` · `Visual Studio Code` ·
`Python 3` (benchmark, gráficos y generación de consultas en `tools/`)

## 👥 Equipo

Trabajo desarrollado para la asignatura AEDS I (CEFET-MG, Campus Divinópolis).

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
