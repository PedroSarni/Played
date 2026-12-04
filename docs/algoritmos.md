# Algoritmos, estruturas e análise

## Modelo e invariantes

O vetor dinâmico `Catalogo.itens` é a única coleção oficial. Os índices guardam posições inteiras, não endereços, para que uma realocação do vetor não deixe ponteiros pendurados. O índice de buscas ordenadas por ID é uma permutação de todas as posições do vetor, em ordem crescente do ID; é invalidado após inserção ou remoção e reconstruído sob demanda. Alterações não podem mudar o ID, portanto não invalidam esse índice. A tabela hash guarda `{id, indice}`. O cadastro acrescenta um nó à lista do balde; a remoção desliga o nó encontrado por ID, prepara uma nova tabela com as posições compactadas e só então substitui a tabela anterior. Se uma alocação falhar, a coleção e os índices antigos continuam válidos.

`avaliado` informa se `minha_nota` existe. O valor zero é uma nota pessoal válida; jogos sem avaliação mantêm a nota ausente no CSV e JSON (`null`). `nota_geral` é independente e não é alterada ao avaliar um jogo.

## Ordenações

Os comparadores definem uma ordem total: notas, horas e ano em ordem decrescente; nome sem distinção de maiúsculas em ordem crescente; em todos os casos, empate por ID crescente. Cada chamada zera os contadores. Uma cópia de elemento conta como uma movimentação e uma troca com temporário conta três.

As ordenações são usadas nos relatórios da interface C/Django. Todas aplicam o mesmo comparador e mantêm cada registro inteiro junto, sem deslocar campos separadamente.

| Algoritmo | Função no sistema | Pré-condição | Melhor caso | Esperado | Pior caso | Espaço auxiliar |
|---|---|---|---:|---:|---:|---:|
| Insertion Sort | Referência simples para relatórios e benchmarks | Vetor de registros válidos; critério e desempate definidos | O(n), já ordenado | O(n²), permutação aleatória | O(n²) | O(1) |
| Merge Sort recursivo | Alternativa por divisão e conquista | Mesmo vetor e comparador usados nas demais ordenações | O(n log n) | O(n log n) | O(n log n) | O(n) vetor temporário + O(log n) pilha |
| Heapsort | Terceira alternativa de relatório e benchmark | Mesmo vetor e comparador; heap construída bottom-up | O(n log n) | O(n log n) | O(n log n) | O(1) |

No Insertion Sort, antes de inserir a posição `i`, o prefixo `[0,i)` já está ordenado; deslocam-se os elementos maiores que a chave e insere-se a chave no espaço aberto. Ao fim de cada iteração, o prefixo cresce ordenado. Em entrada ordenada, cada chave exige uma comparação e nenhum deslocamento, dando O(n); em ordem inversa, a soma dos deslocamentos é `1+2+...+(n-1)`, dando O(n²). Para permutação aleatória, o número esperado de inversões também é Θ(n²).

### Merge Sort

Para `n > 1`, a recursão divide o vetor em duas partes e intercala em tempo linear: `T(n)=2T(n/2)+Θ(n)`, com `T(1)=Θ(1)`. Pelo Teorema Mestre, com `a=2`, `b=2` e `f(n)=Θ(n)`, `n^(log_b a)=n`; estamos no caso 2 e `T(n)=Θ(n log n)`. Na intercalação, o invariante é que o prefixo já gravado contém, em ordem, os menores elementos das duas metades já consumidos. A cada passo escolhe-se o menor elemento disponível nas cabeças das metades. Ao esgotar uma metade, o restante da outra já está ordenado e é copiado. Assim, cada intervalo retornado fica ordenado e contém exatamente seus elementos originais.

### Heapsort

Para um índice `i`, pai é `(i-1)/2`, filho esquerdo `2i+1` e direito `2i+2`. A construção bottom-up chama `sift-down` nos nós internos de baixo para cima. Há O(n/2^h) nós de altura `h`; portanto o trabalho agregado é limitado por `Σ O((n/2^h)h)=O(n)`. A extração repetida custa O(log n), total O(n log n).

Invariante de `sift-down`: ao iniciar cada iteração, as subárvores dos filhos já são heaps válidas; o elemento na raiz é comparado com os filhos e trocado com o filho que vem depois na ordem final quando necessário. A raiz desce até satisfazer a propriedade de heap. A ordenação usa uma max-heap relativa ao comparador: a raiz é o elemento que deve ficar mais ao fim. O invariante global é que `[0, fim)` é a heap ativa e `[fim, n)` é o sufixo definitivo ordenado. Cada remoção da raiz a coloca no início do sufixo; o invariante preserva a heap ativa e o sufixo. Quando `fim=1`, todo o vetor está ordenado.

Exemplo da construção bottom-up para uma ordem numérica crescente: partindo de `[4, 1, 3, 2, 16, 9]`, o `sift-down` do índice 2 produz `[4, 1, 9, 2, 16, 3]`; o índice 1 produz `[4, 16, 9, 2, 1, 3]`; o índice 0 conclui a heap `[16, 4, 9, 2, 1, 3]`. Na primeira extração, troca-se 16 com o último elemento ativo e desce-se 3: `[9, 4, 3, 2, 1 | 16]`. Na segunda, troca-se 9 com 1 e desce-se 1: `[4, 2, 3, 1 | 9, 16]`. A barra separa a heap ativa do sufixo definitivo.

