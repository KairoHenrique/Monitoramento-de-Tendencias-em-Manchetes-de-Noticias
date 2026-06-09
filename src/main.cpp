#include "AnalisadorFrequencia.hpp"
#include "AnalisadorSimilaridade.hpp"
#include "LeitorDados.hpp"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <memory>
#include <thread>

// Indice (posicao no vetor) da manchete alvo para analise de similaridade
const int INDICE_ALVO = 201;

int main(int argc, char *argv[]) {
  std::string caminhoArquivo = "data/input.csv";
  if (argc > 1) {
    caminhoArquivo = argv[1];
  }

  std::cout << "============================================" << std::endl;
  std::cout << " Monitoramento de Tendencias em Manchetes" << std::endl;
  std::cout << "============================================" << std::endl;
  std::cout << "Arquivo: " << caminhoArquivo << std::endl;
  std::cout << std::endl;

  auto inicioTotal = std::chrono::high_resolution_clock::now();

  // ==========================================
  // ETAPA 1: Leitura e pre-processamento
  // ==========================================
  std::cout << "[1/4] Lendo e pre-processando manchetes..." << std::endl;

  auto inicioEtapa1 = std::chrono::high_resolution_clock::now();

  LeitorDados::Resultado leitura = LeitorDados::lerManchetes(caminhoArquivo);
  CorpusManchetes &corpus = leitura.corpus;
  const Dicionario &dicionario = leitura.dicionario;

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
  // ETAPAS 2 e 3 em PARALELO (otimizacao #1)
  // Frequencias e indice invertido sao independentes entre si: ambas
  // apenas LEEM 'corpus' e 'dicionario'. Rodam em duas threads e o tempo
  // do bloco passa a ser ~max(Etapa2, Etapa3) em vez da soma.
  // ==========================================
  std::cout << "[2-3/4] Frequencias + indice invertido (paralelo)..."
            << std::endl;

  AnalisadorFrequencia::ResultadoAnalise resultado;
  std::unique_ptr<AnalisadorSimilaridade> analisadorPtr;
  double duracaoEtapa2 = 0.0;
  double duracaoEtapa3 = 0.0;

  auto inicioParalelo = std::chrono::high_resolution_clock::now();

  std::thread threadFrequencia([&]() {
    auto ini = std::chrono::high_resolution_clock::now();
    resultado = AnalisadorFrequencia::analisar(corpus, dicionario);
    duracaoEtapa2 = std::chrono::duration<double>(
                        std::chrono::high_resolution_clock::now() - ini)
                        .count();
  });

  std::thread threadIndice([&]() {
    auto ini = std::chrono::high_resolution_clock::now();
    analisadorPtr = std::make_unique<AnalisadorSimilaridade>(corpus, dicionario);
    duracaoEtapa3 = std::chrono::duration<double>(
                        std::chrono::high_resolution_clock::now() - ini)
                        .count();
  });

  threadFrequencia.join();
  threadIndice.join();

  AnalisadorSimilaridade &analisador = *analisadorPtr;

  auto fimParalelo = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double> duracaoParalelo = fimParalelo - inicioParalelo;
  std::cout << "  Etapa 2 (frequencias):    " << duracaoEtapa2 << "s" << std::endl;
  std::cout << "  Etapa 3 (indice):         " << duracaoEtapa3 << "s" << std::endl;
  std::cout << "  Bloco 2+3 (wall):         " << duracaoParalelo.count() << "s"
            << std::endl;

  // ==========================================
  // ETAPA 4: Analise de similaridade
  // ==========================================
  std::cout << "[4/4] Analise de similaridade textual..." << std::endl;

  auto inicioEtapa4 = std::chrono::high_resolution_clock::now();

  analisador.analisar(corpus, resultado.topEmergentes, INDICE_ALVO);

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
  std::cout << "  Etapa 2 - Analise de frequencias:     " << duracaoEtapa2 << "s" << std::endl;
  std::cout << "  Etapa 3 - Indice invertido:           " << duracaoEtapa3 << "s" << std::endl;
  std::cout << "  Bloco 2+3 (paralelo, wall):           " << duracaoParalelo.count() << "s" << std::endl;
  std::cout << "  Etapa 4 - Analise de similaridade:    " << duracaoEtapa4.count() << "s" << std::endl;
  std::cout << "  ----------------------------------------" << std::endl;
  std::cout << "  TEMPO TOTAL:                          " << duracaoTotal.count() << "s" << std::endl;
  std::cout << "============================================" << std::endl;

  return 0;
}
