#ifndef MANCHETE_HPP
#define MANCHETE_HPP

#include <vector>
#include <string>

struct Manchete {
    int id;                                 // Identificador único (ex: linha no arquivo)
    std::vector<std::string> tokens;        // Lista de palavras após processamento
};

#endif // MANCHETE_HPP
