#ifndef LEITOR_DADOS_HPP
#define LEITOR_DADOS_HPP

#include "Manchete.hpp"
#include <string>
#include <vector>


class LeitorDados {
public:
   
    static std::vector<Manchete> lerManchetes(const std::string& caminhoArquivo);
};

#endif // LEITOR_DADOS_HPP
