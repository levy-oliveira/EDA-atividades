# Estruturas de Dados Avançadas 2026.2

Trabalhos da disciplina de Estruturas de Dados Avançadas (CK0126) / Estruturas de Dados (CKP8077), implementados em C++17.

Cada trabalho tem sua própria pasta, com código-fonte, `Makefile`, testes e documentação.

## Trabalhos

| Trabalho | Tema | Implementação | Descrição | Documentação |
|----------|------|---------------|-----------|--------------|
| 01 | Persistência parcial | Lista encadeada ordenada persistente (método da cópia de nós) | [TRABALHO.md](trabalhos/trabalho-01/TRABALHO.md) | [README](trabalhos/trabalho-01/README.md) |
| 02 | van Emde Boas com espaço linear | Árvore van Emde Boas com tabela de dispersão própria | [TRABALHO.md](trabalhos/trabalho-02/TRABALHO.md) | [README](trabalhos/trabalho-02/README.md) |

## Estrutura

```
trabalhos/
├── trabalho-01/
│   ├── include/ src/   código-fonte
│   ├── scripts/        run_tests.sh e stress.py
│   ├── tests/          pares .in/.out
│   ├── Makefile
│   └── CMakeLists.txt
└── trabalho-02/        mesma organização
```

## Como usar

Dentro da pasta de um trabalho (`trabalhos/trabalho-01` ou `trabalhos/trabalho-02`):

```
make build                    # compila e gera o executável programa
make run INPUT=arquivo.in     # executa com o arquivo de entrada
make test                     # roda todos os pares .in/.out de tests/
make debug                    # compila com AddressSanitizer e UBSan
make clean
```

Os testes também podem ser executados com `bash scripts/run_tests.sh`.
