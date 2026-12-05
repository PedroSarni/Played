# Relatório do projeto Played

## Problema, usuários e funcionalidades

Played é um catálogo pessoal de jogos. Cada `Jogo` possui ID inteiro único e não negativo, nome, gênero, plataforma, ano de lançamento, nota geral, nota pessoal opcional, horas jogadas, status e indicação de avaliação. O programa em C carrega e exporta CSV, cadastra, altera campos não identificadores, remove, consulta por ID, filtra e pesquisa por nome, calcula estatísticas e gera relatórios ordenados.

## Modelo e consistência dos índices

`Catalogo.itens` é o vetor dinâmico de registros oficiais. A tabela hash de encadeamento guarda o ID e o índice atual no vetor; ela não conserva ponteiros que possam ficar pendentes após `realloc`. A busca binária e a busca por salto compartilham `por_id`, um vetor auxiliar de posições ordenado pelo ID. O relatório por critério ordena uma cópia de `Jogo`, sem alterar a coleção principal.

O cadastro invalida o vetor `por_id` e inclui o novo ID na hash. A alteração não muda o ID nem a posição do registro, portanto não invalida índices por ID. A remoção retira o nó da hash, decrementa os índices que apontavam para posições posteriores e invalida `por_id`. A próxima busca binária ou por salto reconstrói o vetor em O(n log n); reconstruir a hash custa O(n+M), sendo M sua capacidade. Nenhum índice mantém ponteiros para posições antigas.

## Contratos e ordenações

Todas as ordenações recebem o mesmo tipo (`Jogo`) e usam `jogo_comparar`: nota geral, nota pessoal, horas e ano em ordem decrescente; nome em ordem alfabética crescente; ID crescente como desempate final. O relatório por nota pessoal inclui somente jogos avaliados. A cópia para o relatório fica fora do trecho cronometrado.

| Algoritmo | Função no sistema | Pré-condições | Melhor | Esperado/médio | Pior | Espaço auxiliar | Observações |
|---|---|---|---:|---:|---:|---|---|
| Insertion Sort | Referência simples para o relatório e comparação experimental | Vetor de `Jogo`; comparador total e consistente | O(n) em entrada já ordenada | O(n²) para permutação aleatória | O(n²) | O(1) | Estável para chaves iguais; deslocamentos tornam inversões caras. |
| Merge Sort | Alternativa recursiva para o mesmo relatório | Vetor de `Jogo`; memória temporária de n registros disponível | O(n log n) | O(n log n) | O(n log n) | O(n) mais pilha O(log n) | Divide em metades e intercala; neste sistema o desempate por ID torna a ordem total. |
| Heapsort | Terceira alternativa para o mesmo relatório | Vetor de `Jogo`; comparador total e consistente | O(n log n) | O(n log n) | O(n log n) | O(1) | Heap máxima in-place; construção O(n) e extrações O(n log n). |

Para Insertion Sort, o caso esperado pressupõe uma ordem de entrada aleatória; o melhor caso ocorre quando os elementos já estão na ordem do comparador. Merge Sort não depende da distribuição de entrada. Heapsort mantém O(n log n) para todas as entradas. Cada comparação contada é uma chamada ao comparador. Cada cópia de registro conta uma movimentação e cada troca com temporário conta três.

### Merge Sort: recorrência e corretude

Para n > 1, a implementação recursa em duas metades, intercala em tempo linear e usa caso base constante:

`T(n) = 2T(n/2) + Θ(n)`, com `T(1)=Θ(1)`.

No Método Mestre, a=2, b=2 e `f(n)=Θ(n)`. Como `n^(log_b a)=n`, aplica-se o caso 2: `T(n)=Θ(n log n)`. Em cada chamada, a intercalação de dois intervalos ordenados produz um intervalo ordenado com os mesmos registros; por indução nas metades, o vetor final preserva todos os registros e satisfaz o comparador.

### Heapsort: construção e extrações

Uma heap máxima é uma árvore binária completa em que cada pai é pelo menos tão prioritário quanto seus filhos segundo o comparador. Em vetor indexado a partir de zero, os filhos de i são `2i+1` e `2i+2`; o pai de i>0 é `floor((i-1)/2)`. Os nós de índice `floor(n/2)` até `n-1` são folhas. Por isso a construção bottom-up começa no último nó não folha, `floor(n/2)-1`, e aplica `sift_down` até a raiz: quando cada nó é processado, as subárvores de seus filhos já são heaps.

Exemplo com prioridades numéricas e vetor inicial `[4, 10, 3, 5, 1]`:

```text
Árvore inicial:          Último nó não folha: índice 1 (valor 10)
          4              sift_down(1): filhos 5 e 1; não troca
        /   \
      10     3            Processa índice 0 (valor 4):
     /  \
    5    1                troca 4 com 10: [10, 4, 3, 5, 1]
                          continua no índice 1 e troca 4 com 5:
                          [10, 5, 3, 4, 1]

Heap máxima construída: [10, 5, 3, 4, 1]
```

