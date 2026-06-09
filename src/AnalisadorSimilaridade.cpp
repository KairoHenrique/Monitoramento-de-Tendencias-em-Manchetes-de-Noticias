#include "AnalisadorSimilaridade.hpp"
#include <algorithm>
#include <iostream>
#include <queue>
#include <unordered_set>

namespace {
constexpr double LIMIAR_SIMILARIDADE = 0.7;
constexpr std::size_t TOP_K = 10;
} // namespace

AnalisadorSimilaridade::AnalisadorSimilaridade(const CorpusManchetes& corpus,
                                               const Dicionario& dicionario)
    : dicionario_(dicionario) {
    construirIndice(corpus);
}

// ==========================================
// Constroi o indice invertido (token -> manchetes) e, na mesma passada,
// memoriza o numero de tokens unicos de cada manchete (poda por tamanho).
// O array de stamps evita criar um set por manchete para deduplicar tokens.
// ==========================================
void AnalisadorSimilaridade::construirIndice(const CorpusManchetes& corpus) {
    const std::size_t totalPalavras = dicionario_.tamanho();
    indiceInvertido_.assign(totalPalavras, {});
    stamps_.assign(totalPalavras, 0);
    tamanhoUnico_.assign(corpus.size(), 0);

    std::uint32_t stamp = 0;
    for (int i = 0; i < static_cast<int>(corpus.size()); ++i) {
        ++stamp;
        int unicos = 0;
        for (const WordId token : corpus.tokens(static_cast<std::size_t>(i))) {
            if (stamps_[token] != stamp) {
                stamps_[token] = stamp;
                indiceInvertido_[token].push_back(i);
                ++unicos;
            }
        }
        tamanhoUnico_[i] = unicos;
    }
    stampAtual_ = stamp;
}

// ==========================================
// Analise principal de similaridade para a manchete alvo.
// ==========================================
void AnalisadorSimilaridade::analisar(
    const CorpusManchetes& corpus,
    const std::vector<AnalisadorFrequencia::PalavraRanking>& palavrasEmergentes,
    int indiceAlvo) {
    std::cout << "\n============================================" << std::endl;
    std::cout << " Analise de Similaridade (Indice de Jaccard)" << std::endl;
    std::cout << "============================================" << std::endl;
    std::cout << "Indice alvo: " << indiceAlvo << std::endl;

    if (indiceAlvo < 0 || indiceAlvo >= static_cast<int>(corpus.size())) {
        std::cerr << "Indice invalido!" << std::endl;
        return;
    }

    const Manchete& alvo = corpus[static_cast<std::size_t>(indiceAlvo)];
    const CorpusManchetes::Span tokensAlvoSpan = corpus.tokens(static_cast<std::size_t>(indiceAlvo));
    std::cout << "\nManchete alvo (ID " << alvo.id << "): ";
    for (const WordId token : tokensAlvoSpan) {
        std::cout << "[" << dicionario_.palavra(token) << "] ";
    }
    std::cout << std::endl;

    ++stampAtual_;
    const std::uint32_t stampAlvo = stampAtual_;
    std::vector<WordId> tokensAlvo;
    tokensAlvo.reserve(tokensAlvoSpan.size());
    for (const WordId token : tokensAlvoSpan) {
        if (stamps_[token] != stampAlvo) {
            stamps_[token] = stampAlvo;
            tokensAlvo.push_back(token);
        }
    }
    const std::size_t tamanhoAlvo = tokensAlvo.size();
    if (tamanhoAlvo == 0) {
        std::cout << "\nManchete alvo nao possui tokens validos." << std::endl;
        return;
    }

    // Poda por tamanho: candidatas fora desta faixa nao podem atingir o limiar.
    const std::size_t tamanhoMin = (tamanhoAlvo * 7 + 9) / 10;
    const std::size_t tamanhoMax = (tamanhoAlvo * 10) / 7;

    // Contagem de interseccao por candidata, com lista de "tocados" para
    // varrer apenas os indices realmente visitados.
    std::vector<int> intersecao(corpus.size(), 0);
    std::vector<int> candidatos;
    for (const WordId token : tokensAlvo) {
        for (const int idx : indiceInvertido_[token]) {
            if (idx == indiceAlvo) {
                continue;
            }
            if (intersecao[idx] == 0) {
                candidatos.push_back(idx);
            }
            ++intersecao[idx];
        }
    }

    // Min-heap de tamanho fixo K para manter as TOP_K maiores similaridades.
    using Par = std::pair<double, int>;
    std::priority_queue<Par, std::vector<Par>, std::greater<Par>> heap;

    for (const int idx : candidatos) {
        const std::size_t tamanhoCandidata = static_cast<std::size_t>(tamanhoUnico_[idx]);
        if (tamanhoCandidata < tamanhoMin || tamanhoCandidata > tamanhoMax) {
            continue;
        }

        const int comum = intersecao[idx];
        const int uniao = static_cast<int>(tamanhoAlvo) +
                          static_cast<int>(tamanhoCandidata) - comum;
        const double jaccard = static_cast<double>(comum) / uniao;

        if (jaccard >= LIMIAR_SIMILARIDADE) {
            if (heap.size() < TOP_K) {
                heap.emplace(jaccard, idx);
            } else if (jaccard > heap.top().first) {
                heap.pop();
                heap.emplace(jaccard, idx);
            }
        }
    }

    std::vector<Par> similares;
    similares.reserve(heap.size());
    while (!heap.empty()) {
        similares.push_back(heap.top());
        heap.pop();
    }
    std::sort(similares.begin(), similares.end(),
              [](const Par& a, const Par& b) { return a.first > b.first; });

    imprimirSimilares(corpus, similares);
    imprimirKeyWords(corpus, palavrasEmergentes, similares);
}

