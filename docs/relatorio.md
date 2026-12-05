# Relatório do projeto Played

## Problema e funcionalidades

Played é um catálogo pessoal de jogos. Cada registro tem um ID, nome, gênero, plataforma, ano de lançamento, nota geral, nota pessoal, horas jogadas, status e indicação de avaliação. O programa lê e grava o catálogo em CSV.

O usuário pode cadastrar, alterar e remover jogos; listar o catálogo; consultar pelo ID; pesquisar por parte do nome; filtrar por gênero, plataforma ou status; avaliar e retirar uma avaliação; exportar o catálogo; gerar relatórios ordenados; e consultar estatísticas.

## Modelo e estruturas de dados

`Jogo`, declarado em `core_c/jogo.h`, representa um registro. O ID é inteiro, único, não negativo e imutável. A nota pessoal pode ser zero; `avaliado` distingue essa nota de uma avaliação ausente.

`Catalogo.itens` é um vetor dinâmico e contém os registros oficiais. A busca binária e a busca por salto usam `por_id`, um vetor auxiliar de posições ordenado pelo ID. A tabela hash usa encadeamento separado; cada nó guarda o ID e a posição correspondente em `itens`. Os índices não guardam ponteiros para os registros.

Ao cadastrar, o vetor pode ser realocado; a hash guarda posições, então continua apontando para os registros corretos. O índice ordenado é descartado e reconstruído na próxima busca binária ou por salto. Ao remover, os registros seguintes são deslocados uma posição, os índices da hash são ajustados e o índice ordenado é descartado. Alterar campos não muda o ID e não exige reconstruir os índices. O catálogo principal continua sendo a referência dos dados.

## Contratos e algoritmos

Uma chamada ao comparador conta uma comparação. Copiar um registro conta uma movimentação; uma troca com variável temporária conta três. Os contadores começam em zero em cada ordenação.

As três ordenações recebem registros `Jogo` e usam o mesmo comparador. Notas, horas e ano ficam em ordem decrescente; nomes ficam em ordem alfabética sem distinção entre maiúsculas e minúsculas. Empates são resolvidos pelo ID crescente. O relatório por nota pessoal inclui apenas jogos avaliados.

| Algoritmo | Contrato | Melhor caso | Caso médio | Pior caso | Espaço auxiliar |
|---|---|---:|---:|---:|---:|
| Insertion Sort | Insere cada jogo na posição correta do prefixo já ordenado | O(n) | O(n²) | O(n²) | O(1) |
| Merge Sort recursivo | Divide o vetor, ordena as metades e intercala | O(n log n) | O(n log n) | O(n log n) | O(n) mais pilha O(log n) |
| Heapsort | Heap máximo bottom-up; `sift_down` iterativo | O(n log n) | O(n log n) | O(n log n) | O(1) |

No Insertion Sort, antes de cada iteração, o prefixo anterior está ordenado e contém os mesmos registros. O Merge Sort intercala duas metades ordenadas, mantendo a ordem e os elementos do intervalo; sua recorrência é `T(n)=2T(n/2)+Θ(n)`, que pelo Método Mestre resulta em `Θ(n log n)`. No Heapsort, as subárvores dos filhos são heaps antes de cada descida; a raiz é trocada com o maior filho até restaurar a propriedade. A construção bottom-up custa O(n), e as extrações custam O(n log n).

As buscas retornam o registro ou `null` quando o ID não existe:

No Heapsort, a construção bottom-up faz mais trabalho nos níveis próximos da raiz, que têm poucos nós, e menos trabalho nos níveis próximos das folhas, que têm muitos nós. Somando as descidas por altura, o custo da construção é O(n); as extrações repetidas custam O(n log n).

| Busca | Organização e custo |
|---|---|
| Sequencial | Percorre `itens`; O(n) no pior caso. |
| Binária | Usa `por_id`; O(log n) por consulta. A preparação do índice custa O(n log n). |
| Salto | Usa o mesmo índice e blocos de tamanho aproximadamente √n; O(√n) por consulta. |
| Hash | Encadeamento separado; O(1+α) esperado sob dispersão uniforme e O(n) no pior caso, onde α=n/M. |

