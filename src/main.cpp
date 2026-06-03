#include "LeitorDados.hpp"
#include "AnalisadorFrequencia.hpp"
#include "AnalisadorSimilaridade.hpp"
#include <iostream>
#include <chrono>

// Índice da manchete alvo para análise de similaridade
const int INDICE_ALVO = 0;

int main(int argc, char* argv[]) {
    // Caminho padrão
    std::string caminhoArquivo = "data/input.csv";
    
    // Se passado como argumento, utiliza o fornecido
    if (argc > 1) {
        caminhoArquivo = argv[1];
    }

    std::cout << "============================================" << std::endl;
    std::cout << " Monitoramento de Tendencias em Manchetes" << std::endl;
    std::cout << "============================================" << std::endl;
    std::cout << "Arquivo: " << caminhoArquivo << std::endl;
    std::cout << std::endl;

    // ==========================================
    // ETAPA 1: Leitura e pré-processamento
    // ==========================================
    std::cout << "[1/1] Lendo e pre-processando manchetes..." << std::endl;

    auto inicio = std::chrono::high_resolution_clock::now();

    std::vector<Manchete> manchetes = LeitorDados::lerManchetes(caminhoArquivo);

    auto fim = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> duracao = fim - inicio;

    if (manchetes.empty()) {
        std::cerr << "Nenhuma manchete processada. Verifique se o arquivo existe e esta preenchido." << std::endl;
        return 1;
    }

    std::cout << "  Concluido em " << duracao.count() << " segundos." << std::endl;
    std::cout << "  Total de manchetes validas: " << manchetes.size() << std::endl;
    std::cout << std::endl;

    // ==========================================
    // Amostragem para verificação de corretude
    // ==========================================
    std::cout << "--- Amostragem de manchetes processadas ---" << std::endl;

    // Mostra as 3 primeiras
    size_t amostras = std::min(manchetes.size(), static_cast<size_t>(3));
    for (size_t i = 0; i < amostras; ++i) {
        std::cout << "  ID " << manchetes[i].id << ": ";
        for (const auto& token : manchetes[i].tokens) {
            std::cout << "[" << token << "] ";
        }
        std::cout << std::endl;
    }

    // Mostra a última
    if (manchetes.size() > 3) {
        std::cout << "  ..." << std::endl;
        const auto& ultima = manchetes.back();
        std::cout << "  ID " << ultima.id << ": ";
        for (const auto& token : ultima.tokens) {
            std::cout << "[" << token << "] ";
        }
        std::cout << std::endl;
    }

    // Contagem total de tokens
    size_t totalTokens = 0;
    for (const auto& m : manchetes) {
        totalTokens += m.tokens.size();
    }
    double mediaTokens = static_cast<double>(totalTokens) / manchetes.size();

    std::cout << std::endl;
    std::cout << "--- Estatisticas ---" << std::endl;
    std::cout << "  Total de tokens: " << totalTokens << std::endl;
    std::cout << "  Media de tokens por manchete: " << mediaTokens << std::endl;
    std::cout << "============================================" << std::endl;

    std::cout << "[2/4] Analisando frequencias por janelas temporais..." << std::endl;
    AnalisadorFrequencia::ResultadoAnalise resultado = AnalisadorFrequencia::analisar(manchetes);

    std::cout << "[3/4] Analise de similaridade textual..." << std::endl;
    AnalisadorSimilaridade analisador(manchetes);
    analisador.analisar(manchetes, resultado.topEmergentes, INDICE_ALVO);

    return 0;
}
