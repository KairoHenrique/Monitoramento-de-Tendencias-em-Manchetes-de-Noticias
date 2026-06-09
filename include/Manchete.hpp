#ifndef MANCHETE_HPP
#define MANCHETE_HPP

#include <cstdint>
#include <vector>

// Identificador inteiro de uma palavra unica no dicionario global.
// Comparar/armazenar inteiros e muito mais rapido e leve que strings.
using WordId = std::uint32_t;

struct Manchete {
    int id;                        // Identificador da manchete (linha no arquivo)
    std::vector<WordId> tokens;    // Palavras ja mapeadas para IDs inteiros
};

#endif // MANCHETE_HPP
