# Algoritmos, estruturas e análise

## Modelo e invariantes

O vetor dinâmico `Catalogo.itens` é a única coleção oficial. Os índices guardam posições inteiras, não endereços, para que uma realocação do vetor não deixe ponteiros pendurados. O índice de buscas ordenadas por ID é reconstruído sob demanda depois de inserção/remoção; alterações não mudam ID. A tabela hash guarda `{id, indice}` e é reconstruída depois de mutações estruturais.

`avaliado` informa se `minha_nota` existe. O valor zero é uma nota pessoal válida; jogos sem avaliação mantêm a nota ausente no CSV e JSON (`null`). `nota_geral` é independente e não é alterada ao avaliar um jogo.

## Ordenações

Os comparadores definem uma ordem total: notas, horas e ano em ordem decrescente; nome sem distinção de maiúsculas em ordem crescente; em todos os casos, empate por ID crescente. Cada chamada zera os contadores. Uma cópia de elemento conta como uma movimentação e uma troca com temporário conta três.

| Algoritmo | Melhor caso | Pior caso | Espaço auxiliar |
|---|---:|---:|---:|
| Insertion Sort | O(n) em entrada já ordenada | O(n²) | O(1) |
| Merge Sort recursivo | O(n log n) | O(n log n) | O(n) vetor temporário + O(log n) pilha |
| Heapsort | O(n log n) | O(n log n) | O(1) |

### Merge Sort

Para `n > 1`, a recursão divide o vetor em duas partes e intercala em tempo linear: `T(n)=2T(n/2)+Θ(n)`, com `T(1)=Θ(1)`. Pelo Teorema Mestre, `T(n)=Θ(n log n)`. Na intercalação, antes de avançar, são escolhidos os dois menores elementos ainda não consumidos das metades ordenadas. Assim, o prefixo já gravado é a sequência ordenada dos menores elementos vistos; ao esgotar uma metade, o restante da outra já está ordenado. Isso prova a ordenação de cada intervalo retornado.

### Heapsort

Para um índice `i`, pai é `(i-1)/2`, filho esquerdo `2i+1` e direito `2i+2`. A construção bottom-up chama `sift-down` nos nós internos de baixo para cima. Há O(n/2^h) nós de altura `h`; portanto o trabalho agregado é limitado por `Σ O((n/2^h)h)=O(n)`. A extração repetida custa O(log n), total O(n log n).

Invariante de `sift-down`: ao iniciar cada iteração, as subárvores dos filhos já são heaps válidas; o elemento na raiz é comparado com os filhos e trocado com o filho mais tardio na ordem final quando necessário. A raiz desce até satisfazer a propriedade de heap. Na ordenação, `[0, fim)` é a heap ativa e `[fim, n)` é o sufixo definitivo. Cada remoção do máximo da heap (elemento mais tardio na ordem do comparador) o coloca no início do sufixo; o invariante preserva a heap ativa e o sufixo ordenado.

## Buscas

- Sequencial: usa diretamente a coleção; pior caso O(n), melhor O(1).
- Binária: requer vetor auxiliar ordenado por ID; O(log n) comparações por consulta e O(n log n) para reconstruir o índice com Merge Sort de posições.
- Jump Search: requer o mesmo vetor ordenado. Com salto `m`, visita O(n/m) blocos e faz até O(m) buscas locais; `m≈√n` equilibra os termos e dá O(√n). Usa `floor(√n)`, com mínimo 1.
- Hash encadeado: a função multiplica o ID não negativo por `2654435761` e reduz módulo `M`. Inserção prepende um nó à lista do balde. Com distribuição uniforme e fator de carga α=N/M limitado, custo esperado de busca é O(1+α); no pior caso todos os IDs colidem e o custo é O(n). A métrica `colisoes` conta inserções em baldes já ocupados; `comparacoes` na consulta conta nós examinados, hit ou miss.

Hash usa capacidade `2N+1` por padrão. Experimentos podem escolher capacidade para aproximar α=0,25, 0,50 e 0,75. Consulta sequencial não constrói índice; binária/Jump incluem a preparação do vetor fora da região cronometrada no comando `bench-search`; preparação e consulta devem ser reportadas separadamente.

## Protocolo executável

`benchmark_ordenacao.py` compara os três algoritmos nos tamanhos 500, 2.000 e 8.000, cenários aleatório/ordenado/inverso/com empates e cinco repetições. Cada execução recarrega a mesma entrada da repetição; o cronômetro monotônico no C envolve apenas a ordenação. `benchmark_buscas.py` gera lotes com ao menos 1.000 consultas, metade presente, e passa a mesma sequência a cada método. O carregamento, preparação do índice e construção da hash ocorrem antes do trecho cronometrado. Os scripts preservam sementes e resultados brutos; `resumir_resultados.py` calcula mediana e MAD.

Os arquivos gerados para medir algoritmos são fixtures sintéticas sem pretensão de representar jogos reais. O catálogo demonstrativo é separado. Relatório final deve informar sistema, compilador, opções de compilação, unidade de tempo, limites e condições do ensaio. Para Q consultas sem atualização da coleção, discuta `Ttotal(Q)=Tpreparação+Q×Tconsulta`.
