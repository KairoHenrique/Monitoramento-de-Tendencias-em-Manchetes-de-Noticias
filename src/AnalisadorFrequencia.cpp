#include "AnalisadorFrequencia.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
AnalisadorFrequencia::ResultadoAnalise AnalisadorFrequencia::analisar(const std::vector<Manchete>& manchetes) 
{
    int tamanho = manchetes.size()/5;
    std::vector<std::unordered_map<std::string,int>> janelas(5); 
    
    for(int i=0;i<5;i++)
    {
        int inicio = tamanho * i;
        int fim;
        if (i==4) fim = manchetes.size();
        else fim = (i+1)*tamanho;

        for(int j=inicio;j<fim;j++)
        {
            for (const std::string& token : manchetes[j].tokens) 
            {
                janelas[i][token]++;
            }
        }
    }
    std:: unordered_map<std::string,int>freqGlobal;
    for(int i=0;i<5;i++)
    {
        for (const auto& par : janelas[i])
        {
            freqGlobal[par.first] += par.second;
        }
    }

    std::unordered_map<std::string,double>Cp;

    for (const auto& par : freqGlobal)
    {
        int f1 = janelas[0][par.first];
        int f5 = janelas[4][par.first];
        Cp[par.first] = (double)(f5 - f1) / (f1 + 1);
    }
    
    std::vector<PalavraRanking>ranking;
    ranking.reserve(freqGlobal.size());
    
    for(const auto& par : freqGlobal)
    {
        PalavraRanking p;
        p.palavra = par.first;
        p.frequenciaGlobal = par.second;
        p.taxaCrescimento = Cp[par.first];
        ranking.push_back(p);
    }
    
    std::vector<PalavraRanking> topFrequentes = ranking;
    std::vector<PalavraRanking> topEmergentes = ranking;

        
    std::partial_sort(topFrequentes.begin(), topFrequentes.begin() + 100, topFrequentes.end(),[](const PalavraRanking& a, const PalavraRanking& b) 
        {
            return a.frequenciaGlobal > b.frequenciaGlobal; 
        });
    topFrequentes.resize(100); 

    std::partial_sort(topEmergentes.begin(), topEmergentes.begin() + 100, topEmergentes.end(),[](const PalavraRanking& a, const PalavraRanking& b) 
        {
            return a.taxaCrescimento > b.taxaCrescimento; 
        });
    topEmergentes.resize(100);

    
    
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