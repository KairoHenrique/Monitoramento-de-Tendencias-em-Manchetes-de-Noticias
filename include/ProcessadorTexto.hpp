#ifndef PROCESSADOR_TEXTO_HPP
#define PROCESSADOR_TEXTO_HPP

#include <string>
#include <vector>

/**
 * @brief Classe estática responsável pelo processamento e limpeza do texto bruto.
 */
class ProcessadorTexto {
public:
    /**
     * @brief Processa uma linha de texto de acordo com as regras:
     * 1. Minúsculas
     * 2. Remoção de pontuação e números
     * 3. Tokenização
     * 4. Filtragem de tokens <= 3 caracteres
     * 
     * @param linha String original
     * @return std::vector<std::string> Lista de tokens filtrados
     */
    static std::vector<std::string> processar(const std::string& linha);
};

#endif // PROCESSADOR_TEXTO_HPP
