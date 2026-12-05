# Resultados experimentais — execução de 28/11/2026

> Estes dados foram medidos antes da reescrita atual dos módulos C. São resultados históricos incluídos para documentar o protocolo e a análise anterior; não devem ser apresentados como medições da implementação reescrita. Rode os scripts descritos no README para gerar novos resultados com a versão atual.

Os dados brutos e os resumos reproduzíveis estão em [`dados/resultados`](../dados/resultados/). Os três gráficos SVG são `crescimento_ordenacoes.svg`, `custo_buscas.svg` e `fator_carga_hash.svg`.

## Ambiente e protocolo

- Linux 7.0.0-44-generic x86_64; GCC 13.3.0 (`-std=c11 -O2 -Wall -Wextra -Wpedantic`); AMD Ryzen 7 5825U, 16 CPUs anunciadas.
- O C usa `CLOCK_MONOTONIC`, que mede tempo decorrido (wall clock), não tempo de CPU; os CSVs guardam nanossegundos. Python 3.12.3 gera fixtures e agrega resultados, fora dos trechos cronometrados. Nova execução após a revisão do executável, em 28/11/2026.
- Cinco repetições por combinação; mediana e MAD (desvio absoluto mediano) nos resumos. Sementes estão nos arquivos brutos.
- Ordenações: 500, 2.000 e 8.000 elementos, entrada aleatória/ordenada/inversa/empates. Cada método recarrega os mesmos registros da repetição.
- Buscas: 1.000 consultas por lote, metade presente e metade ausente; mesma sequência entre métodos em cada base. A preparação do índice ou hash é medida à parte da consulta.
- Os registros de benchmark são fixtures artificiais e não são o catálogo de jogos.

## Ordenações

Na entrada aleatória, tempos medianos (MAD entre parênteses), em ms:

| n | Insertion | Merge | Heap |
|---:|---:|---:|---:|
| 500 | 1,244 (0,034) | 0,406 (0,049) | 0,226 (0,017) |
| 2.000 | 24,163 (0,368) | 1,525 (0,123) | 1,498 (0,113) |
| 8.000 | 343,176 (1,699) | 9,078 (1,695) | 11,098 (4,721) |

Insertion cresce rapidamente, compatível com O(n²); Merge e Heap escalam melhor, compatível com O(n log n). Heapsort foi mais rápido nesta amostra em n=500 e n=2.000; Merge ficou à frente em n=8.000. A ordem de desempenho não é garantia universal: cache, distribuição de chaves, custo de cópia e ruído do ambiente influenciam os tempos. Comparações e movimentações, com medianas e MAD, estão no CSV resumido.

## Buscas

Para IDs com lacunas e 1.000 consultas (500 presentes e 500 ausentes), tempos medianos de consulta e preparação (MAD entre parênteses), em ms, para n=8.000:

| Método | Consulta | Preparação | Comparações medianas no lote |
|---|---:|---:|---:|
| Sequencial | 5,161 (0,331) | 0 | 5.991.117 |
| Binária | 0,059 (0,002) | 0,647 (0,014) | 12.003 |
| Salto | 0,118 (0,005) | 0,673 (0,024) | 90.530 |
| Hash | 0,040 (0,008) | 0,557 (0,007) | 786 |

A hash teve o menor tempo mediano de consulta entre os métodos indexados nesta amostra e examinou menos nós. Sua preparação foi ligeiramente menor que a da binária e a busca por salto. Para poucos acessos, preparação pode superar a economia por consulta. Para muitos acessos numa coleção estável, compare o custo total `Tpreparação + Q × Tconsulta`.

## Hash e fator de carga

O cenário `concentrados` é deliberadamente adversarial: IDs espaçados foram escolhidos para cair no mesmo balde quando α-alvo=0,75. Em n=8.000, α-alvo=0,25 e 0,50 tiveram zero colisões e 500 comparações no lote (500 hits); α-alvo=0,75 teve 7.999 colisões e 5.983.342 comparações. As cargas reais registradas foram 0,25, 0,50 e 0,749977. O tempo mediano de consulta foi 6,590 ms (MAD 0,350 ms) no último caso, ante 0,038 ms (MAD 0,002) e 0,023 ms (MAD 0,001) nos dois primeiros. Isso demonstra o pior caso do encadeamento e a sensibilidade à distribuição; não representa o desempenho esperado para IDs uniformemente dispersos. Os CSVs guardam o alvo e `alpha_real=N/M` para cada repetição.

Os tempos variaram entre execuções. Use as contagens e a análise assintótica junto dos tempos, e repita em máquina identificada antes de apresentar resultados como caracterização de hardware.
