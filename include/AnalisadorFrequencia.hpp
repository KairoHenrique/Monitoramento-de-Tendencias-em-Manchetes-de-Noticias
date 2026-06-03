#ifndef ANALISADOR_FREQUENCIA_HPP
#define ANALISADOR_FREQUENCIA_HPP

#include "Manchete.hpp"
#include <string>
#include <vector>
#include <unordered_map>

class AnalisadorFrequencia 
{
public:
    struct PalavraRanking
    {
       std::string palavra;
       int frequenciaGlobal;
       double taxaCrescimento;
    };
    
    struct ResultadoAnalise
    {
        std::vector<PalavraRanking> topFrequentes;
        std::vector<PalavraRanking> topEmergentes;
    };
    
    static ResultadoAnalise analisar(const std::vector<Manchete>& manchetes);
};
#endif