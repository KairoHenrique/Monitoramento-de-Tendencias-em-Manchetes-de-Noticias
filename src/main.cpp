#include "LeitorDados.hpp"
#include <iostream>
#include <chrono>

int main(int argc, char* argv[]) {
    // Caminho padrão
    std::string caminhoArquivo = "data/input.csv";
    
    // Se passado como argumento, utiliza o fornecido
    if (argc > 1) {
        caminhoArquivo = argv[1];
    }

    std::cout << "Iniciando o processamento do arquivo: " << caminhoArquivo << std::endl;

    auto inicio = std::chrono::high_resolution_clock::now();

    // Ler e processar os dados garantindo as regras de memória
    std::vector<Manchete> manchetes = LeitorDados::lerManchetes(caminhoArquivo);

    auto fim = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> duracao = fim - inicio;

    if (!manchetes.empty()) {
        std::cout << "Processamento concluido em " << duracao.count() << " segundos." << std::endl;
        std::cout << "Total de manchetes processadas: " << manchetes.size() << std::endl;
        
        // Exemplo da primeira manchete para verificação
        std::cout << "Tokens da primeira manchete (ID: " << manchetes[0].id << "): ";
        for (const auto& token : manchetes[0].tokens) {
            std::cout << "[" << token << "] ";
        }
        std::cout << std::endl;
    } else {
        std::cout << "Nenhuma manchete processada. Verifique se o arquivo existe e esta preenchido." << std::endl;
    }

    return 0;
}
