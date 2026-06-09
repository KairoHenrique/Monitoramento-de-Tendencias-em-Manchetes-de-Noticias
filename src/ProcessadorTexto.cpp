#include "ProcessadorTexto.hpp"

// ==========================================
// Tabela de Lookup estatica pre-computada
// 0  -> caractere descartavel
// ' ' -> separador de tokens
// outro -> letra ja normalizada para minuscula
// ==========================================
std::array<unsigned char, 256> ProcessadorTexto::inicializarTabela() {
    std::array<unsigned char, 256> tabela{};
    tabela.fill(0);

    tabela[static_cast<unsigned char>(' ')] = ' ';
    tabela[static_cast<unsigned char>('\t')] = ' ';

    for (char c = 'a'; c <= 'z'; ++c) {
        tabela[static_cast<unsigned char>(c)] = static_cast<unsigned char>(c);
    }
    for (char c = 'A'; c <= 'Z'; ++c) {
        tabela[static_cast<unsigned char>(c)] =
            static_cast<unsigned char>(c + ('a' - 'A'));
    }
    return tabela;
}

const std::array<unsigned char, 256> ProcessadorTexto::tabelaLookup =
    ProcessadorTexto::inicializarTabela();

// ==========================================
// Extracao da manchete (tudo apos a primeira virgula)
// ==========================================
std::string_view ProcessadorTexto::extrairManchete(std::string_view linhaCSV) {
    const auto pos = linhaCSV.find(',');
    if (pos == std::string_view::npos || pos + 1 >= linhaCSV.size()) {
        return {};
    }
    return linhaCSV.substr(pos + 1);
}

// ==========================================
// Tokenizacao + conversao direta para WordId
// ==========================================
void ProcessadorTexto::processar(std::string_view texto, Dicionario& dicionario,
                                 std::vector<WordId>& saida) {
    // Buffer reutilizado por thread para montar o token normalizado,
    // evitando alocacao na heap a cada palavra (hot path).
    thread_local std::string buffer;

    const char* dados = texto.data();
    const std::size_t tamanho = texto.size();
    std::size_t i = 0;

    while (i < tamanho) {
        // Pula separadores e caracteres descartaveis ate o inicio de um token.
        while (i < tamanho) {
            const unsigned char mapeado = tabelaLookup[static_cast<unsigned char>(dados[i])];
            if (mapeado != 0 && mapeado != ' ') {
                break;
            }
            ++i;
        }
        if (i >= tamanho) {
            break;
        }

        buffer.clear();
        // Calcula o hash FNV-1a JUNTO com a normalizacao, byte a byte.
        // Assim o dicionario nao precisa varrer a palavra de novo so para
        // hashear (otimizacao #2): o custo do hash some no scan do token.
        std::uint64_t hash = fnv::OFFSET_BASIS;
        while (i < tamanho) {
            const unsigned char mapeado = tabelaLookup[static_cast<unsigned char>(dados[i])];
            if (mapeado == ' ') {
                break; // fim do token
            }
            if (mapeado == 0) {
                ++i;   // descartavel no meio da palavra: ignora sem quebrar
                continue;
            }
            buffer.push_back(static_cast<char>(mapeado));
            hash = fnv::fold(hash, mapeado);
            ++i;
        }

        // Restricao de comprimento: descarta tokens com <= 3 caracteres.
        if (buffer.size() > 3) {
            saida.push_back(dicionario.obterOuInserir(buffer, hash));
        }
    }
}
