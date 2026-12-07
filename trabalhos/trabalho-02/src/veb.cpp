// veb.cpp
#include "veb.h"

#include <utility>  // std::swap

// ---------------- auxiliares para dividir e juntar chaves ----------------
// Uma chave de w bits = [ w/2 bits altos | w/2 bits baixos ].
//   alto  = indice do cluster
//   baixo = posicao dentro do cluster

static uint32_t parte_alta(const Veb* v, uint32_t x) { return x >> (v->w / 2); }

static uint32_t parte_baixa(const Veb* v, uint32_t x) {
    return x & ((1u << (v->w / 2)) - 1);
}

static uint32_t juntar(const Veb* v, uint32_t alto, uint32_t baixo) {
    return (alto << (v->w / 2)) | baixo;
}

// ---------------- ciclo de vida ----------------

Veb* veb_criar(int w) {
    Veb* v = new Veb;
    v->w = w;
    v->min = 0;
    v->max = 0;
    v->cont_min = 0;
    v->cont_max = 0;
    hash_iniciar(v->clusters);
    v->resumo = nullptr;
    return v;
}

void veb_destruir(Veb* v) {
    if (v == nullptr) return;
    for (int i = 0; i < v->clusters.capacidade; i++)
        veb_destruir(v->clusters.v[i].valor);  // nullptr nas posicoes livres
    hash_liberar(v->clusters);
    veb_destruir(v->resumo);
    delete v;
}

bool veb_vazio(const Veb* v) { return v->cont_min == 0; }

// ---------------- busca do contador de uma chave ----------------
// Descemos pelos clusters. Toda chave e o "min" de algum no no caminho
// (ou, no caso w == 1, o "max" de um no de 1 bit).
uint64_t* veb_contador(Veb* v, uint32_t x) {
    while (v != nullptr && !veb_vazio(v)) {
        if (x == v->min) return &v->cont_min;
        if (v->w == 1) return (x == v->max) ? &v->cont_max : nullptr;
        if (x < v->min || x > v->max) return nullptr;

        Veb* cluster = hash_buscar(v->clusters, parte_alta(v, x));
        x = parte_baixa(v, x);
        v = cluster;
    }
    return nullptr;
}

// ---------------- inclusao de chave nova ----------------
// Pre-condicao: x NAO esta em v. c e a quantidade de ocorrencias que ela traz.
static void inserir_chave(Veb* v, uint32_t x, uint64_t c) {
    // 1) no vazio: x vira min e max, sem mais nada (tempo constante)
    if (veb_vazio(v)) {
        v->min = v->max = x;
        v->cont_min = c;
        return;
    }

    // 2) no de 1 bit: ja tem uma chave; x e a outra (0 e 1 sao as unicas)
    if (v->w == 1) {
        if (x < v->min) {
            v->max = v->min;
            v->cont_max = v->cont_min;
            v->min = x;
            v->cont_min = c;
        } else {
            v->max = x;
            v->cont_max = c;
        }
        return;
    }

    // 3) caso geral. O min nao fica nos clusters: se x e menor que o min,
    //    x vira o novo min e o min antigo e que desce para os clusters.
    if (x < v->min) {
        std::swap(x, v->min);
        std::swap(c, v->cont_min);
    }
    if (x > v->max) v->max = x;

    uint32_t alto = parte_alta(v, x);
    uint32_t baixo = parte_baixa(v, x);
    Veb* cluster = hash_buscar(v->clusters, alto);

    if (cluster == nullptr) {
        // cluster vazio: criamos ele ja com x dentro (tempo constante) ...
        cluster = veb_criar(v->w / 2);
        cluster->min = cluster->max = baixo;
        cluster->cont_min = c;
        hash_inserir(v->clusters, alto, cluster);
        // ... e avisamos o resumo (UMA chamada recursiva, em universo menor)
        if (v->resumo == nullptr) v->resumo = veb_criar(v->w / 2);
        inserir_chave(v->resumo, alto, 1);
    } else {
        // cluster nao vazio: o resumo nao muda (UMA chamada recursiva)
        inserir_chave(cluster, baixo, c);
    }
}

void veb_inc(Veb* raiz, uint32_t x) {
    uint64_t* contador = veb_contador(raiz, x);
    if (contador != nullptr)
        (*contador)++;               // ja existia: so conta mais uma
    else
        inserir_chave(raiz, x, 1);   // chave nova
}

