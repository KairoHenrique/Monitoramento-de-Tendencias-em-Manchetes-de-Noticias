#ifndef LEITOR_INDICES_HPP
#define LEITOR_INDICES_HPP

#include <string>
#include <vector>

class LeitorIndices {
public:
    // Le indices de manchetes alvo de um arquivo .dat (um indice por linha).
    static std::vector<int> ler(const std::string& caminhoArquivo);

private:
    static bool ehSeparador(const std::string& linha);
    static std::string trim(const std::string& texto);
};

#endif // LEITOR_INDICES_HPP
