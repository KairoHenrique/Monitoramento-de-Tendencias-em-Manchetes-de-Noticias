#include "AnalisadorFrequencia.hpp"
#include "AnalisadorSimilaridade.hpp"
#include "LeitorDados.hpp"
#include "LeitorIndices.hpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <string>

int main(int argc, char *argv[]) {
  std::string caminhoCorpus;
  std::string caminhoConsultas;
  std::string caminhoSaida = "results/output.dat";

  for (const auto &entrada : std::filesystem::directory_iterator("data")) {
    if (!entrada.is_regular_file())
      continue;
    const auto ext = entrada.path().extension().string();
    if (ext == ".csv" && caminhoCorpus.empty())
      caminhoCorpus = entrada.path().string();
    else if (ext == ".dat" && caminhoConsultas.empty())
      caminhoConsultas = entrada.path().string();
  }

  if (argc > 1)
    caminhoCorpus = argv[1];
  if (argc > 2)
    caminhoConsultas = argv[2];
  if (argc > 3)
    caminhoSaida = argv[3];

  auto inicioTotal = std::chrono::high_resolution_clock::now();

  auto inicio = std::chrono::high_resolution_clock::now();
  LeitorDados::Resultado leitura = LeitorDados::lerManchetes(caminhoCorpus);
  CorpusManchetes &corpus = leitura.corpus;
  Dicionario &dicionario = leitura.dicionario;
  if (corpus.empty()) {
    std::cerr << "Nenhuma manchete processada." << std::endl;
    return 1;
  }
  auto fim = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double> d1 = fim - inicio;

  inicio = std::chrono::high_resolution_clock::now();
  AnalisadorFrequencia::ResultadoAnalise resultado =
      AnalisadorFrequencia::analisar(corpus, dicionario);
  fim = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double> d2 = fim - inicio;

  inicio = std::chrono::high_resolution_clock::now();
  AnalisadorSimilaridade analisador(corpus, dicionario);
  fim = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double> d3 = fim - inicio;

  inicio = std::chrono::high_resolution_clock::now();
  const std::vector<std::string> consultas = LeitorIndices::ler(caminhoConsultas);
  if (consultas.empty()) {
    std::cerr << "Nenhuma consulta em: " << caminhoConsultas << std::endl;
    return 1;
  }
  const std::vector<AnalisadorSimilaridade::ResultadoConsulta> resultados =
      analisador.analisarPorTextos(corpus, dicionario, consultas,
                                   resultado.topEmergentes);
  AnalisadorSimilaridade::salvarOutputDat(caminhoSaida, caminhoCorpus, corpus,
                                          dicionario, resultados);
  fim = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double> d4 = fim - inicio;

  auto fimTotal = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double> total = fimTotal - inicioTotal;

  std::cout << "============================================" << '\n';
  std::cout << " Resumo de Tempos" << '\n';
  std::cout << "============================================" << '\n';
  std::cout << "  Etapa 1 - Leitura/Pre-processamento: " << d1.count() << "s" << '\n';
  std::cout << "  Etapa 2 - Analise de frequencias:     " << d2.count() << "s" << '\n';
  std::cout << "  Etapa 3 - Indice invertido:           " << d3.count() << "s" << '\n';
  std::cout << "  Etapa 4 - Analise de similaridade:    " << d4.count() << "s" << '\n';
  std::cout << "  ----------------------------------------" << '\n';
  std::cout << "  TEMPO TOTAL:                          " << total.count() << "s" << '\n';
  std::cout << "============================================" << '\n';
  std::cout << "  Saida: " << caminhoSaida << '\n';

  return 0;
}
