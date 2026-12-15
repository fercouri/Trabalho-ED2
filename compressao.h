#ifndef COMPRESSAO_H
#define COMPRESSAO_H

#include <string>

// Configura o diretório base passado via linha de comando
void configurarDiretorio(const std::string& caminho);

// Etapa 0: Verifica se os arquivos existem ou gera medquad.txt com N registros aleatórios
void prepararDados(int N, bool forcarNovoSorteio = false);

// Funções obrigatórias da Etapa 1 (0 = Huffman, 1 = LZW)
std::string comprime(std::string str, int metodo);
std::string descomprime(std::string str, int metodo);
void comprime(int metodo);
void descomprime(int metodo);

// Etapa 2: Executa M >= 3 vezes e salva resultados e médias em saida.txt
void analisarDesempenho(int N, int M = 3);

#endif