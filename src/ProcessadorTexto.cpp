#include "ProcessadorTexto.hpp"

// ==========================================
// Tabela de Lookup estática pré-computada
// ==========================================

std::array<char, 256> ProcessadorTexto::inicializarTabela() {
    std::array<char, 256> tabela{};

    // Inicializa tudo como 0 (caractere a descartar)
    tabela.fill(0);

    // Espaços e tabs viram ' '
    tabela[static_cast<unsigned char>(' ')]  = ' ';
    tabela[static_cast<unsigned char>('\t')] = ' ';

    // Letras minúsculas mapeiam para si mesmas
    for (char c = 'a'; c <= 'z'; ++c) {
        tabela[static_cast<unsigned char>(c)] = c;
    }

    // Letras maiúsculas mapeiam para minúsculas
    for (char c = 'A'; c <= 'Z'; ++c) {
        tabela[static_cast<unsigned char>(c)] = static_cast<char>(c + ('a' - 'A'));
    }

    return tabela;
}

const std::array<char, 256> ProcessadorTexto::tabelaLookup = ProcessadorTexto::inicializarTabela();

// ==========================================
// Extração da manchete de uma linha CSV
// ==========================================

std::string ProcessadorTexto::extrairManchete(const std::string& linhaCSV) {
    // Formato esperado: "YYYYMMDD,headline text here"
    // Encontra a primeira vírgula e retorna tudo após ela
    auto pos = linhaCSV.find(',');
    if (pos == std::string::npos || pos + 1 >= linhaCSV.size()) {
        return {};
    }
    return linhaCSV.substr(pos + 1);
}

// ==========================================
// Processamento otimizado do texto
// ==========================================

std::vector<std::string> ProcessadorTexto::processar(const std::string& linha) {
    std::vector<std::string> tokens;
    tokens.reserve(8); // Estimativa conservadora para manchetes típicas

    const char* dados = linha.data();
    const size_t tamanho = linha.size();

    size_t i = 0;

    while (i < tamanho) {
        // Pula espaços e caracteres descartáveis entre tokens
        while (i < tamanho) {
            char mapeado = tabelaLookup[static_cast<unsigned char>(dados[i])];
            if (mapeado != 0 && mapeado != ' ') {
                break; // Encontrou início de um token (letra válida)
            }
            ++i;
        }

        if (i >= tamanho) break;

        // Buffer temporário para montar o token em minúsculas
        // Evita alocação na heap para tokens pequenos (SSO cuida disso para std::string)
        std::string token;
        token.reserve(12); // Tamanho médio estimado de um token

        while (i < tamanho) {
            char mapeado = tabelaLookup[static_cast<unsigned char>(dados[i])];
            if (mapeado == ' ' || mapeado == 0) {
                // Se é espaço, é fim do token
                // Se é caractere descartável no meio (ex: hífen, apóstrofo), também separa
                if (mapeado == ' ') break;
                // Caractere descartável no meio de palavra: pula sem quebrar token
                ++i;
                continue;
            }
            token += mapeado;
            ++i;
        }

        // 4. Restrição de comprimento: descartar tokens <= 3 caracteres
        if (token.length() > 3) {
            tokens.push_back(std::move(token));
        }
    }

    return tokens;
}
