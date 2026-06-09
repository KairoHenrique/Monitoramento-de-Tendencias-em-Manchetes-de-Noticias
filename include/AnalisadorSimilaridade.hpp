#ifndef ANALISADOR_SIMILARIDADE_HPP
#define ANALISADOR_SIMILARIDADE_HPP

#include "AnalisadorFrequencia.hpp"
#include "Dicionario.hpp"
#include "Manchete.hpp"
#include <cstdint>
#include <vector>

class AnalisadorSimilaridade {
public:
    AnalisadorSimilaridade(const CorpusManchetes& corpus, const Dicionario& dicionario);

    void analisar(const CorpusManchetes& corpus,
                  const std::vector<AnalisadorFrequencia::PalavraRanking>& palavrasEmergentes,
                  int indiceAlvo);

private:
    void construirIndice(const CorpusManchetes& corpus);

    void imprimirSimilares(const CorpusManchetes& corpus,
                           const std::vector<std::pair<double, int>>& similares);

    void imprimirKeyWords(
        const CorpusManchetes& corpus,
        const std::vector<AnalisadorFrequencia::PalavraRanking>& palavrasEmergentes,
        const std::vector<std::pair<double, int>>& similares);

    const Dicionario& dicionario_;

    std::vector<std::vector<int>> indiceInvertido_;
    std::vector<int> tamanhoUnico_;
    std::vector<std::uint32_t> stamps_;
    std::uint32_t stampAtual_ = 0;
};

#endif // ANALISADOR_SIMILARIDADE_HPP
