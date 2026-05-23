#ifndef MANCHETE_HPP
#define MANCHETE_HPP

#include <vector>
#include <string>

/**
 * @brief Estrutura para armazenar uma manchete processada.
 * A string original não é armazenada para economizar memória.
 */
struct Manchete {
    int id;                                 // Identificador único (ex: linha no arquivo)
    std::vector<std::string> tokens;        // Lista de palavras após processamento
};

#endif // MANCHETE_HPP
