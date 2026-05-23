#ifndef LEITOR_DADOS_HPP
#define LEITOR_DADOS_HPP

#include "Manchete.hpp"
#include <string>
#include <vector>

/**
 * @brief Classe responsável por realizar a leitura otimizada do dataset.
 */
class LeitorDados {
public:
    /**
     * @brief Lê o arquivo CSV linha a linha.
     * Nunca carrega o arquivo inteiro em memória.
     * Processa a linha, cria a Manchete e descarta a string original.
     * 
     * @param caminhoArquivo Caminho para o arquivo CSV
     * @return std::vector<Manchete> Vetor com todas as manchetes processadas
     */
    static std::vector<Manchete> lerManchetes(const std::string& caminhoArquivo);
};

#endif // LEITOR_DADOS_HPP
