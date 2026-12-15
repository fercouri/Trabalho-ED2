#include "compressao.h"
#include <iostream>
#include <fstream>
#include <vector>
#include <random>
#include <chrono>
#include <iomanip>
#include <stdexcept>

// Variável interna do módulo para armazenar o diretório passado no argv[1]
static std::string diretorioBase = "./";

static std::string montarCaminho(const std::string& arquivo) {
    if (diretorioBase.empty()) return arquivo;
    char ultimo = diretorioBase.back();
    if (ultimo == '/' || ultimo == '\\') {
        return diretorioBase + arquivo;
    }
    return diretorioBase + "/" + arquivo;
}

static bool arquivoExiste(const std::string& caminho) {
    std::ifstream f(caminho, std::ios::binary);
    return f.good();
}

void configurarDiretorio(const std::string& caminho) {
    diretorioBase = caminho;
}

// Lê os registros de medquad.csv (respeitando campos entre aspas com quebras de linha)
static std::vector<std::string> carregarRegistrosCSV(const std::string& caminhoCSV) {
    std::ifstream arquivo(caminhoCSV);
    if (!arquivo.is_open()) {
        throw std::runtime_error("Nao foi possivel abrir: " + caminhoCSV);
    }

    std::vector<std::string> registros;
    std::string linha, registroAtual;
    bool dentroAspas = false;
    bool cabecalhoLido = false;

    while (std::getline(arquivo, linha)) {
        for (size_t i = 0; i < linha.size(); ++i) {
            if (linha[i] == '"') {
                if (dentroAspas && i + 1 < linha.size() && linha[i + 1] == '"') {
                    ++i; // aspas escapadas ""
                } else {
                    dentroAspas = !dentroAspas;
                }
            }
        }

        if (!registroAtual.empty()) registroAtual += "\n";
        registroAtual += linha;

        if (!dentroAspas) {
            if (!cabecalhoLido) {
                cabecalhoLido = true; // descarta a primeira linha (cabeçalho do CSV)
            } else if (!registroAtual.empty()) {
                registros.push_back(registroAtual);
            }
            registroAtual.clear();
        }
    }
    return registros;
}

void prepararDados(int N, bool forcarNovoSorteio) {
    std::string caminhoTxt = montarCaminho("medquad.txt");
    std::string caminhoCSV = montarCaminho("medquad.csv");

    if (!forcarNovoSorteio && arquivoExiste(caminhoTxt)) {
        return;
    }

    std::vector<std::string> registros = carregarRegistrosCSV(caminhoCSV);
    if (registros.empty()) {
        throw std::runtime_error("Nenhum registro encontrado em medquad.csv.");
    }

    if (N > static_cast<int>(registros.size())) {
        N = static_cast<int>(registros.size());
    }

    // Embaralha e seleciona N registros aleatórios
    unsigned seed = static_cast<unsigned>(
        std::chrono::system_clock::now().time_since_epoch().count()
    );
    std::mt19937 gen(seed);

    for (size_t i = registros.size() - 1; i > 0; --i) {
        std::uniform_int_distribution<size_t> dist(0, i);
        std::swap(registros[i], registros[dist(gen)]);
    }

    std::ofstream out(caminhoTxt, std::ios::binary);
    if (!out.is_open()) {
        throw std::runtime_error("Erro ao criar " + caminhoTxt);
    }

    for (int i = 0; i < N; ++i) {
        out << registros[i];
        if (i + 1 < N) out << "\n";
    }
}

// ============================================================================
// ETAPA 1: COMPRESSÃO E DESCOMPRESSÃO (IMPLEMENTAR HUFFMAN E LZW AQUI)
// ============================================================================

std::string comprime(std::string str, int metodo) {
    if (metodo == 0) {
        // TODO: Implementar compressão de Huffman
        return str;
    } else if (metodo == 1) {
        // TODO: Implementar compressão LZW
        return str;
    }
    throw std::invalid_argument("Metodo invalido. Use 0 (Huffman) ou 1 (LZW).");
}

std::string descomprime(std::string str, int metodo) {
    if (metodo == 0) {
        // TODO: Implementar descompressão de Huffman
        return str;
    } else if (metodo == 1) {
        // TODO: Implementar descompressão LZW
        return str;
    }
    throw std::invalid_argument("Metodo invalido. Use 0 (Huffman) ou 1 (LZW).");
}

