#ifndef ANALISADOR_SIMILARIDADE_HPP
#define ANALISADOR_SIMILARIDADE_HPP

#include "Manchete.hpp"
#include "AnalisadorFrequencia.hpp"
#include <string>
#include <vector>
#include <unordered_map>

class AnalisadorSimilaridade {
private:
    // Índice invertido: cada token mapeia para as posições das manchetes que o contêm
    // Permite busca eficiente sem comparar com todas as manchetes (O(n²))
    std::unordered_map<std::string, std::vector<int>> indiceInvertido;

    // Pré-processa o índice invertido a partir do vetor de manchetes
    void construirIndice(const std::vector<Manchete>& manchetes);

    // Calcula o índice de Jaccard entre dois conjuntos de tokens
    double calcularJaccard(const std::vector<std::string>& tokensA,
                            const std::vector<std::string>& tokensB);

public:
    // Construtor: recebe as manchetes e constrói o índice invertido
    AnalisadorSimilaridade(const std::vector<Manchete>& manchetes);

    // Dado o índice de uma manchete alvo, encontra as 10 mais similares (>= 70%)
    // usando o índice invertido para busca eficiente
    void analisar(const std::vector<Manchete>& manchetes,
                   const std::vector<AnalisadorFrequencia::PalavraRanking>& palavrasEmergentes,
                   int indiceAlvo);
};

#endif
