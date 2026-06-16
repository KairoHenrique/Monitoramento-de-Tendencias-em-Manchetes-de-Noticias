#ifndef ANALISADOR_SIMILARIDADE_HPP
#define ANALISADOR_SIMILARIDADE_HPP

#include "AnalisadorFrequencia.hpp"
#include "Dicionario.hpp"
#include "Manchete.hpp"
#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

class AnalisadorSimilaridade {
public:
    struct MancheteSimilar {
        int indice = -1;
        int id = -1;
        double jaccard = 0.0;
    };

    struct ResultadoConsulta {
        int indiceAlvo = -1;
        std::string textoOriginal;
        std::vector<MancheteSimilar> similares;
        std::vector<std::string> keyWords;
    };

    AnalisadorSimilaridade(const CorpusManchetes& corpus, const Dicionario& dicionario);

    std::vector<MancheteSimilar> buscarSimilares(const CorpusManchetes& corpus,
                                                 const std::vector<WordId>& tokensBrutos,
                                                 int indiceExcluir = -1);

    std::vector<ResultadoConsulta> analisarPorIndices(
        const CorpusManchetes& corpus,
        const Dicionario& dicionario,
        const std::vector<int>& indicesAlvo,
        const std::vector<AnalisadorFrequencia::PalavraRanking>& palavrasEmergentes);

    std::vector<ResultadoConsulta> analisarPorTextos(
        const CorpusManchetes& corpus,
        Dicionario& dicionario,
        const std::vector<std::string>& consultas,
        const std::vector<AnalisadorFrequencia::PalavraRanking>& palavrasEmergentes);

    static void salvarOutputDat(const std::string& caminhoSaida,
                                const std::string& caminhoCorpus,
                                const CorpusManchetes& corpus,
                                const Dicionario& dicionario,
                                const std::vector<ResultadoConsulta>& resultados);

private:
    void construirIndice(const CorpusManchetes& corpus);

    static std::unordered_map<int, int> construirMapaIdParaPosicao(
        const CorpusManchetes& corpus);

    static int resolverPosicaoPorId(const std::unordered_map<int, int>& mapaIdParaPosicao,
                                    int idManchete);

    static int encontrarPosicaoPorTokens(const CorpusManchetes& corpus,
                                         const std::vector<WordId>& tokens);

    static std::string reconstruirTexto(const CorpusManchetes& corpus,
                                        const Dicionario& dicionario,
                                        int indice);

    static std::vector<std::string> extrairKeyWords(
        const CorpusManchetes& corpus,
        const Dicionario& dicionario,
        const std::vector<AnalisadorFrequencia::PalavraRanking>& palavrasEmergentes,
        const std::vector<MancheteSimilar>& similares);

    const Dicionario& dicionario_;

    std::vector<std::vector<int>> indiceInvertido_;
    std::vector<int> tamanhoUnico_;
    std::vector<std::uint32_t> stamps_;
    std::uint32_t stampAtual_ = 0;
};

#endif // ANALISADOR_SIMILARIDADE_HPP
