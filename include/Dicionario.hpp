#ifndef DICIONARIO_HPP
#define DICIONARIO_HPP

#include "Manchete.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// Dicionario de palavras: mapeia palavra <-> WordId inteiro.
//
// Implementado como uma hash table customizada com open addressing
// (linear probing) e hashing FNV-1a, atendendo o requisito de
// "Dicionarios" da especificacao de forma mais rapida e enxuta que
// std::unordered_map (sem nos encadeados, melhor localidade de cache).
class Dicionario {
public:
    static constexpr WordId ID_INVALIDO = 0xFFFFFFFFu;

    Dicionario();
    explicit Dicionario(std::size_t capacidadeInicial);

    // Retorna o ID existente da palavra ou cria um novo se inedita.
    WordId obterOuInserir(std::string_view palavra);

    // Retorna o ID da palavra ou ID_INVALIDO se ausente (somente leitura).
    WordId obter(std::string_view palavra) const;

    // Resolve um ID de volta para a palavra original.
    const std::string& palavra(WordId id) const { return palavras_[id]; }

    std::size_t tamanho() const { return palavras_.size(); }

private:
    void redimensionar(std::size_t novaCapacidade);

    std::size_t mascara_;                 // capacidade - 1 (capacidade e potencia de 2)
    std::vector<WordId> baldes_;          // slot -> WordId (ID_INVALIDO se vazio)
    std::vector<std::string> palavras_;   // WordId -> palavra
    std::vector<std::uint64_t> hashes_;   // WordId -> hash (evita recomputar/comparar)
};

#endif // DICIONARIO_HPP
