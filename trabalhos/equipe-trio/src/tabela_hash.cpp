// tabela_hash.cpp
#include "tabela_hash.h"

#include <random>

static const int CAPACIDADE_MINIMA = 4;

// ---------------- simple tabulation hashing ----------------
// Quatro tabelas de 256 numeros aleatorios, preenchidas uma unica vez e
// compartilhadas por todas as tabelas de dispersao.
static uint32_t tabulacao[4][256];
static bool tabulacao_pronta = false;

static void preencher_tabulacao() {
    std::mt19937 gerador(12345);  // semente fixa: execucoes reproduziveis
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 256; j++)
            tabulacao[i][j] = gerador();
    tabulacao_pronta = true;
}

// Divide a chave em 4 bytes e faz o XOR dos valores sorteados.
static uint32_t funcao_hash(uint32_t chave) {
    if (!tabulacao_pronta) preencher_tabulacao();
    return tabulacao[0][chave & 255] ^
           tabulacao[1][(chave >> 8) & 255] ^
           tabulacao[2][(chave >> 16) & 255] ^
           tabulacao[3][(chave >> 24) & 255];
}

// ---------------- funcoes internas ----------------

// Posicao onde a chave esta (ou onde deveria ficar, se nao estiver).
// Pre-condicao: a tabela tem pelo menos uma posicao livre (carga <= 1/2).
static int achar_posicao(const TabelaHash& t, uint32_t chave) {
    int mascara = t.capacidade - 1;
    int i = (int)(funcao_hash(chave) & (uint32_t)mascara);
    while (t.v[i].valor != nullptr && t.v[i].chave != chave)
        i = (i + 1) & mascara;  // sondagem linear
    return i;
}

// Reconstroi a tabela com nova_capacidade posicoes e reinsere tudo.
static void redimensionar(TabelaHash& t, int nova_capacidade) {
    Entrada* antigo = t.v;
    int cap_antiga = t.capacidade;

    t.v = new Entrada[nova_capacidade]();  // () zera: todas as posicoes livres
    t.capacidade = nova_capacidade;

    for (int i = 0; i < cap_antiga; i++) {
        if (antigo[i].valor != nullptr) {
            int p = achar_posicao(t, antigo[i].chave);
            t.v[p] = antigo[i];
        }
    }
    delete[] antigo;
}

// ---------------- interface ----------------

void hash_iniciar(TabelaHash& t) {
    t.v = nullptr;
    t.capacidade = 0;
    t.tamanho = 0;
}

void hash_liberar(TabelaHash& t) {
    delete[] t.v;
    hash_iniciar(t);
}

Veb* hash_buscar(const TabelaHash& t, uint32_t chave) {
    if (t.capacidade == 0) return nullptr;
    int p = achar_posicao(t, chave);
    return t.v[p].valor;  // nullptr se a posicao estava livre
}

void hash_inserir(TabelaHash& t, uint32_t chave, Veb* valor) {
    if (t.capacidade == 0) {
        t.v = new Entrada[CAPACIDADE_MINIMA]();
        t.capacidade = CAPACIDADE_MINIMA;
    }
    // carga nunca passa de 1/2: dobra antes de estourar
    if ((t.tamanho + 1) * 2 > t.capacidade)
        redimensionar(t, t.capacidade * 2);

    int p = achar_posicao(t, chave);
    t.v[p].chave = chave;
    t.v[p].valor = valor;
    t.tamanho++;
}

void hash_remover(TabelaHash& t, uint32_t chave) {
    int mascara = t.capacidade - 1;
    int i = achar_posicao(t, chave);

    // Remocao em sondagem linear SEM marcadores: depois de abrir o buraco em i,
    // puxamos de volta os elementos seguintes do mesmo "bloco" que estariam
    // mais perto da sua posicao ideal, para a busca nao parar no buraco.
    int j = i;
    while (true) {
        j = (j + 1) & mascara;
        if (t.v[j].valor == nullptr) break;  // fim do bloco

        int ideal = (int)(funcao_hash(t.v[j].chave) & (uint32_t)mascara);
        // o elemento em j pode ir para i se sua posicao ideal NAO esta
        // ciclicamente no intervalo (i, j]
        bool ideal_entre_i_e_j = (i <= j) ? (i < ideal && ideal <= j)
                                          : (i < ideal || ideal <= j);
        if (!ideal_entre_i_e_j) {
            t.v[i] = t.v[j];
            i = j;
        }
    }
    t.v[i].valor = nullptr;
    t.tamanho--;

    if (t.tamanho == 0) {
        hash_liberar(t);
    } else if (t.capacidade > CAPACIDADE_MINIMA && t.tamanho * 8 < t.capacidade) {
        redimensionar(t, t.capacidade / 2);  // carga < 1/8: encolhe pela metade
    }
}
