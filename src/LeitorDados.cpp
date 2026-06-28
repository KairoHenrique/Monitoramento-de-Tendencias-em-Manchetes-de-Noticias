#include "LeitorDados.hpp"
#include "ProcessadorTexto.hpp"

#include <algorithm>
#include <cstdlib>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <string_view>
#include <sys/mman.h>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>

namespace {

// Encontra o byte seguinte ao proximo '\n' a partir de 'pos' (ou 'fim').
// Usado para alinhar os limites de cada bloco ao inicio de uma linha.
std::size_t avancarParaProximaLinha(const char* dados, std::size_t pos, std::size_t fim) {
    while (pos < fim && dados[pos] != '\n') {
        ++pos;
    }
    if (pos < fim) {
        ++pos;
    }
    return pos;
}

} // namespace

// ==========================================
// Processa um bloco contiguo [inicio, fim) do arquivo mapeado.
// Cada thread mantem dicionario e manchetes LOCAIS (sem sincronizacao).
// Os IDs das manchetes sao locais ao bloco e ajustados na fase de merge.
// ==========================================
void LeitorDados::processarBloco(const char* dados, std::size_t inicio,
                                 std::size_t fim, ParteLocal& saida) {
    std::vector<WordId> tokens;
    tokens.reserve(16);

    std::size_t i = inicio;
    while (i < fim) {
        std::size_t fimLinha = i;
        while (fimLinha < fim && dados[fimLinha] != '\n') {
            ++fimLinha;
        }

        std::string_view linha(dados + i, fimLinha - i);
        if (!linha.empty() && linha.back() == '\r') {
            linha.remove_suffix(1); // tolera arquivos com terminacao CRLF
        }

        const std::uint32_t indiceLocal = saida.linhas;
        ++saida.linhas;

        const std::string_view texto = ProcessadorTexto::extrairManchete(linha);
        if (!texto.empty()) {
            tokens.clear();
            ProcessadorTexto::processar(texto, saida.dicionario, tokens);
            if (!tokens.empty()) {
                saida.corpus.adicionar(static_cast<int>(indiceLocal), tokens, i);
            }
        }

        i = fimLinha + 1;
    }
}

// ==========================================
// Une os resultados parciais num dicionario e vetor de manchetes globais.
// Para cada bloco, constroi um remapeamento (ID local -> ID global) e
// ajusta os IDs das manchetes pelo offset de linhas dos blocos anteriores.
// ==========================================
LeitorDados::Resultado LeitorDados::mesclar(std::vector<ParteLocal>& partes) {
    Resultado resultado;

    std::size_t totalManchetes = 0;
    std::size_t totalTokens = 0;
    std::size_t somaPalavrasLocais = 0;
    for (const auto& parte : partes) {
        totalManchetes += parte.corpus.size();
        totalTokens += parte.corpus.totalTokens();
        somaPalavrasLocais += parte.dicionario.tamanho();
    }
    resultado.corpus.reservar(totalManchetes, totalTokens);

    // Pre-aloca o dicionario global pela soma das palavras locais (limite
    // superior do total de unicas). Evita varios redimensionamentos da hash
    // table durante o merge (otimizacao #3).
    resultado.dicionario.reservar(somaPalavrasLocais);

    std::uint32_t offsetLinhas = 0;
    for (auto& parte : partes) {
        const std::size_t numLocais = parte.dicionario.tamanho();
        std::vector<WordId> remap(numLocais);
        for (WordId idLocal = 0; idLocal < static_cast<WordId>(numLocais); ++idLocal) {
            // Reaproveita o hash FNV-1a ja calculado no dicionario local,
            // em vez de recomputa-lo para cada palavra (otimizacao #3).
            remap[idLocal] = resultado.dicionario.obterOuInserir(
                parte.dicionario.palavra(idLocal),
                parte.dicionario.hashDe(idLocal));
        }

        for (std::size_t i = 0; i < parte.corpus.size(); ++i) {
            const Manchete& manchete = parte.corpus[i];
            resultado.corpus.adicionarRemapeado(
                manchete.id + static_cast<int>(offsetLinhas),
                parte.corpus.tokens(i),
                remap.data(),
                manchete.offsetArquivo);
        }

        offsetLinhas += parte.linhas;
    }

    return resultado;
}

