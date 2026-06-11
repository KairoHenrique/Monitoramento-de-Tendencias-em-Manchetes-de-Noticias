#include "LeitorConsultas.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>

bool LeitorConsultas::ehSeparador(const std::string& linha) {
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

std::string LeitorConsultas::trim(const std::string& texto) {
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

std::vector<std::string> LeitorConsultas::ler(const std::string& caminhoArquivo) {
    std::ifstream entrada(caminhoArquivo);
    if (!entrada.is_open()) {
        std::cerr << "Erro ao abrir arquivo de consultas: " << caminhoArquivo << std::endl;
        return {};
    }

    std::vector<std::string> linhas;
    std::string linha;
    while (std::getline(entrada, linha)) {
        linhas.push_back(linha);
    }

    const bool temSeparador =
        std::any_of(linhas.begin(), linhas.end(),
                    [](const std::string& l) { return ehSeparador(l); });

    std::vector<std::string> consultas;

    if (temSeparador) {
        std::string bloco;
        for (const std::string& atual : linhas) {
            if (ehSeparador(atual)) {
                const std::string manchete = trim(bloco);
                if (!manchete.empty()) {
                    consultas.push_back(manchete);
                }
                bloco.clear();
                continue;
            }

            const std::string trecho = trim(atual);
            if (trecho.empty()) {
                continue;
            }
            if (!bloco.empty()) {
                bloco.push_back(' ');
            }
            bloco += trecho;
        }

        const std::string ultimo = trim(bloco);
        if (!ultimo.empty()) {
            consultas.push_back(ultimo);
        }
    } else {
        for (const std::string& atual : linhas) {
            const std::string manchete = trim(atual);
            if (!manchete.empty()) {
                consultas.push_back(manchete);
            }
        }
    }

    return consultas;
}
