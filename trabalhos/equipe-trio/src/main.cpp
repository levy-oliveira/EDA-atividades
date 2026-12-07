// main.cpp
// Le o arquivo de comandos (INC, REM, SUC, PRE, IMP) e executa cada um sobre
// uma arvore de van Emde Boas de chaves de 32 bits.
// Uso: ./programa entrada.in      (sem argumento, le da entrada padrao)

#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "veb.h"

// Tira o '\r' (arquivos com final de linha do Windows) e espacos do fim.
static void limpar_fim(std::string& linha) {
    while (!linha.empty() &&
           (linha.back() == '\r' || linha.back() == ' ' || linha.back() == '\t'))
        linha.pop_back();
}

// Executa uma linha de comando.
static void executar(Veb* raiz, const std::string& linha, std::ostream& saida) {
    std::istringstream ss(linha);
    std::string comando;
    if (!(ss >> comando)) return;  // linha em branco

    if (comando == "IMP") {
        saida << linha << '\n';
        veb_imprimir(raiz, saida);
        return;
    }

    // os outros comandos tem um numero N (0 .. 4294967295)
    long long n;
    if (!(ss >> n) || n < 0 || n > 4294967295LL) return;
    uint32_t x = (uint32_t)n;

    if (comando == "INC") {
        veb_inc(raiz, x);
    } else if (comando == "REM") {
        veb_rem(raiz, x);
    } else if (comando == "SUC") {
        saida << linha << '\n';
        uint32_t r;
        if (veb_sucessor(raiz, x, r)) saida << r << '\n';
        else saida << "inf\n";
    } else if (comando == "PRE") {
        saida << linha << '\n';
        uint32_t r;
        if (veb_predecessor(raiz, x, r)) saida << r << '\n';
        else saida << "-inf\n";
    }
}

int main(int argc, char* argv[]) {
    std::ifstream arquivo;
    if (argc > 1) {
        arquivo.open(argv[1]);
        if (!arquivo) {
            std::cerr << "Nao foi possivel abrir " << argv[1] << '\n';
            return 1;
        }
    }
    std::istream& entrada = (argc > 1) ? static_cast<std::istream&>(arquivo) : std::cin;

    std::ios::sync_with_stdio(false);

    Veb* raiz = veb_criar(32);  // universo: todas as chaves de 32 bits

    std::string linha;
    while (std::getline(entrada, linha)) {
        limpar_fim(linha);
        executar(raiz, linha, std::cout);
    }

    veb_destruir(raiz);
    return 0;
}
