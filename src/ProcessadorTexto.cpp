#include "ProcessadorTexto.hpp"
#include <cctype>
#include <sstream>

std::vector<std::string> ProcessadorTexto::processar(const std::string& linha) {
    std::string limpa;
    limpa.reserve(linha.size());

    // 1. Minúsculas e 2. Remoção de pontuação e números
    for (char c : linha) {
        if (std::isalpha(c)) {
            limpa += std::tolower(c);
        } else if (std::isspace(c)) {
            limpa += ' ';
        }
        // Caracteres que não são letras ou espaços são ignorados
    }

    std::vector<std::string> tokens;
    std::istringstream iss(limpa);
    std::string token;

    // 3. Tokenização e 4. Restrição de Comprimento
    while (iss >> token) {
        if (token.length() > 3) {
            tokens.push_back(token);
        }
    }

    return tokens;
}
