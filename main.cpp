#include "compressao.h"
#include <iostream>
#include <fstream>
#include <string>

static bool existeBinario(const std::string& diretorio) {
    std::string caminho = diretorio;
    if (!caminho.empty() && caminho.back() != '/' && caminho.back() != '\\') {
        caminho += "/";
    }
    caminho += "medquadComp.bin";
    std::ifstream f(caminho, std::ios::binary);
    return f.good();
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Uso: " << argv[0] << " <diretorio_arquivos> [N]\n";
        return 1;
    }

    std::string diretorio = argv[1];
    int N = 100; // valor padrão caso N não seja informado na linha de comando
    if (argc >= 3) {
        try {
            N = std::stoi(argv[2]);
        } catch (...) {
            std::cerr << "Valor de N invalido. Usando N = 100.\n";
        }
    }

    configurarDiretorio(diretorio);

    try {
        // Verifica existência dos arquivos binários na pasta; se não existirem, pré-processa (Etapa 0)
        if (!existeBinario(diretorio)) {
            std::cout << "[Etapa 0] Binario nao encontrado. Gerando amostra de " << N << " registros...\n";
            prepararDados(N, false);
        }

        int opcao = -1;
        while (opcao != 0) {
            std::cout << "\n===== MENU - DCC012 COMPRESSAO =====\n";
            std::cout << "Diretorio: " << diretorio << " | N = " << N << "\n";
            std::cout << "1. Gerar nova amostra aleatoria de N registros (Etapa 0)\n";
            std::cout << "2. Comprimir arquivo com Huffman (metodo 0)\n";
            std::cout << "3. Descomprimir arquivo com Huffman (metodo 0)\n";
            std::cout << "4. Comprimir arquivo com LZW (metodo 1)\n";
            std::cout << "5. Descomprimir arquivo com LZW (metodo 1)\n";
            std::cout << "6. Testar compressao/descompressao de string em memoria\n";
            std::cout << "7. Executar analise de desempenho M >= 3 (Etapa 2)\n";
            std::cout << "0. Sair\n";
            std::cout << "Escolha: ";

            if (!(std::cin >> opcao)) break;

            switch (opcao) {
                case 1:
                    std::cout << "Informe N: ";
                    std::cin >> N;
                    prepararDados(N, true);
                    std::cout << "medquad.txt gerado com " << N << " registros.\n";
                    break;
                case 2:
                    comprime(0);
                    std::cout << "Arquivo comprimido (Huffman) salvo em medquadComp.bin.\n";
                    break;
                case 3:
                    descomprime(0);
                    std::cout << "Arquivo descomprimido (Huffman) salvo em medquadDesc.txt.\n";
                    break;
                case 4:
                    comprime(1);
                    std::cout << "Arquivo comprimido (LZW) salvo em medquadComp.bin.\n";
                    break;
                case 5:
                    descomprime(1);
                    std::cout << "Arquivo descomprimido (LZW) salvo em medquadDesc.txt.\n";
                    break;
                case 6: {
                    int m;
                    std::string texto;
                    std::cout << "Metodo (0 = Huffman, 1 = LZW): ";
                    std::cin >> m;
                    std::cin.ignore();
                    std::cout << "Digite a string: ";
                    std::getline(std::cin, texto);
                    std::string comp = comprime(texto, m);
                    std::string desc = descomprime(comp, m);
                    std::cout << "Tamanho original: " << texto.size()
                              << " | Comprimido: " << comp.size() << "\n";
                    std::cout << "Descomprimido: " << desc << "\n";
                    break;
                }
                case 7: {
                    int M;
                    std::cout << "Informe M (minimo 3): ";
                    std::cin >> M;
                    analisarDesempenho(N, M);
                    break;
                }
                case 0:
                    std::cout << "Encerrando...\n";
                    break;
                default:
                    std::cout << "Opcao invalida.\n";
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Erro: " << e.what() << "\n";
        return 1;
    }

    return 0;
}