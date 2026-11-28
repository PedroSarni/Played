# Resultados experimentais — primeira execução

Os dados brutos e os resumos reproduzíveis estão em [`dados/resultados`](../dados/resultados/). Os três gráficos SVG são `crescimento_ordenacoes.svg`, `custo_buscas.svg` e `fator_carga_hash.svg`.

## Ambiente e protocolo

- Linux x86_64; GCC 13.3.0 (`-std=c11 -O2 -Wall -Wextra -Wpedantic`); execução em ambiente virtualizado com 16 CPUs anunciadas. O modelo físico da CPU não foi exposto pelo ambiente.
- O C usa `CLOCK_MONOTONIC`; os CSVs guardam nanossegundos. Python 3.12.3 gera fixtures e agrega resultados, fora dos trechos cronometrados.
- Cinco repetições por combinação; mediana e MAD (desvio absoluto mediano) nos resumos. Sementes estão nos arquivos brutos.
- Ordenações: 500, 2.000 e 8.000 elementos, entrada aleatória/ordenada/inversa/empates. Cada método recarrega os mesmos registros da repetição.
- Buscas: 1.000 consultas por lote, metade presente e metade ausente; mesma sequência entre métodos em cada base. A preparação do índice ou hash é medida à parte da consulta.
- Os registros de benchmark são fixtures artificiais e não são o catálogo de jogos.

## Ordenações

Na entrada aleatória, tempos medianos observados (Insertion / Merge / Heap):

| n | Insertion | Merge | Heap |
|---:|---:|---:|---:|
| 500 | 1,93 ms | 0,54 ms | 0,40 ms |
| 2.000 | 35,36 ms | 2,40 ms | 2,27 ms |
| 8.000 | 292,43 ms | 6,57 ms | 8,93 ms |

Insertion cresce rapidamente, compatível com O(n²); Merge e Heap escalam melhor, compatível com O(n log n). Heapsort foi mais rápido nas entradas pequenas e Merge Sort ficou à frente em n=8.000 nesta execução. Essa diferença não é garantia universal: cache, distribuição de chaves, custo de cópia e ruído do ambiente influenciam os tempos. Comparações e movimentações detalhadas estão no CSV resumido.

## Buscas

Em IDs com lacunas, o lote de 1.000 consultas teve estes tempos medianos de busca e de preparação (n=8.000): sequencial 10,82 ms + 0; binária 0,12 ms + 1,53 ms; salto 0,22 ms + 1,59 ms. A busca binária foi a consulta indexada mais rápida, mas seu índice precisa ser reconstruído depois de mudanças. Para poucos acessos, a preparação pode superar a economia por consulta; para muitos acessos numa coleção estável, a busca indexada reduz o custo total `Tpreparação + Q × Tconsulta`.

## Hash e fator de carga

O cenário `concentrados` é deliberadamente adversarial: IDs espaçados foram escolhidos para cair no mesmo balde quando α=0,75. Em n=8.000, α=0,25 e α=0,50 tiveram zero colisões e 500 comparações no lote (500 hits); α=0,75 teve 7.999 colisões e 5.983.342 comparações. O tempo de consulta mediano aumentou de aproximadamente 0,04 ms para 10,42 ms. Isso demonstra o pior caso de encadeamento e a sensibilidade à distribuição; não representa o desempenho esperado de IDs uniformes. Os outros padrões aparecem nos dados brutos.

Os tempos variaram entre execuções no ambiente virtualizado. Use as contagens e a análise assintótica junto dos tempos, e repita em máquina identificada antes de apresentar resultados como caracterização de hardware.