## Buscas

As quatro consultas localizam um registro por ID. A sequencial percorre a coleção; binária e salto usam `por_id`; hash percorre uma lista de encadeamento. Para binária e salto, o vetor auxiliar é preparado por Merge Sort antes das consultas. A tabela separa o custo de preparação do custo por consulta.

| Método | Função no sistema | Pré-condição/preparação | Melhor consulta | Esperado | Pior consulta | Espaço auxiliar |
|---|---|---|---:|---:|---:|---:|
| Sequencial | Acesso sem índice à coleção oficial | Nenhuma; percorre `itens` | O(1), primeiro registro | Θ(n) para posição uniforme de sucesso; Θ(n) em busca sem sucesso | O(n) | O(1) |
| Binária | Consulta exata pelo índice de posições | `por_id` ordenado; reconstrução O(n log n) | O(1), ID na posição central | O(log n) para chaves/consultas distribuídas | O(log n) | O(n) posições; até O(n) temporário durante a preparação |
| Salto | Consulta exata em bloco indexado | Mesmo `por_id`; salto `floor(√n)`, reconstrução O(n log n) | O(1), primeiro elemento do bloco inicial | O(√n) sob consultas distribuídas sem concentração em blocos | O(√n) | O(n) posições; até O(n) temporário durante a preparação |
| Hash encadeada | Consulta média por acesso a balde | Tabela de M baldes; `α=N/M`; encadeamento | O(1), balde vazio ou primeiro nó | O(1+α), sob hipótese de dispersão uniforme e α limitado | O(n), todos os IDs em um balde | Índice O(M+N); consulta O(1) |

Na busca sequencial, uma chave presente pode ser achada na primeira posição; uma ausente percorre todos os `n` registros. A média Θ(n) para sucesso supõe posição de sucesso uniforme. Busca binária mantém o intervalo de posições possíveis contendo a chave, ou prova que ele ficou vazio; cada comparação descarta pelo menos metade do intervalo, portanto usa O(log n) comparações no pior caso. A busca por salto mantém blocos consecutivos de tamanho `m=floor(√n)`, com mínimo 1. Salta até o primeiro bloco cujo último ID não é menor que a chave e percorre esse bloco. No pior caso, há O(n/m) saltos e O(m) comparações locais; escolher `m≈√n` dá O(√n). A análise não depende de uma média universal para consultas concentradas.

Na hash, a função multiplica o ID não negativo por `2654435761` em aritmética sem sinal e reduz módulo `M`; a colisão é resolvida por lista encadeada. `hash_inserir` prepende o nó do registro ao balde, `hash_buscar` percorre a lista e `hash_remover` usa um elo para retirar o nó sem perder o restante da cadeia. Inserção e consulta têm custo esperado O(1+α); remoção localiza o nó em O(1+α) esperado e O(n) no pior caso. Para a expectativa, assume-se distribuição aproximadamente uniforme dos IDs nos baldes e fator de carga controlado. A função é determinística e não oferece garantia contra chaves adversariais: se os `n` IDs caírem no mesmo balde, uma operação pode percorrer `n` nós. O espaço O(M+N) inclui o vetor de baldes e um nó por registro. `colisoes` é N menos o número de baldes ocupados e diminui quando se retira um nó de uma cadeia com outros elementos; `comparacoes` na busca conta os nós examinados, em sucesso ou ausência. A capacidade começa em `2N+1` ao carregar um CSV; cadastro incremental não a aumenta, portanto α pode crescer até uma nova carga ou construção da tabela.

Hash usa capacidade `2N+1` por padrão ao carregar a base. Experimentos podem escolher capacidade para aproximar α=0,25, 0,50 e 0,75, e exportam `alpha_real=N/M` junto ao alvo. Consulta sequencial não constrói índice; binária/Jump incluem a preparação do vetor fora da região cronometrada no comando `bench-search`. O script exporta preparação e execução em colunas separadas.

## Protocolo executável

`benchmark_ordenacao.py` compara os três algoritmos nos tamanhos 500, 2.000 e 8.000, cenários aleatório/ordenado/inverso/com empates e cinco repetições. Cada execução recarrega a mesma entrada da repetição; o cronômetro monotônico no C envolve apenas a ordenação. `benchmark_buscas.py` gera lotes com ao menos 1.000 consultas, metade presente, e passa a mesma sequência a cada método. Um SHA-256 da sequência é gravado em cada medição e conferido pelo sumarizador. O carregamento, preparação do índice e construção da hash ocorrem antes do trecho cronometrado. Os scripts preservam sementes e resultados brutos; `resumir_resultados.py` valida a matriz e calcula mediana e MAD.

Os arquivos gerados para medir algoritmos são fixtures sintéticas sem pretensão de representar jogos reais. O catálogo demonstrativo é separado. Relatório final deve informar sistema, compilador, opções de compilação, unidade de tempo, limites e condições do ensaio. Para Q consultas sem atualização da coleção, discuta `Ttotal(Q)=Tpreparação+Q×Tconsulta`.
