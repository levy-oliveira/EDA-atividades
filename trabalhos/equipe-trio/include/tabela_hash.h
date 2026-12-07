// tabela_hash.h
// Tabela de dispersao (hash) feita a mao: chave de 32 bits -> ponteiro para Veb.
//   - enderecamento aberto com sondagem linear
//   - tamanho sempre potencia de 2; dobra quando a carga passa de 1/2
//     e metade quando a carga cai abaixo de 1/8 (histerese)
//   - funcao de hash: simple tabulation hashing (4 tabelas de 256 valores
//     aleatorios, compartilhadas por TODAS as tabelas do programa)
#ifndef TABELA_HASH_H
#define TABELA_HASH_H

#include <cstdint>

struct Veb;  // definida em veb.h (aqui so precisamos do ponteiro)

// Uma posicao da tabela. valor == nullptr significa "posicao livre".
struct Entrada {
    uint32_t chave;
    Veb* valor;
};

struct TabelaHash {
    Entrada* v;       // vetor de posicoes (nullptr enquanto a tabela esta vazia)
    int capacidade;   // numero de posicoes de v (0 ou potencia de 2, minimo 4)
    int tamanho;      // quantas chaves estao guardadas
};

// Deixa a tabela no estado "vazia, sem memoria alocada".
void hash_iniciar(TabelaHash& t);

// Libera o vetor. NAO destroi os Veb apontados (isso e trabalho do chamador).
void hash_liberar(TabelaHash& t);

// Devolve o valor associado a chave, ou nullptr se nao existe.
Veb* hash_buscar(const TabelaHash& t, uint32_t chave);

// Insere (chave, valor). Pre-condicao: a chave ainda nao esta na tabela.
void hash_inserir(TabelaHash& t, uint32_t chave, Veb* valor);

// Remove a chave (pre-condicao: ela esta na tabela). Nao destroi o valor.
// Se a tabela ficar vazia, a memoria do vetor e liberada.
void hash_remover(TabelaHash& t, uint32_t chave);

#endif
