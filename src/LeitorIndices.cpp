#include "LeitorIndices.hpp"
#include <cctype>
#include <fstream>
#include <iostream>

bool LeitorIndices::ehSeparador(const std::string& linha) {
    if (linha.empty()) {
        return false;
    }
    bool temIgual = false;
    for (const unsigned char c : linha) {
        if (c == '=') {
            temIgual = true;
            continue;
        }
        if (!std::isspace(c)) {
            return false;
        }
    }
    return temIgual;
}

std::string LeitorIndices::trim(const std::string& texto) {
    std::size_t inicio = 0;
    while (inicio < texto.size() &&
           std::isspace(static_cast<unsigned char>(texto[inicio]))) {
        ++inicio;
    }
    std::size_t fim = texto.size();
    while (fim > inicio && std::isspace(static_cast<unsigned char>(texto[fim - 1]))) {
        --fim;
    }
    return texto.substr(inicio, fim - inicio);
}

std::vector<int> LeitorIndices::ler(const std::string& caminhoArquivo) {
    std::ifstream entrada(caminhoArquivo);
    if (!entrada.is_open()) {
        std::cerr << "Erro ao abrir arquivo de indices: " << caminhoArquivo << std::endl;
        return {};
    }

    std::vector<int> indices;
    std::string linha;
    while (std::getline(entrada, linha)) {
        if (ehSeparador(linha)) {
            continue;
        }

        const std::string trecho = trim(linha);
        if (trecho.empty()) {
            continue;
        }

        try {
            const int indice = std::stoi(trecho);
            if (indice >= 0) {
                indices.push_back(indice);
            }
        } catch (const std::exception&) {
            std::cerr << "Linha ignorada (indice invalido): " << trecho << std::endl;
        }
    }

    return indices;
}