A busca binária mantém o ID, se presente, dentro do intervalo restante. A busca por salto descarta blocos cujo último ID é menor que a chave e procura no primeiro bloco possível. A busca hash consulta apenas o balde calculado e percorre a cadeia até encontrar o ID ou chegar ao fim. A tabela aceita inserção, consulta e remoção; colisões são contadas quando uma inserção entra em balde ocupado. A capacidade informada é respeitada; com encadeamento, não há posição que impeça inserções quando o fator de carga cresce.

## Interface e dados

As quatro buscas localizam jogos por ID na coleção principal. Inserção, alteração e remoção são cobertas nos testes; o ID é imutável e os índices são atualizados ou invalidados antes de serem usados novamente. O programa aceita catálogo vazio e libera a memória ao encerrar.

O README lista todos os comandos e seus argumentos. `docs/demo.md` apresenta uma sequência de demonstração. A base principal está em `dados/jogos.csv`; `experimentos/gerar_base.py` produz bases sintéticas para os experimentos. Os jogos sintéticos são fixtures e não representam o catálogo pessoal.

## Testes executados

O projeto inclui `core_c/test_core.c` e `core_c/test_cli.py`. Os casos do núcleo exercitam catálogo vazio e com registros, CSV inválido, duplicatas, ordenações com empates, colisões, remoções, buscas após alterações e liberação da base.

Nesta revisão, compilei o executável e o teste do núcleo com GCC/MinGW 6.3.0 usando `-std=c11 -O2 -Wall -Wextra -Wpedantic`; a compilação terminou sem avisos. Durante a reescrita, `test_core.exe` terminou com `core C: ok`, e uma verificação de interface cobriu cadastro, duplicata, edição, quatro buscas, três ordenações, avaliação, remoção, exportação e catálogo vazio. Depois da última simplificação da leitura CSV, a recompilação passou, mas o Windows Application Control bloqueou a execução dos binários; esses resultados anteriores não confirmam a versão final.

Não executei `test_cli.py` porque não há interpretador Python instalado neste ambiente. A tentativa de compilar os sanitizers terminou em erro interno do GCC 6.3.0 (`internal compiler error`); Valgrind não está disponível. Portanto, a verificação dinâmica de memória da versão final continua pendente.

## Protocolo e resultados experimentais

Os scripts em `experimentos/` comparam os três algoritmos de ordenação e as quatro buscas. O protocolo configurado usa bases de 500, 2.000 e 8.000 registros, entradas aleatórias, ordenadas, inversas e com empates para as ordenações, e lotes de pelo menos 1.000 consultas, metade presentes, para as buscas. Cada configuração usa pelo menos cinco repetições. A preparação de índice e hash é medida separadamente da consulta; as buscas recebem a mesma sequência de IDs. Os arquivos brutos e resumos estão em `dados/resultados/`, com gráficos SVG correspondentes.

Os resultados incluídos foram medidos em Linux com GCC 13.3.0 em 28/11/2026, antes desta reescrita dos módulos C. Eles são mantidos no pacote como resultados históricos, não como medições desta versão reescrita. Para produzir resultados correspondentes a esta versão, compile o projeto e rode os três comandos de experimentos do README. Não foram inventados resultados novos nesta revisão.

## Limitações

Os tempos dependem do compilador, do sistema e da máquina. No Windows, o relógio disponível no MinGW antigo tem resolução menor que o relógio monotônico usado em Linux. As medições antigas não descrevem o desempenho desta versão. A busca por salto depende do índice ordenado e a hash pode degradar para O(n) quando muitos IDs caem no mesmo balde.

## Referências e contribuições

- Cormen, T. H. et al. *Introduction to Algorithms*, 4ª edição. MIT Press, 2022.
- Knuth, D. E. *The Art of Computer Programming, Volume 3: Sorting and Searching*, 2ª edição. Addison-Wesley, 1998.

## Integrantes e Contribuições

- Pedro Artur Barberá Sarni (17918418) [Implementação dos Algoritmos de Busca + Interface Web]
- Breno de Sousa Cad (17881714) [Implementação dos Algoritmos de Ordenação + Construção dos Gráficos]
- Petrus de Oliveira de Pinheiro (17828241) [Implementação do Hash + Realização dos experimentos e análises]
