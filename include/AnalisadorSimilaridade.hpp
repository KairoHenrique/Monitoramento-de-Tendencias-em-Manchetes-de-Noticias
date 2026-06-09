#ifndef ANALISADOR_SIMILARIDADE_HPP
#define ANALISADOR_SIMILARIDADE_HPP

#include "AnalisadorFrequencia.hpp"
#include "Dicionario.hpp"
#include "Manchete.hpp"
#include <cstdint>
#include <vector>

class AnalisadorSimilaridade {
public:
    AnalisadorSimilaridade(const std::vector<Manchete>& manchetes,
                           const Dicionario& dicionario);

    // Dada a posicao de uma manchete alvo, encontra as 10 mais similares
    // (Jaccard >= 70%) usando indice invertido, poda por tamanho e min-heap.
    void analisar(const std::vector<Manchete>& manchetes,
                  const std::vector<AnalisadorFrequencia::PalavraRanking>& palavrasEmergentes,
                  int indiceAlvo);

private:
    void construirIndice(const std::vector<Manchete>& manchetes);

    void imprimirSimilares(const std::vector<Manchete>& manchetes,
                           const std::vector<std::pair<double, int>>& similares);

    void imprimirKeyWords(
        const std::vector<Manchete>& manchetes,
        const std::vector<AnalisadorFrequencia::PalavraRanking>& palavrasEmergentes,
        const std::vector<std::pair<double, int>>& similares);

    const Dicionario& dicionario_;

    // Indice invertido por WordId: token -> posicoes das manchetes que o contem.
    std::vector<std::vector<int>> indiceInvertido_;

    // Quantidade de tokens UNICOS por manchete (para poda por tamanho).
    std::vector<int> tamanhoUnico_;

    // Array de "stamps" reutilizado para interseccao sem alocar conjuntos.
    std::vector<std::uint32_t> stamps_;
    std::uint32_t stampAtual_ = 0;
};

#endif // ANALISADOR_SIMILARIDADE_HPP
