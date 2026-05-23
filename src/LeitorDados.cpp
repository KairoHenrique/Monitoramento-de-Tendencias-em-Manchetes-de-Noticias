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

    std::string linha;
    int idAtual = 1;

    // Ignora o cabeçalho se houver (opcional, mas comum em CSV)
    // Se a primeira linha for dados reais, remova o if abaixo ou ajuste conforme a base do Kaggle.
    // A base A Million News Headlines tem cabeçalho "publish_date,headline_text".
    // Vamos tentar ler a primeira linha como cabeçalho se ela conter "publish_date".
    if (std::getline(arquivo, linha)) {
        if (linha.find("publish_date") == std::string::npos) {
            // Não é cabeçalho, então processa
            Manchete m;
            m.id = idAtual++;
            m.tokens = ProcessadorTexto::processar(linha);
            manchetes.push_back(m);
        }
    }

    while (std::getline(arquivo, linha)) {
        Manchete m;
        m.id = idAtual++;
        m.tokens = ProcessadorTexto::processar(linha);
        manchetes.push_back(m);
        
        // A string `linha` original será sobreescrita na próxima iteração,
        // garantindo que não ocupemos memória com o texto bruto.
    }

    arquivo.close();
    return manchetes;
}
