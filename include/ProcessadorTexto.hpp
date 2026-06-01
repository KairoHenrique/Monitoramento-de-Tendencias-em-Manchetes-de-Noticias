#ifndef PROCESSADOR_TEXTO_HPP
#define PROCESSADOR_TEXTO_HPP

#include <string>
#include <vector>
#include <array>

/**
 * @brief Classe estática responsável pelo processamento e limpeza do texto bruto.
 * 
 * Otimizada para alto desempenho com lookup table pré-computada,
 * tokenização in-place sem uso de istringstream, e mínima alocação de memória.
 */
class ProcessadorTexto {
public:
    /**
     * @brief Processa uma linha de texto de acordo com as regras:
     * 1. Normalização de caixa (minúsculas)
     * 2. Remoção de pontuação, caracteres especiais e dígitos
     * 3. Tokenização por espaço em branco
     * 4. Descarte de tokens com 3 ou menos caracteres
     * 
     * @param linha String original (texto da manchete)
     * @return std::vector<std::string> Lista de tokens filtrados
     */
    static std::vector<std::string> processar(const std::string& linha);

    /**
     * @brief Extrai o texto da manchete de uma linha CSV no formato "publish_date,headline_text".
     * Ignora a coluna publish_date e retorna apenas o headline_text.
     * 
     * @param linhaCSV Linha completa do CSV
     * @return std::string Texto da manchete extraído (vazio se a linha for inválida)
     */
    static std::string extrairManchete(const std::string& linhaCSV);

private:
    /**
     * @brief Tabela de lookup pré-computada para classificação e conversão de caracteres.
     * Para cada byte 0-255:
     *   - Se for letra (a-z, A-Z): armazena o valor em minúscula
     *   - Caso contrário: armazena 0 (caractere a descartar) ou ' ' (espaço)
     */
    static const std::array<char, 256> tabelaLookup;

    /**
     * @brief Inicializa a tabela de lookup.
     */
    static std::array<char, 256> inicializarTabela();
};

#endif // PROCESSADOR_TEXTO_HPP
