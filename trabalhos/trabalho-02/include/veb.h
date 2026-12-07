// veb.h
// Arvore de van Emde Boas com espaco linear, para chaves de 32 bits.
// Guarda um multiconjunto: cada chave distinta e armazenada uma vez, junto
// com a quantidade de vezes que ela foi incluida.
#ifndef VEB_H
#define VEB_H

#include <cstdint>
#include <ostream>

#include "tabela_hash.h"

// Um no representa um universo de 2^w valores (w = numero de bits da chave).
// Para w > 1 ele se divide em 2^(w/2) clusters de w/2 bits; o "resumo" diz
// quais clusters nao estao vazios. Nos usamos w = 32, 16, 8, 4, 2, 1.
struct Veb {
    int w;              // bits das chaves deste no
    uint32_t min;       // menor chave (guardada SOMENTE aqui, nao nos clusters)
    uint32_t max;       // maior chave (copia; pode ser igual a min)
    uint64_t cont_min;  // quantas vezes min foi incluida; 0 significa "no vazio"
    uint64_t cont_max;  // quantas vezes max foi incluida; so vale quando w == 1
                        // e min != max (nos outros casos o max e copia de uma
                        // chave que e o min de algum no mais abaixo)
    TabelaHash clusters;  // indice do cluster (bits altos) -> Veb (so os nao vazios)
    Veb* resumo;          // Veb de w/2 bits com os indices dos clusters nao vazios
                          // (nullptr enquanto nao ha nenhum cluster)
};

// ---- ciclo de vida ----
Veb* veb_criar(int w);        // no vazio para chaves de w bits
void veb_destruir(Veb* v);    // libera o no e tudo que esta abaixo dele

// ---- operacoes do trabalho (sobre a raiz, w = 32) ----
void veb_inc(Veb* raiz, uint32_t x);   // INC: inclui uma ocorrencia de x
void veb_rem(Veb* raiz, uint32_t x);   // REM: remove uma ocorrencia (se houver)

// Menor chave estritamente maior que x. Devolve false se nao existe.
bool veb_sucessor(const Veb* v, uint32_t x, uint32_t& resposta);
// Maior chave estritamente menor que x. Devolve false se nao existe.
bool veb_predecessor(const Veb* v, uint32_t x, uint32_t& resposta);

// IMP: escreve todas as ocorrencias em ordem crescente, separadas por ", ".
void veb_imprimir(Veb* raiz, std::ostream& saida);

// ---- funcoes auxiliares, expostas para facilitar testes ----
bool veb_vazio(const Veb* v);
// Ponteiro para o contador da chave x, ou nullptr se x nao esta presente.
uint64_t* veb_contador(Veb* v, uint32_t x);

#endif
