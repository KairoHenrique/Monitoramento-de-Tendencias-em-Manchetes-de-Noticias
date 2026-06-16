#include "AnalisadorSimilaridade.hpp"
#include "LeitorDados.hpp"
#include "ProcessadorTexto.hpp"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <queue>
#include <unordered_set>

namespace {
constexpr double LIMIAR_SIMILARIDADE = 0.0;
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

    std::string textoAlvo;
    if (indiceExcluir >= 0) {
        textoAlvo = reconstruirTexto(corpus, dicionario_, indiceExcluir);
    } else {
        for (const WordId token : tokensAlvo) {
            if (!textoAlvo.empty()) {
                textoAlvo.push_back(' ');
            }
            textoAlvo += dicionario_.palavra(token);
        }
    }
    std::unordered_map<std::string, std::pair<double, int>> melhorPorTexto;
    melhorPorTexto.reserve(256);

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

        // Mesmo conjunto de tokens unicos (copia exata da manchete no corpus).
        if (comum == static_cast<int>(tamanhoAlvo) &&
            comum == static_cast<int>(tamanhoCandidata)) {
            continue;
        }

        if (jaccard < LIMIAR_SIMILARIDADE) {
            continue;
        }

        const std::string textoCandidata =
            reconstruirTexto(corpus, dicionario_, idx);
        if (textoCandidata == textoAlvo) {
            continue;
        }

        const auto it = melhorPorTexto.find(textoCandidata);
        if (it != melhorPorTexto.end() && jaccard <= it->second.first) {
            continue;
        }
        melhorPorTexto[textoCandidata] = {jaccard, idx};
    }

    using Par = std::pair<double, int>;
    std::priority_queue<Par, std::vector<Par>, std::greater<Par>> heap;
    for (const auto& entrada : melhorPorTexto) {
        const Par par = entrada.second;
        if (heap.size() < TOP_K) {
            heap.push(par);
        } else if (par.first > heap.top().first) {
            heap.pop();
            heap.push(par);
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

std::unordered_map<int, int> AnalisadorSimilaridade::construirMapaIdParaPosicao(
    const CorpusManchetes& corpus) {
    std::unordered_map<int, int> mapa;
    mapa.reserve(corpus.size() * 2);
    for (int pos = 0; pos < static_cast<int>(corpus.size()); ++pos) {
        mapa[corpus[static_cast<std::size_t>(pos)].id] = pos;
    }
    return mapa;
}

int AnalisadorSimilaridade::resolverPosicaoPorId(
    const std::unordered_map<int, int>& mapaIdParaPosicao,
    const int idManchete) {
    const auto it = mapaIdParaPosicao.find(idManchete);
    if (it == mapaIdParaPosicao.end()) {
        return -1;
    }
    return it->second;
}

int AnalisadorSimilaridade::encontrarPosicaoPorTokens(
    const CorpusManchetes& corpus,
    const std::vector<WordId>& tokens) {
    for (int pos = 0; pos < static_cast<int>(corpus.size()); ++pos) {
        const CorpusManchetes::Span span =
            corpus.tokens(static_cast<std::size_t>(pos));
        if (span.size() != tokens.size()) {
            continue;
        }
        if (std::equal(span.begin(), span.end(), tokens.begin())) {
            return pos;
        }
    }
    return -1;
}

std::vector<AnalisadorSimilaridade::ResultadoConsulta>
AnalisadorSimilaridade::analisarPorIndices(
    const CorpusManchetes& corpus,
    const Dicionario& dicionario,
    const std::vector<int>& indicesAlvo,
    const std::vector<AnalisadorFrequencia::PalavraRanking>& palavrasEmergentes) {
    std::vector<ResultadoConsulta> resultados;
    resultados.reserve(indicesAlvo.size());

    const std::unordered_map<int, int> mapaIdParaPosicao =
        construirMapaIdParaPosicao(corpus);

    for (const int idAlvo : indicesAlvo) {
        ResultadoConsulta resultado;
        resultado.indiceAlvo = idAlvo;

        const int posicaoAlvo = resolverPosicaoPorId(mapaIdParaPosicao, idAlvo);
        if (posicaoAlvo < 0) {
            resultado.textoOriginal = "ID INVALIDO";
            resultados.push_back(std::move(resultado));
            continue;
        }

        resultado.textoOriginal =
            reconstruirTexto(corpus, dicionario, posicaoAlvo);

        std::vector<WordId> tokens;
        const CorpusManchetes::Span span =
            corpus.tokens(static_cast<std::size_t>(posicaoAlvo));
        tokens.assign(span.begin(), span.end());

        resultado.similares = buscarSimilares(corpus, tokens, posicaoAlvo);
        resultado.keyWords =
            extrairKeyWords(corpus, dicionario, palavrasEmergentes, resultado.similares);
        resultados.push_back(std::move(resultado));
    }

    return resultados;
}

std::vector<AnalisadorSimilaridade::ResultadoConsulta>
AnalisadorSimilaridade::analisarPorTextos(
    const CorpusManchetes& corpus,
    Dicionario& dicionario,
    const std::vector<std::string>& consultas,
    const std::vector<AnalisadorFrequencia::PalavraRanking>& palavrasEmergentes) {
    std::vector<ResultadoConsulta> resultados;
    resultados.reserve(consultas.size());

    for (const std::string& textoConsulta : consultas) {
        ResultadoConsulta resultado;
        resultado.textoOriginal = textoConsulta;

        std::vector<WordId> tokens;
        ProcessadorTexto::processar(textoConsulta, dicionario, tokens);
        if (tokens.empty()) {
            resultados.push_back(std::move(resultado));
            continue;
        }

        const int posicaoAlvo = encontrarPosicaoPorTokens(corpus, tokens);
        resultado.indiceAlvo = posicaoAlvo;
        resultado.similares = buscarSimilares(corpus, tokens, posicaoAlvo);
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
    const std::string& caminhoCorpus,
    const CorpusManchetes& corpus,
    const Dicionario& dicionario,
    const std::vector<ResultadoConsulta>& resultados) {
    std::ofstream saida(caminhoSaida);
    if (!saida.is_open()) {
        std::cerr << "Erro ao criar arquivo de saida: " << caminhoSaida << std::endl;
        return;
    }

    const auto obterTextoOriginal = [&](const int indice) -> std::string {
        const Manchete& manchete = corpus[static_cast<std::size_t>(indice)];
        std::string texto =
            LeitorDados::lerMancheteOriginal(caminhoCorpus, manchete.offsetArquivo);
        if (texto.empty()) {
            texto = reconstruirTexto(corpus, dicionario, indice);
        }
        return texto;
    };

    saida << std::fixed << std::setprecision(2);

    for (std::size_t i = 0; i < resultados.size(); ++i) {
        const ResultadoConsulta& resultado = resultados[i];
        saida << resultado.textoOriginal << '\n';

        if (resultado.similares.empty()) {
            saida << "Nenhuma manchete atingiu 70% de similaridade.\n";
        } else {
            std::unordered_set<std::string> textosEscritos;
            textosEscritos.reserve(resultado.similares.size() + 1);
            textosEscritos.insert(resultado.textoOriginal);

            for (const MancheteSimilar& similar : resultado.similares) {
                const std::string textoSimilar = obterTextoOriginal(similar.indice);
                if (!textosEscritos.insert(textoSimilar).second) {
                    continue;
                }
                saida << (similar.jaccard * 100.0) << '%' << ';' << textoSimilar << '\n';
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