void comprime(int metodo) {
    std::string caminhoEntrada = montarCaminho("medquad.txt");
    if (!arquivoExiste(caminhoEntrada)) {
        caminhoEntrada = montarCaminho("medquad.csv");
    }

    std::ifstream in(caminhoEntrada, std::ios::binary);
    if (!in.is_open()) {
        throw std::runtime_error("Arquivo de entrada nao encontrado: " + caminhoEntrada);
    }

    std::string conteudo((std::istreambuf_iterator<char>(in)),
                          std::istreambuf_iterator<char>());
    in.close();

    std::string comprimido = comprime(conteudo, metodo);

    std::string caminhoBin = montarCaminho("medquadComp.bin");
    std::ofstream out(caminhoBin, std::ios::binary);
    if (!out.is_open()) {
        throw std::runtime_error("Erro ao salvar " + caminhoBin);
    }

    // Grava o método usado no 1º byte para segurança e depois os bytes comprimidos
    char tagMetodo = static_cast<char>(metodo);
    out.write(&tagMetodo, 1);
    out.write(comprimido.data(), static_cast<std::streamsize>(comprimido.size()));
}

void descomprime(int metodo) {
    std::string caminhoBin = montarCaminho("medquadComp.bin");
    std::ifstream in(caminhoBin, std::ios::binary);
    if (!in.is_open()) {
        throw std::runtime_error("Arquivo binario nao encontrado: " + caminhoBin);
    }

    char tagMetodo = 0;
    in.read(&tagMetodo, 1);

    std::string dadosComprimidos((std::istreambuf_iterator<char>(in)),
                                 std::istreambuf_iterator<char>());
    in.close();

    std::string descomprimido = descomprime(dadosComprimidos, metodo);

    std::string caminhoDesc = montarCaminho("medquadDesc.txt");
    std::ofstream out(caminhoDesc, std::ios::binary);
    if (!out.is_open()) {
        throw std::runtime_error("Erro ao salvar " + caminhoDesc);
    }
    out.write(descomprimido.data(), static_cast<std::streamsize>(descomprimido.size()));
}

// ============================================================================
// ETAPA 2: ANÁLISE DE DESEMPENHO (M >= 3 EXECUÇÕES)
// ============================================================================

void analisarDesempenho(int N, int M) {
    if (M < 3) M = 3;

    std::string caminhoSaida = montarCaminho("saida.txt");
    std::ofstream out(caminhoSaida);
    if (!out.is_open()) {
        throw std::runtime_error("Erro ao criar " + caminhoSaida);
    }

    out << std::fixed << std::setprecision(4);
    out << "=== ANALISE DE DESEMPENHO (N = " << N << ", M = " << M << ") ===\n\n";

    for (int metodo = 0; metodo <= 1; ++metodo) {
        std::string nomeMetodo = (metodo == 0) ? "Huffman" : "LZW";
        out << "Metodo: " << nomeMetodo << "\n";

        double somaTaxas = 0.0;
        double somaTempoComp = 0.0;
        double somaTempoDesc = 0.0;

        for (int exec = 1; exec <= M; ++exec) {
            prepararDados(N, true); // gera nova amostra aleatória de N registros

            std::ifstream fOrig(montarCaminho("medquad.txt"), std::ios::binary | std::ios::ate);
            size_t tamOriginal = static_cast<size_t>(fOrig.tellg());
            fOrig.close();

            auto t0 = std::chrono::high_resolution_clock::now();
            comprime(metodo);
            auto t1 = std::chrono::high_resolution_clock::now();
            descomprime(metodo);
            auto t2 = std::chrono::high_resolution_clock::now();

            std::ifstream fComp(montarCaminho("medquadComp.bin"), std::ios::binary | std::ios::ate);
            size_t tamComprimido = static_cast<size_t>(fComp.tellg());
            fComp.close();

            double taxaCompressao = (tamOriginal > 0)
                ? (1.0 - (static_cast<double>(tamComprimido) / tamOriginal)) * 100.0
                : 0.0;
            double tempoCompMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
            double tempoDescMs = std::chrono::duration<double, std::milli>(t2 - t1).count();

            somaTaxas += taxaCompressao;
            somaTempoComp += tempoCompMs;
            somaTempoDesc += tempoDescMs;

            out << "  Execucao " << exec << ": "
                << "Original = " << tamOriginal << " B | "
                << "Comprimido = " << tamComprimido << " B | "
                << "Taxa = " << taxaCompressao << "% | "
                << "Tempo Comp = " << tempoCompMs << " ms | "
                << "Tempo Desc = " << tempoDescMs << " ms\n";
        }

        out << "  Media (" << nomeMetodo << "): "
            << "Taxa = " << (somaTaxas / M) << "% | "
            << "Tempo Comp = " << (somaTempoComp / M) << " ms | "
            << "Tempo Desc = " << (somaTempoDesc / M) << " ms\n\n";
    }

    std::cout << "Resultados salvos em: " << caminhoSaida << "\n";
}