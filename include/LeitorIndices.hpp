#ifndef LEITOR_INDICES_HPP
#define LEITOR_INDICES_HPP

#include <string>
#include <vector>

class LeitorIndices {
public:
    // Le textos de consulta de um arquivo .dat (uma manchete por linha).
    static std::vector<std::string> ler(const std::string& caminhoArquivo);

private:
    static bool ehSeparador(const std::string& linha);
    static std::string trim(const std::string& texto);
};

#endif // LEITOR_INDICES_HPP
