#include "Dicionario.hpp"

namespace {

// Garante que a capacidade seja sempre uma potencia de 2 >= 16.
std::size_t proximaPotenciaDe2(std::size_t valor) {
    std::size_t potencia = 16;
    while (potencia < valor) {
        potencia <<= 1;
    }
    return potencia;
}

// FNV-1a 64 bits: rapido e com boa dispersao para strings curtas.
inline std::uint64_t fnv1a(std::string_view dados) {
    std::uint64_t hash = 1469598103934665603ULL;
    for (unsigned char caractere : dados) {
        hash ^= caractere;
        hash *= 1099511628211ULL;
    }
    return hash;
}

} // namespace

Dicionario::Dicionario() : Dicionario(std::size_t(1) << 18) {}

Dicionario::Dicionario(std::size_t capacidadeInicial) {
    std::size_t capacidade = proximaPotenciaDe2(capacidadeInicial);
    mascara_ = capacidade - 1;
    baldes_.assign(capacidade, ID_INVALIDO);
    palavras_.reserve(capacidade / 2);
    hashes_.reserve(capacidade / 2);
}

void Dicionario::redimensionar(std::size_t novaCapacidade) {
    mascara_ = novaCapacidade - 1;
    baldes_.assign(novaCapacidade, ID_INVALIDO);

    // Reinsere apenas os IDs ja existentes usando o hash memorizado.
    for (WordId id = 0; id < static_cast<WordId>(palavras_.size()); ++id) {
        std::size_t slot = hashes_[id] & mascara_;
        while (baldes_[slot] != ID_INVALIDO) {
            slot = (slot + 1) & mascara_;
        }
        baldes_[slot] = id;
    }
}

WordId Dicionario::obterOuInserir(std::string_view palavra) {
    // Mantem o fator de carga abaixo de ~0.7 para preservar o probing rapido.
    if ((palavras_.size() + 1) * 10 >= baldes_.size() * 7) {
        redimensionar(baldes_.size() * 2);
    }

    const std::uint64_t hash = fnv1a(palavra);
    std::size_t slot = hash & mascara_;

    while (baldes_[slot] != ID_INVALIDO) {
        const WordId id = baldes_[slot];
        if (hashes_[id] == hash && std::string_view(palavras_[id]) == palavra) {
            return id;
        }
        slot = (slot + 1) & mascara_;
    }

    const WordId novoId = static_cast<WordId>(palavras_.size());
    palavras_.emplace_back(palavra);
    hashes_.push_back(hash);
    baldes_[slot] = novoId;
    return novoId;
}

WordId Dicionario::obter(std::string_view palavra) const {
    const std::uint64_t hash = fnv1a(palavra);
    std::size_t slot = hash & mascara_;

    while (baldes_[slot] != ID_INVALIDO) {
        const WordId id = baldes_[slot];
        if (hashes_[id] == hash && std::string_view(palavras_[id]) == palavra) {
            return id;
        }
        slot = (slot + 1) & mascara_;
    }
    return ID_INVALIDO;
}
