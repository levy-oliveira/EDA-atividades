# Estruturas de Dados Avançadas - Trabalho 02 - van Emde Boas

## Equipe

Luiz Gustavo (matrícula 537585), Levy Oliveira (matrícula 541800) e Anna Beatriz (matrícula 415152)

## Descrição

- **Linguagem de programação utilizada:** C++17
- **Estruturas:**
  - **`Entrada`** — definida em `include/tabela_hash.h`
    - Uma posição da tabela de dispersão
    - `chave`: índice do cluster (bits altos da chave)
    - `valor`: ponteiro para o `Veb` do cluster; `nullptr` significa posição livre

  - **`TabelaHash`** — definida em `include/tabela_hash.h`, implementada em `src/tabela_hash.cpp`
    - Tabela de dispersão própria: endereçamento aberto com sondagem linear, associando o índice de um cluster ao seu `Veb`
    - Só guarda os clusters não vazios; é isso que mantém o espaço linear (não existe vetor com uma posição para cada cluster possível)
    - `v`: vetor de posições (`nullptr` enquanto a tabela está vazia)
    - `capacidade`: tamanho de `v` (potência de 2, mínimo 4)
    - `tamanho`: quantidade de chaves guardadas
    - `funcao_hash(chave)`: *simple tabulation hashing*; divide a chave de 32 bits em 4 bytes e faz o XOR de 4 valores sorteados, um de cada tabela `tabulacao[4][256]`. As tabelas são sorteadas uma única vez (semente fixa) e compartilhadas por todas as tabelas de dispersão
    - `achar_posicao(t, chave)`: sonda linearmente até achar a chave ou uma posição livre
    - `redimensionar(t, nova_capacidade)`: aloca um vetor novo e reinsere todos os elementos
    - `hash_iniciar(t)`: deixa a tabela vazia, sem memória alocada
    - `hash_liberar(t)`: libera o vetor (não destrói os `Veb` apontados)
    - `hash_buscar(t, chave)`: retorna o `Veb` associado à chave, ou `nullptr`
    - `hash_inserir(t, chave, valor)`: insere um par; dobra a capacidade quando a carga passaria de 1/2
    - `hash_remover(t, chave)`: remove um par sem marcadores (os elementos seguintes do bloco voltam para fechar o buraco); reduz a capacidade à metade quando a carga cai abaixo de 1/8 e libera o vetor quando a tabela fica vazia. Os limites 1/2 e 1/8 evitam redimensionamentos consecutivos e dão custo amortizado `O(1)`

  - **`Veb`** — definida em `include/veb.h`, implementada em `src/veb.cpp`
    - Nó da árvore de van Emde Boas para chaves de `w` bits (universo de `2^w` valores). A raiz usa `w = 32` e os níveis abaixo usam `16, 8, 4, 2, 1`
    - Cada chave distinta é guardada uma única vez, com um contador de ocorrências; `INC` repetido só incrementa o contador e `REM` só o decrementa
    - `w`: número de bits das chaves do nó
    - `min`: menor chave do nó, guardada somente nele (não é repetida nos clusters nem no resumo)
    - `cont_min`: quantidade de ocorrências de `min`; `cont_min == 0` indica nó vazio
    - `max`: maior chave do nó (cópia; pode ser igual a `min`)
    - `cont_max`: ocorrências de `max`, usado apenas em nós com `w == 1` que guardam duas chaves (nos demais, a chave de `max` é o `min` de algum nó mais abaixo, onde está o seu contador)
    - `clusters`: `TabelaHash` com os clusters não vazios; cada cluster é um `Veb` de `w/2` bits que guarda os bits baixos
    - `resumo`: `Veb` de `w/2` bits com os índices dos clusters não vazios (`nullptr` enquanto não há clusters)
    - Clusters e resumo são criados somente quando necessários e liberados quando esvaziam
    - `veb_criar(w)`: cria um nó vazio para chaves de `w` bits
    - `veb_destruir(v)`: libera o nó e tudo que há abaixo dele
    - `veb_vazio(v)`: indica se o nó está vazio
    - `veb_contador(v, x)`: desce pelos clusters e retorna o ponteiro para o contador de `x`, ou `nullptr` se `x` não está presente
    - `inserir_chave(v, x, c)`: insere uma chave que ainda não existe, com `c` ocorrências. Em nó vazio apenas define `min` e `max`. Se `x < min`, `x` vira o novo `min` e o `min` antigo é que desce. Cluster inexistente é criado já contendo a chave e seu índice entra no resumo; cluster existente recebe a chave e o resumo não muda. Só há uma chamada recursiva custosa por nível
    - `remover_chave(v, x)`: remove uma chave que existe. Se `x` é o `min`, o novo `min` é o menor elemento do primeiro cluster não vazio (obtido pelo resumo), que sobe levando o contador e é então apagado do cluster. Se o cluster esvazia, é liberado e seu índice sai do resumo. O `max` é recalculado quando necessário
    - `veb_inc(raiz, x)`: operação `INC`; incrementa o contador se `x` existe, senão chama `inserir_chave`
    - `veb_rem(raiz, x)`: operação `REM`; não faz nada se `x` não existe, decrementa o contador se há repetição, senão chama `remover_chave`
    - `veb_sucessor(v, x, resposta)`: operação `SUC`; menor chave estritamente maior que `x`, ou `false` se não existe. Procura no cluster de `x` (se ele tem algo maior) ou, caso contrário, no próximo cluster não vazio indicado pelo resumo (a resposta é o `min` dele)
    - `veb_predecessor(v, x, resposta)`: operação `PRE`; simétrica ao sucessor. Se não há cluster anterior, a resposta é o próprio `min` do nó
    - `veb_imprimir(raiz, saida)`: operação `IMP`; começa em `min` e avança com `veb_sucessor`, imprimindo cada chave tantas vezes quanto o seu contador, separadas por `", "`. Imprime uma linha em branco se a estrutura está vazia
    - `parte_alta(v, x)`, `parte_baixa(v, x)` e `juntar(v, alto, baixo)`: separam a chave em índice do cluster e posição dentro dele (deslocamento e máscara de bits) e a recompõem

  - **`main`** — implementada em `src/main.cpp`
    - `limpar_fim(linha)`: remove `\r` e espaços do fim da linha
    - `executar(raiz, linha, saida)`: interpreta uma linha de comando (`INC`, `REM`, `SUC`, `PRE` ou `IMP`) e chama a função correspondente; `SUC`, `PRE` e `IMP` imprimem a linha do comando antes do resultado (`inf` e `-inf` quando não há sucessor ou predecessor)
    - `main()`: lê o arquivo passado como argumento (ou a entrada padrão), cria a raiz com `w = 32`, executa as linhas e libera a estrutura