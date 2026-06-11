#include "AnalisadorSimilaridade.hpp"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <queue>
#include <unordered_set>

namespace {
constexpr double LIMIAR_SIMILARIDADE = 0.7;
constexpr std::size_t TOP_K = 10;
constexpr const char* SEPARADOR_SAIDA = "============";
constexpr const char* MARCADOR_KEYWORDS = "--- KEY-WORDS ---";
} // namespace

AnalisadorSimilaridade::AnalisadorSimilaridade(const CorpusManchetes& corpus,
                                               const Dicionario& dicionario)
    : dicionario_(dicionario) {
    construirIndice(corpus);
}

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

std::vector<AnalisadorSimilaridade::MancheteSimilar>
AnalisadorSimilaridade::buscarSimilares(const CorpusManchetes& corpus,
                                        const std::vector<WordId>& tokensBrutos,
                                        const int indiceExcluir) {
    ++stampAtual_;
    const std::uint32_t stampAlvo = stampAtual_;
    std::vector<WordId> tokensAlvo;
    tokensAlvo.reserve(tokensBrutos.size());
    for (const WordId token : tokensBrutos) {
        if (stamps_[token] != stampAlvo) {
            stamps_[token] = stampAlvo;
            tokensAlvo.push_back(token);
        }
    }

    const std::size_t tamanhoAlvo = tokensAlvo.size();
    if (tamanhoAlvo == 0) {
        return {};
    }

    const std::size_t tamanhoMin = (tamanhoAlvo * 7 + 9) / 10;
    const std::size_t tamanhoMax = (tamanhoAlvo * 10) / 7;

    std::vector<int> intersecao(corpus.size(), 0);
    std::vector<int> candidatos;
    for (const WordId token : tokensAlvo) {
        if (token >= indiceInvertido_.size()) {
            continue;
        }
        for (const int idx : indiceInvertido_[token]) {
            if (idx == indiceExcluir) {
                continue;
            }
            if (intersecao[idx] == 0) {
                candidatos.push_back(idx);
            }
            ++intersecao[idx];
        }
    }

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
        if (uniao <= 0) {
            continue;
        }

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

    std::vector<MancheteSimilar> similares;
    similares.reserve(heap.size());
    while (!heap.empty()) {
        const Par par = heap.top();
        heap.pop();
        MancheteSimilar item;
        item.indice = par.second;
        item.id = corpus[static_cast<std::size_t>(par.second)].id;
        item.jaccard = par.first;
        similares.push_back(item);
    }

    std::sort(similares.begin(), similares.end(),
              [](const MancheteSimilar& a, const MancheteSimilar& b) {
                  return a.jaccard > b.jaccard;
              });
    return similares;
}

std::vector<AnalisadorSimilaridade::ResultadoConsulta>
AnalisadorSimilaridade::analisarPorIndices(
    const CorpusManchetes& corpus,
    const Dicionario& dicionario,
    const std::vector<int>& indicesAlvo,
    const std::vector<AnalisadorFrequencia::PalavraRanking>& palavrasEmergentes) {
    std::vector<ResultadoConsulta> resultados;
    resultados.reserve(indicesAlvo.size());

    for (const int indiceAlvo : indicesAlvo) {
        ResultadoConsulta resultado;
        resultado.indiceAlvo = indiceAlvo;

        if (indiceAlvo < 0 || indiceAlvo >= static_cast<int>(corpus.size())) {
            resultado.textoOriginal = "INDICE INVALIDO";
            resultados.push_back(std::move(resultado));
            continue;
        }

        resultado.textoOriginal =
            reconstruirTexto(corpus, dicionario, indiceAlvo);

        std::vector<WordId> tokens;
        const CorpusManchetes::Span span =
            corpus.tokens(static_cast<std::size_t>(indiceAlvo));
        tokens.assign(span.begin(), span.end());

        resultado.similares = buscarSimilares(corpus, tokens, indiceAlvo);
        resultado.keyWords =
            extrairKeyWords(corpus, dicionario, palavrasEmergentes, resultado.similares);
        resultados.push_back(std::move(resultado));
    }

    return resultados;
}

std::vector<std::string> AnalisadorSimilaridade::extrairKeyWords(
    const CorpusManchetes& corpus,
    const Dicionario& dicionario,
    const std::vector<AnalisadorFrequencia::PalavraRanking>& palavrasEmergentes,
    const std::vector<MancheteSimilar>& similares) {
    std::unordered_set<WordId> conjuntoEmergentes;
    conjuntoEmergentes.reserve(palavrasEmergentes.size() * 2);
    for (const auto& palavra : palavrasEmergentes) {
        conjuntoEmergentes.insert(palavra.id);
    }

    std::unordered_set<WordId> vistos;
    std::vector<std::string> keyWords;
    for (const MancheteSimilar& similar : similares) {
        for (const WordId token :
             corpus.tokens(static_cast<std::size_t>(similar.indice))) {
            if (conjuntoEmergentes.count(token) && vistos.insert(token).second) {
                keyWords.push_back(dicionario.palavra(token));
            }
        }
    }
    std::sort(keyWords.begin(), keyWords.end());
    return keyWords;
}

std::string AnalisadorSimilaridade::reconstruirTexto(const CorpusManchetes& corpus,
                                                     const Dicionario& dicionario,
                                                     int indice) {
    std::string texto;
    for (const WordId token : corpus.tokens(static_cast<std::size_t>(indice))) {
        if (!texto.empty()) {
            texto.push_back(' ');
        }
        texto += dicionario.palavra(token);
    }
    return texto;
}

void AnalisadorSimilaridade::salvarOutputDat(
    const std::string& caminhoSaida,
    const CorpusManchetes& corpus,
    const Dicionario& dicionario,
    const std::vector<ResultadoConsulta>& resultados) {
    std::ofstream saida(caminhoSaida);
    if (!saida.is_open()) {
        std::cerr << "Erro ao criar arquivo de saida: " << caminhoSaida << std::endl;
        return;
    }

    saida << std::fixed << std::setprecision(2);

    for (std::size_t i = 0; i < resultados.size(); ++i) {
        const ResultadoConsulta& resultado = resultados[i];
        if (resultado.indiceAlvo >= 0) {
            saida << "INDICE;" << resultado.indiceAlvo << '\n';
        }
        saida << resultado.textoOriginal << '\n';

        if (resultado.similares.empty()) {
            saida << "Nenhuma manchete atingiu 70% de similaridade.\n";
        } else {
            for (const MancheteSimilar& similar : resultado.similares) {
                saida << similar.id << ';' << (similar.jaccard * 100.0) << '%' << ';'
                      << reconstruirTexto(corpus, dicionario, similar.indice) << '\n';
            }
        }

        saida << MARCADOR_KEYWORDS << '\n';
        if (resultado.keyWords.empty()) {
            saida << "Nenhuma palavra emergente encontrada neste subconjunto.\n";
        } else {
            for (const std::string& palavra : resultado.keyWords) {
                saida << palavra << '\n';
            }
        }

        if (i + 1 < resultados.size()) {
            saida << SEPARADOR_SAIDA << '\n';
        }
    }

    std::cout << "Arquivo '" << caminhoSaida << "' gerado com sucesso!" << std::endl;
}