// ==========================================
// Impressao das manchetes mais similares
// ==========================================
void AnalisadorSimilaridade::imprimirSimilares(
    const CorpusManchetes& corpus,
    const std::vector<std::pair<double, int>>& similares) {
    std::cout << "\n--- Top " << similares.size()
              << " manchetes mais similares (>= 70%) ---" << std::endl;
    if (similares.empty()) {
        std::cout << "  Nenhuma manchete atingiu 70% de similaridade." << std::endl;
        return;
    }
    for (std::size_t i = 0; i < similares.size(); ++i) {
        const int idx = similares[i].second;
        std::cout << "  " << (i + 1) << ". ID " << corpus[static_cast<std::size_t>(idx)].id
                  << " - Similaridade: " << (similares[i].first * 100) << "%" << std::endl;
        std::cout << "     Manchete: ";
        for (const WordId token : corpus.tokens(static_cast<std::size_t>(idx))) {
            std::cout << "[" << dicionario_.palavra(token) << "] ";
        }
        std::cout << std::endl;
    }
}

// ==========================================
// Cruza tokens das manchetes similares com as palavras emergentes
// ==========================================
void AnalisadorSimilaridade::imprimirKeyWords(
    const CorpusManchetes& corpus,
    const std::vector<AnalisadorFrequencia::PalavraRanking>& palavrasEmergentes,
    const std::vector<std::pair<double, int>>& similares) {
    std::unordered_set<WordId> conjuntoEmergentes;
    conjuntoEmergentes.reserve(palavrasEmergentes.size() * 2);
    for (const auto& palavra : palavrasEmergentes) {
        conjuntoEmergentes.insert(palavra.id);
    }

    std::unordered_set<WordId> vistos;
    std::vector<std::string> keyWords;
    for (const auto& similar : similares) {
        for (const WordId token : corpus.tokens(static_cast<std::size_t>(similar.second))) {
            if (conjuntoEmergentes.count(token) && vistos.insert(token).second) {
                keyWords.push_back(dicionario_.palavra(token));
            }
        }
    }
    std::sort(keyWords.begin(), keyWords.end());

    std::cout << "\n--- Key-words (palavras emergentes no contexto) ---" << std::endl;
    if (keyWords.empty()) {
        std::cout << "  Nenhuma palavra emergente encontrada neste subconjunto." << std::endl;
    } else {
        for (std::size_t i = 0; i < keyWords.size(); ++i) {
            std::cout << "  " << (i + 1) << ". " << keyWords[i] << std::endl;
        }
    }
    std::cout << "============================================" << std::endl;
}
