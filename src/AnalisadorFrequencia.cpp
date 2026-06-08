#include "AnalisadorFrequencia.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
AnalisadorFrequencia::ResultadoAnalise AnalisadorFrequencia::analisar(const std::vector<Manchete>& manchetes) 
{
    int tamanho = manchetes.size() / 5;
    
    // Apenas 2 janelas (primeira e última) em vez de 5 — são as únicas usadas no Cp
    std::unordered_map<std::string, int> janela0;
    std::unordered_map<std::string, int> janela4;
    std::unordered_map<std::string, int> freqGlobal;

    // Uma única passada pelas manchetes: acumula freqGlobal sempre,
    // e só alimenta janela0/janela4 nos intervalos correspondentes
    int limiteJ0 = tamanho;
    int inicioJ4 = tamanho * 4;
    
    for (size_t j = 0; j < manchetes.size(); j++)
    {
        for (const std::string& token : manchetes[j].tokens)
        {
            freqGlobal[token]++;
            
            if (static_cast<int>(j) < limiteJ0)
                janela0[token]++;
            else if (static_cast<int>(j) >= inicioJ4)
                janela4[token]++;
        }
    }

    // Constrói o ranking direto, sem mapa Cp intermediário
    std::vector<PalavraRanking> ranking;
    ranking.reserve(freqGlobal.size());

    for (auto& par : freqGlobal)
    {
        // find() em vez de operator[] — não insere chaves fantasma
        auto it0 = janela0.find(par.first);
        auto it4 = janela4.find(par.first);
        int f1 = (it0 != janela0.end()) ? it0->second : 0;
        int f5 = (it4 != janela4.end()) ? it4->second : 0;

        PalavraRanking p;
        p.palavra = std::move(par.first);       // move a string, evita cópia
        p.frequenciaGlobal = par.second;
        p.taxaCrescimento = static_cast<double>(f5 - f1) / (f1 + 1);
        ranking.push_back(std::move(p));
    }

    // Libera memória dos mapas que não são mais necessários
    freqGlobal.clear();
    janela0.clear();
    janela4.clear();

    // partial_sort no próprio vetor, depois copia só os 100 — sem duplicar o vetor inteiro
    size_t topN = std::min<size_t>(100, ranking.size());

    std::partial_sort(ranking.begin(), ranking.begin() + topN, ranking.end(),
        [](const PalavraRanking& a, const PalavraRanking& b) 
        {
            return a.frequenciaGlobal > b.frequenciaGlobal; 
        });
    std::vector<PalavraRanking> topFrequentes(ranking.begin(), ranking.begin() + topN);

    std::partial_sort(ranking.begin(), ranking.begin() + topN, ranking.end(),
        [](const PalavraRanking& a, const PalavraRanking& b) 
        {
            return a.taxaCrescimento > b.taxaCrescimento; 
        });
    std::vector<PalavraRanking> topEmergentes(ranking.begin(), ranking.begin() + topN);

    
    
    std::cout << "Salvando resultados em arquivos..." << std::endl;


    std::ofstream outFreq("top100_frequentes.txt");
    if (outFreq.is_open()) 
    {
        outFreq << "Rank;Palavra;Frequencia_Global\n";
        for (int i = 0; i < 100; ++i) 
        {
            outFreq << (i + 1) << ";" 
                    << topFrequentes[i].palavra << ";" 
                    << topFrequentes[i].frequenciaGlobal << "\n";
        }
        outFreq.close();
    } 
    else 
    {
        std::cerr << "Erro ao criar top100_frequentes.txt" << std::endl;
    }

    // 2. Arquivo de palavras emergentes
    std::ofstream outEmerg("top100_emergentes.txt");
    if (outEmerg.is_open()) 
    {
        outEmerg << "Rank;Palavra;Taxa_Crescimento;Frequencia_Global\n";
        for (int i = 0; i < 100; ++i) {
            outEmerg << (i + 1) << ";" 
                     << topEmergentes[i].palavra << ";" 
                     << topEmergentes[i].taxaCrescimento << ";"
                     << topEmergentes[i].frequenciaGlobal << "\n";
        }
        outEmerg.close();
    } 
    else 
    {
        std::cerr << "Erro ao criar top100_emergentes.txt" << std::endl;
    }

    std::cout << "Arquivos 'top100_frequentes.txt' e 'top100_emergentes.txt' gerados com sucesso!" << std::endl;

    // Retorna os rankings para uso na análise de similaridade
    ResultadoAnalise resultado;
    resultado.topFrequentes = std::move(topFrequentes);
    resultado.topEmergentes = std::move(topEmergentes);
    return resultado;
}