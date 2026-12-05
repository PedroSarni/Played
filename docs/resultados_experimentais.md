# Resultados experimentais — execução de 05/12/2026

Estes resultados foram gerados novamente após a correção da validação numérica e do comparador dos relatórios. São dados dos fontes C atuais. O script de ordenação valida a ordem, o desempate e a preservação de todos os registros e campos antes de aceitar a medição; o resumo valida a matriz completa de execuções, os lotes, os hits e as sequências iguais entre métodos.

## Ambiente e protocolo

- Linux 7.0.0-44-generic x86_64; GCC 13.3.0 (`-std=c11 -O2 -Wall -Wextra -Wpedantic`); AMD Ryzen 7 5825U; Python 3.12.3 para gerar fixtures, validar e resumir dados.
- Cronometragem dentro do executável C com `CLOCK_MONOTONIC`: tempo decorrido (wall clock), não tempo de CPU. Unidade dos arquivos brutos: nanossegundos.
- Cinco repetições por configuração; resumos com mediana e MAD (mediana dos desvios absolutos). Sementes e contagens de comparações/movimentações estão nos CSVs brutos.
- Ordenações: 500, 2.000 e 8.000 registros; aleatória, já ordenada, inversa e com muitos empates. Insertion Sort, Merge Sort e Heapsort recebem a mesma base CSV em cada repetição. Leitura, geração, cópia dos registros para o relatório e escrita JSON ficam fora da região cronometrada.
- Buscas: mesmas três quantidades; IDs regulares e com lacunas; 1.000 consultas em cada lote (500 presentes e 500 ausentes). A mesma sequência é usada pelos quatro métodos; SHA-256 da sequência está no CSV. Leitura dos arquivos fica fora do cronômetro; a preparação do índice/hash é medida separadamente das consultas.
- Hash: encadeamento separado, função `id % M`. α é `N/M`. A contagem de colisões é o número de inserções em balde já ocupado, equivalente à soma de `max(0, tamanho_da_cadeia−1)`; comparações da consulta contam IDs examinados, não colisões. IDs concentrados produzem colisão deliberada em α≈0,75.

## Ordenações

Tempos medianos (MAD) na entrada aleatória, em milissegundos:

| n | Insertion Sort | Merge Sort | Heapsort |
|---:|---:|---:|---:|
| 500 | 1,022 (0,023) | 0,284 (0,022) | 0,262 (0,000) |
| 2.000 | 19,668 (0,768) | 1,507 (0,098) | 1,344 (0,184) |
| 8.000 | 266,509 (1,357) | 6,059 (0,597) | 9,404 (0,114) |

Insertion Sort passa de cerca de 1 ms em 500 jogos para 267 ms em 8.000, compatível com o crescimento quadrático em entrada aleatória. Em entrada ordenada, sua mediana em 8.000 foi 0,291 ms, mostrando o melhor caso linear. Merge Sort e Heapsort mantiveram tempos muito menores que Insertion nos maiores tamanhos, coerentes com O(n log n). Nesta execução, Merge foi mais rápido que Heap em 8.000; a ordem depende da máquina e da entrada. Os quatro cenários, tempos, contagens de comparação e movimentação estão em `ordenacoes.csv` e `resumo_ordenacoes.csv`.

## Buscas

IDs com lacunas, n=8.000, lote de 1.000 consultas. Tempos medianos (MAD) em milissegundos:

| Método | Consultas | Preparação do índice/tabela | Comparações medianas no lote |
|---|---:|---:|---:|
| Sequencial | 4,665 (0,040) | 0 | 5.991.117 |
| Binária | 0,062 (0,005) | 0,695 (0,132) | 12.003 |
| Salto | 0,132 (0,005) | 0,694 (0,085) | 90.530 |
| Hash | 0,026 (0,003) | 0,357 (0,010) | 786 |

Na amostra, os métodos indexados reduziram o tempo do lote. Para poucas consultas, some a preparação; para Q consultas sobre uma base sem alterações, compare `Tpreparação + Q × Tconsulta`. A hash foi rápida porque esses IDs se dispersaram bem; não representa o caso adversarial descrito a seguir.

## Fator de carga da hash

IDs concentrados escolhidos para cair no mesmo balde quando α≈0,75, n=8.000:

| α alvo | α real mediano | Colisões | Comparações medianas no lote | Consulta mediana (MAD), ms |
|---:|---:|---:|---:|---:|
| 0,25 | 0,250000 | 0 | 500 (0) | 0,019 (0,000) |
| 0,50 | 0,500000 | 0 | 500 (0) | 0,018 (0,000) |
| 0,75 | 0,749977 | 7.999 | 5.983.342 (52.866) | 5,631 (0,012) |

O lote tem 500 hits e 500 misses; na configuração concentrada, as misses caem em baldes vazios, enquanto as hits percorrem a cadeia. O resultado mostra a degradação da hash quando a distribuição concentra as chaves, não um custo médio para toda entrada. Os três tamanhos e repetições estão nos CSVs.

## Arquivos e reprodução

- Dados brutos: `dados/resultados/ordenacoes.csv` e `dados/resultados/buscas.csv`.
- Resumos com mediana e MAD: `dados/resultados/resumo_ordenacoes.csv` e `dados/resultados/resumo_buscas.csv`.
- Gráficos gerados dos CSVs atuais: `crescimento_ordenacoes.svg`, `custo_buscas.svg` e `fator_carga_hash.svg`, na mesma pasta.

Reprodução a partir da raiz do projeto:

```sh
make -C core_c clean
make -C core_c
make -C core_c test
python3 experimentos/benchmark_ordenacao.py --repeticoes 5
python3 experimentos/benchmark_buscas.py --repeticoes 5 --consultas 1000
python3 experimentos/resumir_resultados.py
```

Consulte [relatorio.md](relatorio.md) para a análise assintótica, hipóteses de custo e limitações.
