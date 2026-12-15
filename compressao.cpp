#include "compressao.h"
#include <iostream>
#include <fstream>
#include <vector>
#include <utility>
#include <random>
#include <chrono>
#include <iomanip>
#include <stdexcept>
#include <cstdint>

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
                    ++i;
                } else {
                    dentroAspas = !dentroAspas;
                }
            }
        }

        if (!registroAtual.empty()) registroAtual += "\n";
        registroAtual += linha;

        if (!dentroAspas) {
            if (!cabecalhoLido) {
                cabecalhoLido = true;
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

namespace {

template <typename T>
void escreverValor(std::string& destino, T valor) {
    const char* ptr = reinterpret_cast<const char*>(&valor);
    destino.append(ptr, sizeof(T));
}

template <typename T>
bool lerValor(const std::string& origem, size_t& pos, T& valor) {
    if (pos + sizeof(T) > origem.size()) return false;
    char* ptr = reinterpret_cast<char*>(&valor);
    for (size_t i = 0; i < sizeof(T); ++i) {
        ptr[i] = origem[pos + i];
    }
    pos += sizeof(T);
    return true;
}

// ============================================================================
// HUFFMAN (metodo == 0)
// ============================================================================

struct NoHuffman {
    unsigned char simbolo;
    uint64_t freq;
    NoHuffman* esq;
    NoHuffman* dir;

    NoHuffman(unsigned char s, uint64_t f)
        : simbolo(s), freq(f), esq(nullptr), dir(nullptr) {}

    NoHuffman(NoHuffman* l, NoHuffman* r)
        : simbolo(0), freq(l->freq + r->freq), esq(l), dir(r) {}
};

class MinHeapHuffman {
private:
    std::vector<NoHuffman*> heap;

    void subir(size_t idx) {
        while (idx > 0) {
            size_t pai = (idx - 1) / 2;
            if (heap[idx]->freq < heap[pai]->freq) {
                std::swap(heap[idx], heap[pai]);
                idx = pai;
            } else {
                break;
            }
        }
    }

    void descer(size_t idx) {
        size_t n = heap.size();
        while (true) {
            size_t menor = idx;
            size_t esq = 2 * idx + 1;
            size_t dir = 2 * idx + 2;

            if (esq < n && heap[esq]->freq < heap[menor]->freq) {
                menor = esq;
            }
            if (dir < n && heap[dir]->freq < heap[menor]->freq) {
                menor = dir;
            }
            if (menor != idx) {
                std::swap(heap[idx], heap[menor]);
                idx = menor;
            } else {
                break;
            }
        }
    }

public:
    bool vazio() const { return heap.empty(); }
    size_t tamanho() const { return heap.size(); }

    void push(NoHuffman* no) {
        heap.push_back(no);
        subir(heap.size() - 1);
    }

    NoHuffman* pop() {
        NoHuffman* topo = heap[0];
        heap[0] = heap.back();
        heap.pop_back();
        if (!heap.empty()) {
            descer(0);
        }
        return topo;
    }
};

void liberarArvoreHuffman(NoHuffman* no) {
    if (!no) return;
    liberarArvoreHuffman(no->esq);
    liberarArvoreHuffman(no->dir);
    delete no;
}

bool ehFolha(NoHuffman* no) {
    return no != nullptr && no->esq == nullptr && no->dir == nullptr;
}

void gerarCodigos(NoHuffman* no, const std::string& prefixo, std::string codigos[256]) {
    if (!no) return;
    if (ehFolha(no)) {
        codigos[no->simbolo] = prefixo.empty() ? "0" : prefixo;
        return;
    }
    gerarCodigos(no->esq, prefixo + "0", codigos);
    gerarCodigos(no->dir, prefixo + "1", codigos);
}

NoHuffman* construirArvoreHuffman(const uint64_t freq[256]) {
    MinHeapHuffman heap;
    for (int c = 0; c < 256; ++c) {
        if (freq[c] > 0) {
            heap.push(new NoHuffman(static_cast<unsigned char>(c), freq[c]));
        }
    }
    if (heap.vazio()) return nullptr;

    while (heap.tamanho() > 1) {
        NoHuffman* n1 = heap.pop();
        NoHuffman* n2 = heap.pop();
        heap.push(new NoHuffman(n1, n2));
    }
    return heap.pop();
}

std::string comprimeHuffman(const std::string& str) {
    uint64_t tamOriginal = static_cast<uint64_t>(str.size());
    std::string saida;
    escreverValor<uint64_t>(saida, tamOriginal);

    if (tamOriginal == 0) {
        return saida;
    }

    uint64_t freq[256] = {0};
    for (unsigned char c : str) {
        ++freq[c];
    }

    uint16_t distintos = 0;
    for (int c = 0; c < 256; ++c) {
        if (freq[c] > 0) ++distintos;
    }

    escreverValor<uint16_t>(saida, distintos);
    for (int c = 0; c < 256; ++c) {
        if (freq[c] > 0) {
            saida.push_back(static_cast<char>(c));
            escreverValor<uint64_t>(saida, freq[c]);
        }
    }

    NoHuffman* raiz = construirArvoreHuffman(freq);
    std::string codigos[256];
    gerarCodigos(raiz, "", codigos);

    unsigned char byteAtual = 0;
    int bitsPreenchidos = 0;

    for (unsigned char c : str) {
        const std::string& codigo = codigos[c];
        for (char bit : codigo) {
            byteAtual = static_cast<unsigned char>((byteAtual << 1) | (bit == '1' ? 1 : 0));
            ++bitsPreenchidos;
            if (bitsPreenchidos == 8) {
                saida.push_back(static_cast<char>(byteAtual));
                byteAtual = 0;
                bitsPreenchidos = 0;
            }
        }
    }

    if (bitsPreenchidos > 0) {
        byteAtual = static_cast<unsigned char>(byteAtual << (8 - bitsPreenchidos));
        saida.push_back(static_cast<char>(byteAtual));
    }

    liberarArvoreHuffman(raiz);
    return saida;
}

std::string descomprimeHuffman(const std::string& str) {
    size_t pos = 0;
    uint64_t tamOriginal = 0;
    if (!lerValor<uint64_t>(str, pos, tamOriginal)) {
        throw std::runtime_error("Dados comprimidos (Huffman) invalidos ou truncados.");
    }

    if (tamOriginal == 0) {
        return "";
    }

    uint16_t distintos = 0;
    if (!lerValor<uint16_t>(str, pos, distintos) || distintos == 0) {
        throw std::runtime_error("Cabecalho de frequencias (Huffman) invalido.");
    }

    uint64_t freq[256] = {0};
    for (uint16_t i = 0; i < distintos; ++i) {
        if (pos >= str.size()) {
            throw std::runtime_error("Tabela de frequencias (Huffman) incompleta.");
        }
        unsigned char simbolo = static_cast<unsigned char>(str[pos++]);
        uint64_t f = 0;
        if (!lerValor<uint64_t>(str, pos, f)) {
            throw std::runtime_error("Frequencia invalida no cabecalho (Huffman).");
        }
        freq[simbolo] = f;
    }

    NoHuffman* raiz = construirArvoreHuffman(freq);
    if (!raiz) {
        throw std::runtime_error("Falha ao reconstruir arvore de Huffman.");
    }

    std::string resultado;
    resultado.reserve(static_cast<size_t>(tamOriginal));
    uint64_t gerados = 0;

    if (ehFolha(raiz)) {
        while (gerados < tamOriginal) {
            resultado.push_back(static_cast<char>(raiz->simbolo));
            ++gerados;
        }
        liberarArvoreHuffman(raiz);
        return resultado;
    }

    NoHuffman* atual = raiz;
    for (size_t i = pos; i < str.size() && gerados < tamOriginal; ++i) {
        unsigned char byteAtual = static_cast<unsigned char>(str[i]);
        for (int b = 7; b >= 0 && gerados < tamOriginal; --b) {
            int bit = (byteAtual >> b) & 1;
            atual = (bit == 0) ? atual->esq : atual->dir;
            if (ehFolha(atual)) {
                resultado.push_back(static_cast<char>(atual->simbolo));
                ++gerados;
                atual = raiz;
            }
        }
    }

    liberarArvoreHuffman(raiz);

    if (gerados != tamOriginal) {
        throw std::runtime_error("Descompressao de Huffman incompleta.");
    }

    return resultado;
}

// ============================================================================
// LZW (metodo == 1)
// ============================================================================

struct NoTrieLZW {
    bool temCodigo;
    uint32_t codigo;
    NoTrieLZW* filhos[256];

    NoTrieLZW() : temCodigo(false), codigo(0) {
        for (int i = 0; i < 256; ++i) {
            filhos[i] = nullptr;
        }
    }
};

void liberarTrieLZW(NoTrieLZW* no) {
    if (!no) return;
    for (int i = 0; i < 256; ++i) {
        if (no->filhos[i] != nullptr) {
            liberarTrieLZW(no->filhos[i]);
        }
    }
    delete no;
}

std::string comprimeLZW(const std::string& str) {
    if (str.empty()) {
        return "";
    }

    NoTrieLZW* raiz = new NoTrieLZW();
    uint32_t proximoCodigo = 0;

    // Inicializa os 256 simbolos de 1 byte (0..255) diretamente abaixo da raiz
    for (int i = 0; i < 256; ++i) {
        NoTrieLZW* noByte = new NoTrieLZW();
        noByte->temCodigo = true;
        noByte->codigo = proximoCodigo++;
        raiz->filhos[i] = noByte;
    }

    std::string saida;
    NoTrieLZW* atual = raiz;

    for (size_t i = 0; i < str.size(); ++i) {
        unsigned char b = static_cast<unsigned char>(str[i]);
        NoTrieLZW* proximo = atual->filhos[b];

        if (proximo != nullptr) {
            atual = proximo;
        } else {
            if (atual != raiz && atual->temCodigo) {
                escreverValor<uint32_t>(saida, atual->codigo);
            }

            // Insere a nova sequencia (prefixo atual + byte b) na Trie
            NoTrieLZW* novoNo = new NoTrieLZW();
            novoNo->temCodigo = true;
            novoNo->codigo = proximoCodigo++;
            atual->filhos[b] = novoNo;

            // Reinicia a busca a partir do byte atual b
            atual = raiz->filhos[b];
        }
    }

    if (atual != raiz && atual->temCodigo) {
        escreverValor<uint32_t>(saida, atual->codigo);
    }

    liberarTrieLZW(raiz);
    return saida;
}

std::string descomprimeLZW(const std::string& str) {
    if (str.empty()) {
        return "";
    }

    if (str.size() % sizeof(uint32_t) != 0) {
        throw std::runtime_error("Dados comprimidos (LZW) com tamanho invalido.");
    }

    std::vector<uint32_t> codigos;
    codigos.reserve(str.size() / sizeof(uint32_t));
    size_t pos = 0;
    while (pos < str.size()) {
        uint32_t cod = 0;
        if (!lerValor<uint32_t>(str, pos, cod)) {
            throw std::runtime_error("Falha ao ler codigo LZW.");
        }
        codigos.push_back(cod);
    }

    std::vector<std::string> dicionario(256);
    for (uint32_t i = 0; i < 256; ++i) {
        dicionario[i] = std::string(1, static_cast<char>(i));
    }

    if (codigos[0] >= dicionario.size()) {
        throw std::runtime_error("Codigo inicial LZW invalido.");
    }

    std::string anterior = dicionario[codigos[0]];
    std::string resultado = anterior;

    for (size_t i = 1; i < codigos.size(); ++i) {
        uint32_t k = codigos[i];
        std::string entrada;

        if (k < dicionario.size()) {
            entrada = dicionario[k];
        } else if (k == dicionario.size()) {
            entrada = anterior + anterior[0];
        } else {
            throw std::runtime_error("Sequencia de codigos LZW invalida.");
        }

        resultado += entrada;
        dicionario.push_back(anterior + entrada[0]);
        anterior = entrada;
    }

    return resultado;
}

} // namespace

std::string comprime(std::string str, int metodo) {
    if (metodo == 0) {
        return comprimeHuffman(str);
    } else if (metodo == 1) {
        return comprimeLZW(str);
    }
    throw std::invalid_argument("Metodo invalido. Use 0 (Huffman) ou 1 (LZW).");
}

std::string descomprime(std::string str, int metodo) {
    if (metodo == 0) {
        return descomprimeHuffman(str);
    } else if (metodo == 1) {
        return descomprimeLZW(str);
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
            prepararDados(N, true);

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