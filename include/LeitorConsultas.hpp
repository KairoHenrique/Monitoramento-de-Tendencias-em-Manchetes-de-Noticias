#ifndef LEITOR_CONSULTAS_HPP
#define LEITOR_CONSULTAS_HPP

#include <string>
#include <vector>

class LeitorConsultas {
public:
    // Le manchetes de consulta de um arquivo .dat.
    // Suporta uma manchete por linha ou blocos separados por linhas de '='.
    static std::vector<std::string> ler(const std::string& caminhoArquivo);

private:
    static bool ehSeparador(const std::string& linha);
    static std::string trim(const std::string& texto);
};

#endif // LEITOR_CONSULTAS_HPP
