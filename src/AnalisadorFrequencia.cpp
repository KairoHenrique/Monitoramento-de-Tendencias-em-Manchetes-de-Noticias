#include "AnalisadorFrequencia.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>

// ==========================================
// Escrita dos rankings em arquivos (responsabilidade isolada)
// ==========================================
void AnalisadorFrequencia::salvarRankings(const std::vector<PalavraRanking>& topFrequentes,
                                          const std::vector<PalavraRanking>& topEmergentes) {
    std::cout << "Salvando resultados em arquivos..." << std::endl;

    std::ofstream outFreq("results/top100_frequentes.txt");
    if (outFreq.is_open()) {
        outFreq << "Rank;Palavra;Frequencia_Global\n";
        for (std::size_t i = 0; i < topFrequentes.size(); ++i) {
            outFreq << (i + 1) << ";" << topFrequentes[i].palavra << ";"
                    << topFrequentes[i].frequenciaGlobal << "\n";
        }
    } else {
        std::cerr << "Erro ao criar results/top100_frequentes.txt" << std::endl;
    }

    std::ofstream outEmerg("results/top100_emergentes.txt");
    if (outEmerg.is_open()) {
        outEmerg << "Rank;Palavra;Taxa_Crescimento;Frequencia_Global\n";
        for (std::size_t i = 0; i < topEmergentes.size(); ++i) {
            outEmerg << (i + 1) << ";" << topEmergentes[i].palavra << ";"
                     << topEmergentes[i].taxaCrescimento << ";"
                     << topEmergentes[i].frequenciaGlobal << "\n";
        }
    } else {
        std::cerr << "Erro ao criar results/top100_emergentes.txt" << std::endl;
    }

    std::cout << "Arquivos 'results/top100_frequentes.txt' e 'results/top100_emergentes.txt' gerados com sucesso!"
              << std::endl;
}

// ==========================================
// Analise de frequencias por janelas temporais.
// Como os tokens sao WordId densos (0..N-1), usamos vetores indexados
// diretamente em vez de unordered_map: O(1) sem hashing nem nos.
// ==========================================
AnalisadorFrequencia::ResultadoAnalise
AnalisadorFrequencia::analisar(const std::vector<Manchete>& manchetes,
                               const Dicionario& dicionario) {
    const std::size_t totalPalavras = dicionario.tamanho();

    std::vector<int> freqGlobal(totalPalavras, 0);
    std::vector<int> janela0(totalPalavras, 0);
    std::vector<int> janela4(totalPalavras, 0);

    const int tamanhoJanela = static_cast<int>(manchetes.size()) / 5;
    const int limiteJ0 = tamanhoJanela;
    const int inicioJ4 = tamanhoJanela * 4;

    for (std::size_t j = 0; j < manchetes.size(); ++j) {
        const bool emJ0 = static_cast<int>(j) < limiteJ0;
        const bool emJ4 = static_cast<int>(j) >= inicioJ4;
        for (const WordId token : manchetes[j].tokens) {
            ++freqGlobal[token];
            if (emJ0) {
                ++janela0[token];
            } else if (emJ4) {
                ++janela4[token];
            }
        }
    }

    std::vector<PalavraRanking> ranking;
    ranking.reserve(totalPalavras);
    for (WordId id = 0; id < static_cast<WordId>(totalPalavras); ++id) {
        if (freqGlobal[id] == 0) {
            continue;
        }
        PalavraRanking p;
        p.id = id;
        p.palavra = dicionario.palavra(id);
        p.frequenciaGlobal = freqGlobal[id];
        p.taxaCrescimento =
            static_cast<double>(janela4[id] - janela0[id]) / (janela0[id] + 1);
        ranking.push_back(std::move(p));
    }

    const std::size_t topN = std::min<std::size_t>(100, ranking.size());

    std::partial_sort(ranking.begin(), ranking.begin() + topN, ranking.end(),
                      [](const PalavraRanking& a, const PalavraRanking& b) {
                          return a.frequenciaGlobal > b.frequenciaGlobal;
                      });
    std::vector<PalavraRanking> topFrequentes(ranking.begin(), ranking.begin() + topN);

    std::partial_sort(ranking.begin(), ranking.begin() + topN, ranking.end(),
                      [](const PalavraRanking& a, const PalavraRanking& b) {
                          return a.taxaCrescimento > b.taxaCrescimento;
                      });
    std::vector<PalavraRanking> topEmergentes(ranking.begin(), ranking.begin() + topN);

    salvarRankings(topFrequentes, topEmergentes);

    ResultadoAnalise resultado;
    resultado.topFrequentes = std::move(topFrequentes);
    resultado.topEmergentes = std::move(topEmergentes);
    return resultado;
}
