#ifndef PROCESSADOR_TEXTO_HPP
#define PROCESSADOR_TEXTO_HPP

#include "Dicionario.hpp"
#include "Manchete.hpp"
#include <array>
#include <string_view>
#include <vector>

class ProcessadorTexto {
public:
    // Extrai o texto da manchete de uma linha CSV ("YYYYMMDD,texto").
    // Retorna uma view (sem copia) apontando para o buffer original.
    static std::string_view extrairManchete(std::string_view linhaCSV);

    // Tokeniza o texto (normaliza para minusculas, descarta tokens <= 3 chars)
    // e ja converte cada token para WordId via dicionario, preenchendo 'saida'.
    static void processar(std::string_view texto, Dicionario& dicionario,
                          std::vector<WordId>& saida);

private:
    static const std::array<unsigned char, 256> tabelaLookup;
    static std::array<unsigned char, 256> inicializarTabela();
};

#endif // PROCESSADOR_TEXTO_HPP