// ==========================================
// Leitura principal: mmap do arquivo + divisao em blocos por thread.
// ==========================================
LeitorDados::Resultado LeitorDados::lerManchetes(const std::string& caminhoArquivo) {
    const int fd = ::open(caminhoArquivo.c_str(), O_RDONLY);
    if (fd < 0) {
        std::cerr << "Erro ao abrir o arquivo: " << caminhoArquivo << std::endl;
        return {};
    }

    struct stat info {};
    if (::fstat(fd, &info) != 0 || info.st_size <= 0) {
        ::close(fd);
        return {};
    }
    const std::size_t tamanho = static_cast<std::size_t>(info.st_size);

    void* mapeado = ::mmap(nullptr, tamanho, PROT_READ, MAP_PRIVATE, fd, 0);
    if (mapeado == MAP_FAILED) {
        std::cerr << "Erro ao mapear o arquivo na memoria." << std::endl;
        ::close(fd);
        return {};
    }
    const char* dados = static_cast<const char*>(mapeado);
    ::madvise(mapeado, tamanho, MADV_SEQUENTIAL);

    // Detecta e pula o cabecalho ("publish_date,headline_text").
    std::size_t inicioDados = 0;
    {
        std::size_t fimPrimeira = 0;
        while (fimPrimeira < tamanho && dados[fimPrimeira] != '\n') {
            ++fimPrimeira;
        }
        std::string_view primeira(dados, fimPrimeira);
        if (primeira.find("publish_date") != std::string_view::npos) {
            inicioDados = (fimPrimeira < tamanho) ? fimPrimeira + 1 : tamanho;
        }
    }

    const unsigned numThreads = []() {
        if (const char* env = std::getenv("MONITOR_THREADS")) {
            const unsigned pedido = static_cast<unsigned>(std::strtoul(env, nullptr, 10));
            if (pedido > 0) {
                return pedido;
            }
        }
        return std::max(1u, std::thread::hardware_concurrency());
    }();

    // Limites de cada bloco, alinhados ao inicio de linha.
    std::vector<std::size_t> limites(numThreads + 1);
    limites[0] = inicioDados;
    for (unsigned t = 1; t < numThreads; ++t) {
        const std::size_t aproximado =
            inicioDados + (tamanho - inicioDados) * t / numThreads;
        limites[t] = std::min(avancarParaProximaLinha(dados, aproximado, tamanho), tamanho);
    }
    limites[numThreads] = tamanho;

    std::vector<ParteLocal> partes(numThreads);
    std::vector<std::thread> threads;
    threads.reserve(numThreads);
    for (unsigned t = 0; t < numThreads; ++t) {
        threads.emplace_back(processarBloco, dados, limites[t], limites[t + 1],
                             std::ref(partes[t]));
    }
    for (auto& thread : threads) {
        thread.join();
    }

    Resultado resultado = mesclar(partes);

    ::munmap(mapeado, tamanho);
    ::close(fd);

    return resultado;
}

std::string LeitorDados::lerMancheteOriginal(const std::string& caminhoArquivo,
                                             const std::uint64_t offsetArquivo) {
    std::ifstream arquivo(caminhoArquivo);
    if (!arquivo.is_open()) {
        return {};
    }

    arquivo.seekg(static_cast<std::streamoff>(offsetArquivo));
    std::string linha;
    if (!std::getline(arquivo, linha)) {
        return {};
    }
    if (!linha.empty() && linha.back() == '\r') {
        linha.pop_back();
    }

    const std::string_view texto = ProcessadorTexto::extrairManchete(linha);
    return std::string(texto);
}
