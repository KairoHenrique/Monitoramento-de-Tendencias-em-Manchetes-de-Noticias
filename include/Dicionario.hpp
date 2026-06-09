#ifndef DICIONARIO_HPP
#define DICIONARIO_HPP

#include "Manchete.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// Helpers FNV-1a (64 bits) compartilhados entre o dicionario e o
// tokenizador, garantindo a MESMA funcao de hash nos dois lugares.
// Manter as constantes em um unico ponto evita divergencia silenciosa
// (se o tokenizador calculasse o hash de forma diferente, a busca falharia).
namespace fnv {
constexpr std::uint64_t OFFSET_BASIS = 1469598103934665603ULL;
constexpr std::uint64_t PRIME = 1099511628211ULL;

// Funde um byte ja normalizado no acumulador FNV-1a (xor-then-multiply).
inline std::uint64_t fold(std::uint64_t hash, unsigned char byte) {
    hash ^= byte;
    hash *= PRIME;
    return hash;
}

// Hash completo de uma sequencia de bytes.
inline std::uint64_t hash(std::string_view dados) {
    std::uint64_t h = OFFSET_BASIS;
    for (unsigned char caractere : dados) {
        h = fold(h, caractere);
    }
    return h;
}
} // namespace fnv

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

    // Variante que recebe o hash FNV-1a JA calculado (ex.: durante a
    // tokenizacao ou reaproveitado no merge), evitando recomputa-lo.
    WordId obterOuInserir(std::string_view palavra, std::uint64_t hash);

    // Retorna o ID da palavra ou ID_INVALIDO se ausente (somente leitura).
    WordId obter(std::string_view palavra) const;

    // Resolve um ID de volta para a palavra original.
    const std::string& palavra(WordId id) const { return palavras_[id]; }

    // Hash FNV-1a memorizado de um ID (reaproveitado no merge entre threads).
    std::uint64_t hashDe(WordId id) const { return hashes_[id]; }

    // Pre-aloca capacidade para ~numEntradas palavras mantendo carga < 0.7.
    void reservar(std::size_t numEntradas);

    std::size_t tamanho() const { return palavras_.size(); }

private:
    void redimensionar(std::size_t novaCapacidade);

    std::size_t mascara_;                 // capacidade - 1 (capacidade e potencia de 2)
    std::vector<WordId> baldes_;          // slot -> WordId (ID_INVALIDO se vazio)
    std::vector<std::string> palavras_;   // WordId -> palavra
    std::vector<std::uint64_t> hashes_;   // WordId -> hash (evita recomputar/comparar)
};

#endif // DICIONARIO_HPP
