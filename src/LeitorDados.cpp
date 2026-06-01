#include "LeitorDados.hpp"
#include "ProcessadorTexto.hpp"
#include <fstream>
#include <iostream>

std::vector<Manchete> LeitorDados::lerManchetes(const std::string& caminhoArquivo) {
    std::vector<Manchete> manchetes;

    std::ifstream arquivo(caminhoArquivo);

    if (!arquivo.is_open()) {
        std::cerr << "Erro ao abrir o arquivo: " << caminhoArquivo << std::endl;
        return manchetes;
    }

    // Pré-aloca capacidade estimada para evitar realocações
    // A base "A Million News Headlines" tem ~1.2 milhão de linhas
    manchetes.reserve(1200000);

    std::string linha;
    linha.reserve(256); // Pré-aloca buffer de leitura

    int idAtual = 0;

    // Processa a primeira linha para detectar e pular o cabeçalho
    if (std::getline(arquivo, linha)) {
        // Se a primeira linha contém "publish_date", é cabeçalho — ignora
        if (linha.find("publish_date") == std::string::npos) {
            // Não é cabeçalho, processa como dados
            std::string textoManchete = ProcessadorTexto::extrairManchete(linha);
            if (!textoManchete.empty()) {
                std::vector<std::string> tokens = ProcessadorTexto::processar(textoManchete);
                if (!tokens.empty()) {
                    Manchete m;
                    m.id = idAtual;
                    m.tokens = std::move(tokens);
                    manchetes.push_back(std::move(m));
                }
            }
            ++idAtual;
        }
    }

    // Processa o restante das linhas
    while (std::getline(arquivo, linha)) {
        // Extrai apenas o texto da manchete (ignora publish_date)
        std::string textoManchete = ProcessadorTexto::extrairManchete(linha);

        if (!textoManchete.empty()) {
            std::vector<std::string> tokens = ProcessadorTexto::processar(textoManchete);

            // Só armazena manchetes que resultam em ao menos 1 token válido
            if (!tokens.empty()) {
                Manchete m;
                m.id = idAtual;
                m.tokens = std::move(tokens);
                manchetes.push_back(std::move(m));
            }
        }

        ++idAtual;

        // A string `linha` será reescrita na próxima iteração,
        // garantindo que não ocupemos memória com o texto bruto.
    }

    arquivo.close();

    // Reduz capacidade extra do vetor para economizar memória
    manchetes.shrink_to_fit();

    return manchetes;
}
