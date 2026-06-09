#ifndef ANALISADOR_FREQUENCIA_HPP
#define ANALISADOR_FREQUENCIA_HPP

#include "Dicionario.hpp"
#include "Manchete.hpp"
#include <string>
#include <vector>

class AnalisadorFrequencia {
public:
    struct PalavraRanking {
        WordId id;                 // ID da palavra no dicionario global
        std::string palavra;       // texto resolvido (para saida em arquivo)
        int frequenciaGlobal;
        double taxaCrescimento;
    };

    struct ResultadoAnalise {
        std::vector<PalavraRanking> topFrequentes;
        std::vector<PalavraRanking> topEmergentes;
    };

    static ResultadoAnalise analisar(const std::vector<Manchete>& manchetes,
                                     const Dicionario& dicionario);

private:
    static void salvarRankings(const std::vector<PalavraRanking>& topFrequentes,
                               const std::vector<PalavraRanking>& topEmergentes);
};

#endif // ANALISADOR_FREQUENCIA_HPP
