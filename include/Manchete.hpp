#ifndef MANCHETE_HPP
#define MANCHETE_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

using WordId = std::uint32_t;

// Metadados de uma manchete: id + faixa no buffer flat de tokens.
struct Manchete {
    int id;
    std::uint32_t offset;
    std::uint32_t tamanho;
    std::uint64_t offsetArquivo = 0; // posicao (seek) da linha no CSV original
};

// Armazenamento SoA: um unico buffer contiguo de tokens + cabecalhos por manchete.
class CorpusManchetes {
public:
    struct Span {
        const WordId* ptr;
        std::size_t len;

        const WordId* begin() const { return ptr; }
        const WordId* end() const { return ptr + len; }
        std::size_t size() const { return len; }
    };

    void reservar(std::size_t numManchetes, std::size_t numTokens);

    void adicionar(int id, const WordId* inicio, const WordId* fim,
                   std::uint64_t offsetArquivo = 0);
    void adicionar(int id, const std::vector<WordId>& tokens,
                   std::uint64_t offsetArquivo = 0);

    // Insere manchete remapeando IDs locais -> globais (merge entre threads).
    void adicionarRemapeado(int id, Span tokens, const WordId* remap,
                            std::uint64_t offsetArquivo);

    std::size_t size() const { return manchetes_.size(); }
    bool empty() const { return manchetes_.empty(); }

    const Manchete& operator[](std::size_t indice) const { return manchetes_[indice]; }
    Manchete& operator[](std::size_t indice) { return manchetes_[indice]; }

    const Manchete& back() const { return manchetes_.back(); }
    std::size_t totalTokens() const { return tokensFlat_.size(); }

    const std::vector<WordId>& tokensFlat() const { return tokensFlat_; }

    Span tokens(std::size_t indice) const {
        const Manchete& m = manchetes_[indice];
        return {tokensFlat_.data() + m.offset, m.tamanho};
    }

private:
    std::vector<Manchete> manchetes_;
    std::vector<WordId> tokensFlat_;
};

#endif // MANCHETE_HPP
