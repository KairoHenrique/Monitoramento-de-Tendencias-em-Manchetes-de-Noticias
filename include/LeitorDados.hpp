#ifndef LEITOR_DADOS_HPP
#define LEITOR_DADOS_HPP

#include "Dicionario.hpp"
#include "Manchete.hpp"
#include <string>
#include <vector>

class LeitorDados {
public:
    // Resultado da leitura: as manchetes (com tokens em WordId) e o
    // dicionario global que permite resolver cada WordId de volta ao texto.
    struct Resultado {
        std::vector<Manchete> manchetes;
        Dicionario dicionario;
    };

    // Le e pre-processa o arquivo usando mmap + multithreading.
    static Resultado lerManchetes(const std::string& caminhoArquivo);

private:
    // Bloco contiguo do arquivo processado por uma unica thread.
    struct ParteLocal {
        Dicionario dicionario;             // dicionario local (sem contencao)
        std::vector<Manchete> manchetes;   // tokens em IDs locais
        std::uint32_t linhas = 0;          // total de linhas de dados no bloco
    };

    static void processarBloco(const char* dados, std::size_t inicio,
                               std::size_t fim, ParteLocal& saida);

    static Resultado mesclar(std::vector<ParteLocal>& partes);
};

#endif // LEITOR_DADOS_HPP
