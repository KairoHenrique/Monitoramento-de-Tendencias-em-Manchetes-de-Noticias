#ifndef LEITOR_DADOS_HPP
#define LEITOR_DADOS_HPP

#include "Dicionario.hpp"
#include "Manchete.hpp"
#include <string>
#include <vector>

class LeitorDados {
public:
    struct Resultado {
        CorpusManchetes corpus;
        Dicionario dicionario;
    };

    static Resultado lerManchetes(const std::string& caminhoArquivo);

    // Relê a manchete original (texto após a vírgula) a partir do offset gravado na Etapa 1.
    static std::string lerMancheteOriginal(const std::string& caminhoArquivo,
                                           std::uint64_t offsetArquivo);

private:
    struct ParteLocal {
        Dicionario dicionario;
        CorpusManchetes corpus;
        std::uint32_t linhas = 0;
    };

    static void processarBloco(const char* dados, std::size_t inicio,
                               std::size_t fim, ParteLocal& saida);

    static Resultado mesclar(std::vector<ParteLocal>& partes);
};

#endif // LEITOR_DADOS_HPP
