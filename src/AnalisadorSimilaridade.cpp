#include "AnalisadorSimilaridade.hpp"
#include <iostream>
#include <unordered_set>
#include <algorithm>

// ==========================================
// Construtor: constrói o índice invertido
// Dicionário: token -> lista de posições de manchetes
// ==========================================
AnalisadorSimilaridade::AnalisadorSimilaridade(const std::vector<Manchete>& manchetes) {
    construirIndice(manchetes);
}

void AnalisadorSimilaridade::construirIndice(const std::vector<Manchete>& manchetes) {
    for (int i = 0; i < static_cast<int>(manchetes.size()); ++i) {
        // Para cada token, armazena a posição da manchete que o contém
        // Usa um conjunto temporário para evitar duplicatas na mesma manchete
        std::unordered_set<std::string> tokensVistos;
        for (const auto& token : manchetes[i].tokens) {
            if (tokensVistos.insert(token).second) {
                indiceInvertido[token].push_back(i);
            }
        }
    }
}

// ==========================================
// Cálculo do Índice de Jaccard
// J(A, B) = |A ∩ B| / |A ∪ B|
// ==========================================
double AnalisadorSimilaridade::calcularJaccard(const std::vector<std::string>& tokensA,
                                                const std::vector<std::string>& tokensB) {
    std::unordered_set<std::string> setA(tokensA.begin(), tokensA.end());
    std::unordered_set<std::string> setB(tokensB.begin(), tokensB.end());

    if (setA.empty() && setB.empty()) return 0.0;

    // Interseção: tokens que estão em ambos os conjuntos
    int intersecao = 0;
    for (const auto& token : setA) {
        if (setB.count(token)) {
            intersecao++;
        }
    }

    // União: |A| + |B| - |A ∩ B|
    int uniao = setA.size() + setB.size() - intersecao;
    if (uniao == 0) return 0.0;

    return static_cast<double>(intersecao) / uniao;
}

// ==========================================
// Análise de similaridade integrada
// Usa o índice invertido para buscar apenas
// candidatos que compartilham tokens
// ==========================================
void AnalisadorSimilaridade::analisar(const std::vector<Manchete>& manchetes,
                                       const std::vector<AnalisadorFrequencia::PalavraRanking>& palavrasEmergentes,
                                       int indiceAlvo) {
    std::cout << "\n============================================" << std::endl;
    std::cout << " Analise de Similaridade (Indice de Jaccard)" << std::endl;
    std::cout << "============================================" << std::endl;
    std::cout << "Indice alvo: " << indiceAlvo << std::endl;

    if (indiceAlvo < 0 || indiceAlvo >= static_cast<int>(manchetes.size())) {
        std::cerr << "Indice invalido!" << std::endl;
        return;
    }

    const auto& alvo = manchetes[indiceAlvo];
    std::cout << "\nManchete alvo (ID " << alvo.id << "): ";
    for (const auto& token : alvo.tokens) {
        std::cout << "[" << token << "] ";
    }
    std::cout << std::endl;

    // ==========================================
    // Busca eficiente usando o índice invertido
    // Em vez de comparar com 1.2M de manchetes,
    // consultamos apenas as que compartilham tokens
    // ==========================================

    // Mapa: posição da manchete -> contagem de tokens em comum
    std::unordered_map<int, int> contagemIntersecao;

    // Para cada token da manchete alvo, busca no índice invertido
    // as manchetes que também contêm esse token
    for (const auto& token : alvo.tokens) {
        auto it = indiceInvertido.find(token);
        if (it != indiceInvertido.end()) {
            for (int idx : it->second) {
                if (idx != indiceAlvo) {
                    contagemIntersecao[idx]++;
                }
            }
        }
    }

    // Calcula Jaccard apenas para as candidatas encontradas
    std::vector<std::pair<int, double>> similaridades;
    std::unordered_set<std::string> setAlvo(alvo.tokens.begin(), alvo.tokens.end());

    for (const auto& par : contagemIntersecao) {
        int idx = par.first;
        int intersecao = par.second;

        // |A ∪ B| = |A| + |B| - |A ∩ B|
        const auto& candidata = manchetes[idx];
        int uniao = setAlvo.size() + candidata.tokens.size() - intersecao;

        double jaccard = static_cast<double>(intersecao) / uniao;

        if (jaccard >= 0.7) {
            similaridades.push_back({idx, jaccard});
        }
    }

    // Ordenação parcial para obter as 10 mais similares
    size_t top10 = std::min((size_t)10, similaridades.size());
    std::partial_sort(similaridades.begin(),
                      similaridades.begin() + top10,
                      similaridades.end(),
                      [](const auto& a, const auto& b) {
                          return a.second > b.second;
                      });

    std::cout << "\n--- Top " << top10 << " manchetes mais similares (>= 70%) ---" << std::endl;
    if (top10 == 0) {
        std::cout << "  Nenhuma manchete atingiu 70% de similaridade." << std::endl;
    } else {
        for (size_t i = 0; i < top10; ++i) {
            int idx = similaridades[i].first;
            std::cout << "  " << (i+1) << ". ID " << manchetes[idx].id
                      << " - Similaridade: " << (similaridades[i].second * 100) << "%" << std::endl;
            std::cout << "     Manchete: ";
            for (const auto& token : manchetes[idx].tokens) {
                std::cout << "[" << token << "] ";
            }
            std::cout << std::endl;
        }
    }

    // ==========================================
    // Cruza com as palavras emergentes (maior C(p))
    // para identificar key-words do cenário
    // ==========================================

    // Conjunto de palavras emergentes do ranking global
    std::unordered_set<std::string> conjuntoEmergentes;
    for (const auto& p : palavrasEmergentes) {
        conjuntoEmergentes.insert(p.palavra);
    }

    // Tokens únicos presentes nas manchetes similares
    std::unordered_set<std::string> tokensSimilares;
    for (size_t i = 0; i < top10; ++i) {
        int idx = similaridades[i].first;
        for (const auto& token : manchetes[idx].tokens) {
            tokensSimilares.insert(token);
        }
    }

    // Identifica quais palavras emergentes aparecem nesse subconjunto
    std::vector<std::string> keyWords;
    for (const auto& token : tokensSimilares) {
        if (conjuntoEmergentes.count(token)) {
            keyWords.push_back(token);
        }
    }

    std::sort(keyWords.begin(), keyWords.end());

    std::cout << "\n--- Key-words (palavras emergentes no contexto) ---" << std::endl;
    if (keyWords.empty()) {
        std::cout << "  Nenhuma palavra emergente encontrada neste subconjunto." << std::endl;
    } else {
        for (size_t i = 0; i < keyWords.size(); ++i) {
            std::cout << "  " << (i+1) << ". " << keyWords[i] << std::endl;
        }
    }
    std::cout << "============================================" << std::endl;
}