// ---------------- remocao de chave ----------------
// Pre-condicao: x ESTA em v. Remove a chave inteira (todas as ocorrencias).
static void remover_chave(Veb* v, uint32_t x) {
    // 1) so existe uma chave: o no fica vazio (tempo constante)
    if (v->min == v->max) {
        v->cont_min = 0;
        return;
    }

    // 2) no de 1 bit com duas chaves: sobra a outra
    if (v->w == 1) {
        if (x == v->min) {
            v->min = v->max;
            v->cont_min = v->cont_max;
        } else {
            v->max = v->min;
        }
        return;
    }

    // 3) caso geral: ha chaves alem do min, logo ha resumo e clusters.
    if (x == v->min) {
        // O novo min e a menor chave dos clusters: pegamos o primeiro cluster
        // nao vazio (min do resumo) e o min dele. Como o min nao fica nos
        // clusters, depois temos de apagar essa chave de la.
        uint32_t primeiro = v->resumo->min;
        Veb* cluster = hash_buscar(v->clusters, primeiro);
        x = juntar(v, primeiro, cluster->min);
        v->min = x;
        v->cont_min = cluster->cont_min;  // a contagem sobe junto com a chave
    }

    // agora removemos x de dentro dos clusters
    uint32_t alto = parte_alta(v, x);
    uint32_t baixo = parte_baixa(v, x);
    Veb* cluster = hash_buscar(v->clusters, alto);
    remover_chave(cluster, baixo);

    if (veb_vazio(cluster)) {
        // o cluster esvaziou (isso foi tempo constante): liberamos ele e
        // tiramos o indice do resumo (UMA chamada recursiva)
        hash_remover(v->clusters, alto);
        veb_destruir(cluster);
        remover_chave(v->resumo, alto);
        if (veb_vazio(v->resumo)) {
            veb_destruir(v->resumo);
            v->resumo = nullptr;
        }

        // atualiza o max se foi ele que saiu
        if (x == v->max) {
            if (v->resumo == nullptr) {
                v->max = v->min;  // nao sobrou nada nos clusters
            } else {
                uint32_t ultimo = v->resumo->max;
                v->max = juntar(v, ultimo, hash_buscar(v->clusters, ultimo)->max);
            }
        }
    } else if (x == v->max) {
        v->max = juntar(v, alto, cluster->max);
    }
}

void veb_rem(Veb* raiz, uint32_t x) {
    uint64_t* contador = veb_contador(raiz, x);
    if (contador == nullptr) return;  // nao existe: nada a fazer
    if (*contador > 1)
        (*contador)--;                // havia repeticao: tira so uma
    else
        remover_chave(raiz, x);       // ultima ocorrencia: remove a chave
}

// ---------------- sucessor e predecessor ----------------

bool veb_sucessor(const Veb* v, uint32_t x, uint32_t& resposta) {
    if (veb_vazio(v)) return false;
    if (x < v->min) { resposta = v->min; return true; }
    if (x >= v->max) return false;
    // daqui em diante: min <= x < max
    if (v->w == 1) { resposta = v->max; return true; }

    uint32_t alto = parte_alta(v, x);
    uint32_t baixo = parte_baixa(v, x);
    const Veb* cluster = hash_buscar(v->clusters, alto);

    if (cluster != nullptr && baixo < cluster->max) {
        // o sucessor esta no proprio cluster de x
        uint32_t r;
        veb_sucessor(cluster, baixo, r);  // sabemos que existe
        resposta = juntar(v, alto, r);
    } else {
        // procuramos o proximo cluster nao vazio no resumo; o sucessor e o
        // min dele (a recursao no cluster nao e necessaria: UMA chamada so)
        uint32_t proximo;
        veb_sucessor(v->resumo, alto, proximo);  // sabemos que existe
        resposta = juntar(v, proximo, hash_buscar(v->clusters, proximo)->min);
    }
    return true;
}

bool veb_predecessor(const Veb* v, uint32_t x, uint32_t& resposta) {
    if (veb_vazio(v)) return false;
    if (x <= v->min) return false;
    if (x > v->max) { resposta = v->max; return true; }
    // daqui em diante: min < x <= max
    if (v->w == 1) { resposta = v->min; return true; }

    uint32_t alto = parte_alta(v, x);
    uint32_t baixo = parte_baixa(v, x);
    const Veb* cluster = hash_buscar(v->clusters, alto);

    if (cluster != nullptr && baixo > cluster->min) {
        // o predecessor esta no proprio cluster de x
        uint32_t r;
        veb_predecessor(cluster, baixo, r);  // sabemos que existe
        resposta = juntar(v, alto, r);
        return true;
    }

    // procuramos o cluster nao vazio anterior; se nao houver, o predecessor
    // e o proprio min (que nao esta em nenhum cluster)
    uint32_t anterior;
    if (v->resumo != nullptr && veb_predecessor(v->resumo, alto, anterior))
        resposta = juntar(v, anterior, hash_buscar(v->clusters, anterior)->max);
    else
        resposta = v->min;
    return true;
}

// ---------------- impressao ----------------

void veb_imprimir(Veb* raiz, std::ostream& saida) {
    if (!veb_vazio(raiz)) {
        uint32_t x = raiz->min;
        bool primeiro = true;
        while (true) {
            uint64_t vezes = *veb_contador(raiz, x);
            for (uint64_t i = 0; i < vezes; i++) {
                if (!primeiro) saida << ", ";
                saida << x;
                primeiro = false;
            }
            if (!veb_sucessor(raiz, x, x)) break;
        }
    }
    saida << '\n';
}
