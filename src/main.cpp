#include "AnalisadorFrequencia.hpp"
#include "AnalisadorSimilaridade.hpp"
#include "LeitorDados.hpp"
#include "LeitorIndices.hpp"
#include <algorithm>
#include <chrono>
#include <iostream>

int main(int argc, char *argv[]) {
  std::string caminhoCorpus = "data/input.csv";
  std::string caminhoConsultas = "data/input.dat";
  std::string caminhoSaida = "results/output.dat";

  if (argc > 1) {
    caminhoCorpus = argv[1];
  }
  if (argc > 2) {
    caminhoConsultas = argv[2];
  }
  if (argc > 3) {
    caminhoSaida = argv[3];
  }

  std::cout << "============================================" << std::endl;
  std::cout << " Monitoramento de Tendencias em Manchetes" << std::endl;
  std::cout << " (leitura por indice - conforme PDF)" << std::endl;
  std::cout << "============================================" << std::endl;
  std::cout << "Corpus:    " << caminhoCorpus << std::endl;
  std::cout << "Indices:   " << caminhoConsultas << std::endl;
  std::cout << "Saida:     " << caminhoSaida << std::endl;
  std::cout << std::endl;

  auto inicioTotal = std::chrono::high_resolution_clock::now();

  // ==========================================
  // ETAPA 1: Leitura e pre-processamento
  // ==========================================
  std::cout << "[1/4] Lendo e pre-processando manchetes..." << std::endl;

  auto inicioEtapa1 = std::chrono::high_resolution_clock::now();

  LeitorDados::Resultado leitura = LeitorDados::lerManchetes(caminhoCorpus);
  CorpusManchetes &corpus = leitura.corpus;
  Dicionario &dicionario = leitura.dicionario;

  auto fimEtapa1 = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double> duracaoEtapa1 = fimEtapa1 - inicioEtapa1;

  if (corpus.empty()) {
    std::cerr << "Nenhuma manchete processada. Verifique se o arquivo existe e "
                 "esta preenchido."
              << std::endl;
    return 1;
  }

  std::cout << "  Concluido em " << duracaoEtapa1.count() << " segundos."
            << std::endl;
  std::cout << "  Total de manchetes validas: " << corpus.size()
            << std::endl;
  std::cout << "  Palavras unicas (dicionario): " << dicionario.tamanho()
            << std::endl;
  std::cout << std::endl;

  // ==========================================
  // Amostragem para verificacao de corretude
  // ==========================================
  std::cout << "--- Amostragem de manchetes processadas ---" << std::endl;

  size_t amostras = std::min(corpus.size(), static_cast<size_t>(3));
  for (size_t i = 0; i < amostras; ++i) {
    std::cout << "  ID " << corpus[i].id << ": ";
    for (const WordId token : corpus.tokens(i)) {
      std::cout << "[" << dicionario.palavra(token) << "] ";
    }
    std::cout << std::endl;
  }

  if (corpus.size() > 3) {
    std::cout << "  ..." << std::endl;
    const auto &ultima = corpus.back();
    std::cout << "  ID " << ultima.id << ": ";
    for (const WordId token : corpus.tokens(corpus.size() - 1)) {
      std::cout << "[" << dicionario.palavra(token) << "] ";
    }
    std::cout << std::endl;
  }

  size_t totalTokens = corpus.totalTokens();
  double mediaTokens = static_cast<double>(totalTokens) / corpus.size();

  std::cout << std::endl;
  std::cout << "--- Estatisticas ---" << std::endl;
  std::cout << "  Total de tokens: " << totalTokens << std::endl;
  std::cout << "  Media de tokens por manchete: " << mediaTokens << std::endl;
  std::cout << "============================================" << std::endl;

  // ==========================================
  // ETAPA 2: Analise de frequencias
  // ==========================================
  std::cout << "[2/4] Analisando frequencias por janelas temporais..."
            << std::endl;

  auto inicioEtapa2 = std::chrono::high_resolution_clock::now();

  AnalisadorFrequencia::ResultadoAnalise resultado =
      AnalisadorFrequencia::analisar(corpus, dicionario);

  auto fimEtapa2 = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double> duracaoEtapa2 = fimEtapa2 - inicioEtapa2;
  std::cout << "  Concluido em " << duracaoEtapa2.count() << " segundos."
            << std::endl;

  // ==========================================
  // ETAPA 3: Construcao do indice invertido
  // ==========================================
  std::cout << "[3/4] Construindo indice invertido..." << std::endl;

  auto inicioEtapa3 = std::chrono::high_resolution_clock::now();

  AnalisadorSimilaridade analisador(corpus, dicionario);

  auto fimEtapa3 = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double> duracaoEtapa3 = fimEtapa3 - inicioEtapa3;
  std::cout << "  Concluido em " << duracaoEtapa3.count() << " segundos."
            << std::endl;

  // ==========================================
  // ETAPA 4: Analise de similaridade por indice
  // ==========================================
  std::cout << "[4/4] Analise de similaridade por indice..." << std::endl;

  auto inicioEtapa4 = std::chrono::high_resolution_clock::now();

  const std::vector<int> indicesAlvo = LeitorIndices::ler(caminhoConsultas);
  if (indicesAlvo.empty()) {
    std::cerr << "Nenhum indice de consulta encontrado em: "
              << caminhoConsultas << std::endl;
    return 1;
  }

  std::cout << "  Indices carregados: " << indicesAlvo.size() << std::endl;

  const std::vector<AnalisadorSimilaridade::ResultadoConsulta> resultados =
      analisador.analisarPorIndices(corpus, dicionario, indicesAlvo,
                                    resultado.topEmergentes);
  AnalisadorSimilaridade::salvarOutputDat(caminhoSaida, corpus, dicionario,
                                          resultados);

  auto fimEtapa4 = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double> duracaoEtapa4 = fimEtapa4 - inicioEtapa4;
  std::cout << "  Concluido em " << duracaoEtapa4.count() << " segundos."
            << std::endl;

  // ==========================================
  // Tempo total
  // ==========================================
  auto fimTotal = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double> duracaoTotal = fimTotal - inicioTotal;

  std::cout << "\n============================================" << std::endl;
  std::cout << " Resumo de Tempos" << std::endl;
  std::cout << "============================================" << std::endl;
  std::cout << "  Etapa 1 - Leitura/Pre-processamento: " << duracaoEtapa1.count() << "s" << std::endl;
  std::cout << "  Etapa 2 - Analise de frequencias:     " << duracaoEtapa2.count() << "s" << std::endl;
  std::cout << "  Etapa 3 - Indice invertido:           " << duracaoEtapa3.count() << "s" << std::endl;
  std::cout << "  Etapa 4 - Analise de similaridade:    " << duracaoEtapa4.count() << "s" << std::endl;
  std::cout << "  ----------------------------------------" << std::endl;
  std::cout << "  TEMPO TOTAL:                          " << duracaoTotal.count() << "s" << std::endl;
  std::cout << "============================================" << std::endl;

  return 0;
}
