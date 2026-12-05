# Algoritmos e estruturas

O contrato das ordenações e buscas, as estruturas do catálogo, os invariantes de corretude e as análises de custo estão reunidos em [relatorio.md](relatorio.md).

As implementações em C estão divididas por assunto:

- `core_c/jogo.c`: registros, catálogo e leitura/gravação do CSV.
- `core_c/busca.c`: busca sequencial, binária e por salto.
- `core_c/hash.c`: tabela hash com encadeamento separado.
- `core_c/ordenacao.c`: Insertion Sort, Merge Sort e Heapsort.
- `core_c/main.c`: comandos, relatórios e execução das consultas experimentais.

Os dados experimentais e as condições de execução estão em [resultados_experimentais.md](resultados_experimentais.md). Eles foram produzidos antes da reescrita atual e estão identificados como históricos.
