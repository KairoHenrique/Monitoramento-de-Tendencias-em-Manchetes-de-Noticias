#include "LeitorDados.hpp"
#include "ProcessadorTexto.hpp"

#include <algorithm>
#include <fcntl.h>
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
                Manchete manchete;
                manchete.id = static_cast<int>(indiceLocal);
                manchete.tokens.assign(tokens.begin(), tokens.end());
                saida.manchetes.push_back(std::move(manchete));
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
    for (const auto& parte : partes) {
        totalManchetes += parte.manchetes.size();
    }
    resultado.manchetes.reserve(totalManchetes);

    std::uint32_t offsetLinhas = 0;
    for (auto& parte : partes) {
        std::vector<WordId> remap(parte.dicionario.tamanho());
        for (WordId idLocal = 0; idLocal < static_cast<WordId>(parte.dicionario.tamanho());
             ++idLocal) {
            remap[idLocal] = resultado.dicionario.obterOuInserir(
                parte.dicionario.palavra(idLocal));
        }

        for (auto& manchete : parte.manchetes) {
            for (WordId& token : manchete.tokens) {
                token = remap[token];
            }
            manchete.id += static_cast<int>(offsetLinhas);
            resultado.manchetes.push_back(std::move(manchete));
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

    const unsigned numThreads = std::max(1u, std::thread::hardware_concurrency());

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