Cada extração troca a raiz com o último elemento da região ativa, reduz a heap ativa em um e restaura a heap máxima por `sift_down`. O sufixo à direita já fica na ordem definitiva:

```text
1ª extração: troca 10 e 1  -> [1, 5, 3, 4 | 10]
             sift_down     -> [5, 4, 3, 1 | 10]
2ª extração: troca 5 e 1   -> [1, 4, 3 | 5, 10]
             sift_down     -> [4, 1, 3 | 5, 10]
                              heap ativa | sufixo ordenado
```

O invariante durante a ordenação é: a região ativa é uma heap máxima e o sufixo é crescente no vetor final, contém os maiores elementos já extraídos e cada elemento do sufixo é pelo menos tão prioritário quanto qualquer elemento ainda ativo. A troca da raiz coloca o máximo na próxima posição final; `sift_down` restaura a heap ativa, preservando esse invariante.

Um `sift_down` isolado pode percorrer altura `O(log n)`. Para a construção, porém, nós de altura h são no máximo proporcional a `n/2^(h+1)`, e cada um trabalha proporcionalmente a h. Assim, o trabalho total é limitado por uma constante vezes:

`Σ(h≥0) (n/2^(h+1))·h = n·Σ(h≥0) h/2^(h+1) = n`.

A série geométrica ponderada converge para 1; logo a construção bottom-up custa O(n). Depois dela há n−1 extrações, cada uma com `sift_down` de O(log n), totalizando O(n log n) para o Heapsort completo.

## Buscas e hash

As quatro rotinas retornam o registro lógico correspondente ao ID ou indicam ausência. Os métodos sequencial, binário e salto comparam IDs; na hash, a métrica de comparações conta os IDs examinados nas cadeias.

| Busca | Função no sistema | Pré-condições | Melhor | Esperado/médio | Pior | Espaço auxiliar | Observações |
|---|---|---|---:|---:|---:|---|---|
| Sequencial | Consulta direta à coleção oficial | Nenhuma ordenação necessária | O(1) | O(n) para posição uniforme entre registros; ausência examina n | O(n) | O(1) | Simples e sem custo de preparação. |
| Binária | Consulta em `por_id` | Índice completo e crescente por ID | O(1) | O(log n) | O(log n) | O(n) para o índice | Preparar/reconstruir `por_id` custa O(n log n); cada consulta mantém a chave, se presente, no intervalo restante. |
| Por salto | Consulta em blocos de `por_id` | Índice completo e crescente por ID; salto s>0 | O(1) | O(s+n/s), aproximadamente O(√n) com s≈√n e posições uniformes | O(s+n/s) | O(n) para o índice, O(1) por consulta | Descarta blocos pelo último ID e percorre o primeiro bloco candidato. Com salto ≈√n, pior caso O(√n). |
| Hash (encadeamento) | Acesso por balde calculado do ID | Tabela construída, capacidade M>0 | O(1) | O(1+α) sob hashing uniforme simples, α=N/M | O(n) | O(n+M) | Busca só a cadeia do balde; chaves concentradas podem formar uma cadeia única. |

Na hash, inserção, consulta e remoção custam O(1+α) esperado sob a hipótese de dispersão uniforme simples e O(n) no pior caso. Construir a tabela custa O(n+M), espaço O(n+M). A função é `id % M`; colisão é contada uma vez quando um registro é inserido num balde já ocupado, isto é, a soma dos excessos `max(0, tamanho_da_cadeia−1)`. Consultas contam separadamente os nós/IDs examinados. A remoção religa a lista e decrementa a contagem de excesso quando retira elemento de cadeia com colisão. Não há limite de ocupação para encadeamento; a capacidade cheia não impede inserções.

Para Q consultas numa base sem atualizações, compare `Ttotal(Q)=Tpreparação+Q×Tconsulta`. Alterações na coleção invalidam ou ajustam os índices; reconstrução tem custo explícito acima.

## Interface, validação e testes

O CSV possui cabeçalho documentado e dez campos; nomes, gênero e plataforma usam aspas e aspas duplicadas segundo o formato CSV. Conversores estritos verificam consumo completo, faixa, overflow e finitude. IDs, ano, status e flags são inteiros validados; notas e horas rejeitam `NaN` e infinitos. Um campo inválido impede a carga inteira e informa a linha problemática.

`make -C core_c test` executa os testes em C e na CLI. A cobertura inclui catálogo vazio e unitário, valores numéricos inválidos e válidos, CSV malformado, ID duplicado, empates e preservação dos campos no relatório, colisão deliberada, cadastro, alteração, remoção e consultas por todos os quatro métodos depois de mudanças. A demonstração reproduzível está em [demo.md](demo.md).

