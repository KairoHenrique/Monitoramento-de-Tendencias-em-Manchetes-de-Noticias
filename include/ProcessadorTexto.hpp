#ifndef PROCESSADOR_TEXTO_HPP
#define PROCESSADOR_TEXTO_HPP

#include <string>
#include <vector>
#include <array>

class ProcessadorTexto {
public:
    static std::vector<std::string> processar(const std::string& linha);

    static std::string extrairManchete(const std::string& linhaCSV);

private:
    static const std::array<char, 256> tabelaLookup;
    static std::array<char, 256> inicializarTabela();
};

#endif // PROCESSADOR_TEXTO_HPP
