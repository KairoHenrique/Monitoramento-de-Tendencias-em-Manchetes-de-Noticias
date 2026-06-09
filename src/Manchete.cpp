#include "Manchete.hpp"

void CorpusManchetes::reservar(std::size_t numManchetes, std::size_t numTokens) {
    manchetes_.reserve(numManchetes);
    tokensFlat_.reserve(numTokens);
}

void CorpusManchetes::adicionar(int id, const WordId* inicio, const WordId* fim) {
    const std::size_t count = static_cast<std::size_t>(fim - inicio);
    if (count == 0) {
        return;
    }

    Manchete manchete;
    manchete.id = id;
    manchete.offset = static_cast<std::uint32_t>(tokensFlat_.size());
    manchete.tamanho = static_cast<std::uint32_t>(count);
    tokensFlat_.insert(tokensFlat_.end(), inicio, fim);
    manchetes_.push_back(manchete);
}

void CorpusManchetes::adicionar(int id, const std::vector<WordId>& tokens) {
    adicionar(id, tokens.data(), tokens.data() + tokens.size());
}

void CorpusManchetes::adicionarRemapeado(int id, Span tokens, const WordId* remap) {
    if (tokens.len == 0) {
        return;
    }

    Manchete manchete;
    manchete.id = id;
    manchete.offset = static_cast<std::uint32_t>(tokensFlat_.size());
    manchete.tamanho = static_cast<std::uint32_t>(tokens.len);
    tokensFlat_.reserve(tokensFlat_.size() + tokens.len);
    for (const WordId token : tokens) {
        tokensFlat_.push_back(remap[token]);
    }
    manchetes_.push_back(manchete);
}