Na validação atual, a compilação limpa com GCC 13.3.0 (`-std=c11 -O2 -Wall -Wextra -Wpedantic`) não gerou warnings. `test_core` e `test_cli.py` passaram, incluindo os casos de conversão estrita. Os scripts de benchmark também validam ordem, desempate, preservação dos registros, tamanho dos lotes, metade de hits, repetição e identidade das sequências de consultas.

## Protocolo e resultados experimentais atuais

Os novos CSVs foram gerados em 05/12/2026, depois da compilação limpa dos fontes atuais. Ambiente: Linux 7.0.0-44-generic x86_64; GCC 13.3.0, `-std=c11 -O2 -Wall -Wextra -Wpedantic`; Python 3.12.3 para geração/verificação; AMD Ryzen 7 5825U. O C usa `CLOCK_MONOTONIC`, portanto mede tempo decorrido (wall clock), em nanossegundos. Leitura do CSV, geração, preparação da cópia para ordenar, carregamento das consultas e saída JSON ficam fora da região cronometrada. O índice ordenado ou hash é medido separadamente. Cada ordenação recebe os mesmos registros originais da configuração.

Foram feitas cinco repetições por combinação, com sementes gravadas nos CSVs. Os resumos apresentam mediana e MAD (desvio absoluto mediano). Tamanhos de ordenação: 500, 2.000 e 8.000; cenários aleatório, ordenado, inverso e com empates. Buscas: os mesmos três tamanhos, IDs regulares e com lacunas, lotes de 1.000 consultas (500 presentes e 500 ausentes) iguais entre os métodos. A hash também foi medida em α-alvo 0,25, 0,50 e 0,75, com IDs concentrados deliberadamente no caso de maior carga.

Ordenação aleatória, tempo mediano (MAD), em ms:

| n | Insertion | Merge | Heapsort |
|---:|---:|---:|---:|
| 500 | 1,022 (0,023) | 0,284 (0,022) | 0,262 (0,000) |
| 2.000 | 19,668 (0,768) | 1,507 (0,098) | 1,344 (0,184) |
| 8.000 | 266,509 (1,357) | 6,059 (0,597) | 9,404 (0,114) |

Insertion Sort cresce rapidamente em entrada aleatória, compatível com O(n²), mas foi muito rápido em entrada já ordenada. Merge Sort e Heapsort escalaram melhor nos três tamanhos; pequenas diferenças de tempo entre eles dependem desta máquina e das entradas. As contagens de comparações e movimentações de todos os cenários estão em `resumo_ordenacoes.csv`.

Buscas com IDs em lacunas, n=8.000 e 1.000 consultas; tempo mediano (MAD) em ms. A preparação está separada:

| Método | Consulta | Preparação | Comparações medianas no lote |
|---|---:|---:|---:|
| Sequencial | 4,665 (0,040) | 0 | 5.991.117 |
| Binária | 0,062 (0,005) | 0,695 (0,132) | 12.003 |
| Salto | 0,132 (0,005) | 0,694 (0,085) | 90.530 |
| Hash | 0,026 (0,003) | 0,357 (0,010) | 786 |

No cenário hash concentrado com n=8.000, α real foi 0,25, 0,50 e 0,749977. As duas primeiras configurações tiveram zero colisões e 500 comparações medianas (as consultas presentes); α≈0,75 teve 7.999 colisões e 5.983.342 comparações medianas. A consulta mediana foi 0,019 ms (MAD 0,000), 0,018 ms (MAD 0,000) e 5,631 ms (MAD 0,012), respectivamente. O caso concentrado evidencia a degradação possível do encadeamento; não representa dispersão uniforme.

Os dados brutos, resumos e os três gráficos gerados a partir deles estão em `dados/resultados/`. Rode os comandos do README para reproduzir. Os resultados são medições desta versão, não substituem a análise assintótica.

## Limitações, referências e contribuições

Os tempos caracterizam apenas o ambiente informado. A busca hash pode chegar a O(n) em caso de concentração; busca binária e salto dependem da reconstrução do índice por ID. As fixtures sintéticas ajudam a controlar distribuições, mas não representam todo perfil de uso de um catálogo real.

Referências: Cormen, T. H. et al., *Introduction to Algorithms*, 4ª edição, MIT Press, 2022; Knuth, D. E., *The Art of Computer Programming, Volume 3: Sorting and Searching*, 2ª edição, Addison-Wesley, 1998. O código foi implementado pelo grupo em C; Python é usado apenas para gerar fixtures, validar saídas, resumir e desenhar os resultados.

- Pedro Artur Barberá Sarni (17918418): algoritmos de busca e interface web.
- Breno de Sousa Cad (17881714): algoritmos de ordenação e gráficos.
- Petrus de Oliveira de Pinheiro (17828241): hash, experimentos e análises.
