# Played

Played é um catálogo pessoal de jogos feito em C. O programa lê e grava um CSV e permite cadastrar, editar, remover, pesquisar, avaliar e listar jogos. Também gera relatórios ordenados e estatísticas.

## Compilar e executar

É necessário um compilador C11. No Linux ou macOS, a partir da pasta do projeto:

```sh
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -o core_c/played core_c/main.c core_c/jogo.c core_c/busca.c core_c/hash.c core_c/ordenacao.c -lm
core_c/played dados/jogos.csv stats
core_c/played dados/jogos.csv get 68 hash
core_c/played dados/jogos.csv report nota_geral merge
```

No Windows com MinGW, use o mesmo comando e troque a saída para `core_c/played.exe`. O código não depende de extensões de editor. Também há um Makefile para quem tem `make`:

```sh
make -C core_c
make -C core_c test
```

## Comandos

Todos os comandos recebem primeiro o caminho do CSV. O formato dos dez campos é `id,nome,genero,plataforma,ano_lancamento,nota_geral,minha_nota,horas_jogadas,status,avaliado`. O ID é único, inteiro e não negativo. Status: `0` não iniciado, `1` jogando e `2` finalizado. Nota pessoal não avaliada fica vazia no CSV.

```text
list
get ID [sequencial|binaria|salto|hash]
find-name TEXTO
filter genero|plataforma|status VALOR
add ID NOME GENERO PLATAFORMA ANO NOTA_GERAL HORAS STATUS
update ID NOME GENERO PLATAFORMA ANO NOTA_GERAL NOTA_PESSOAL|- HORAS STATUS AVALIADO
remove ID
rate ID NOTA [STATUS [HORAS]]
unrate ID
export ARQUIVO.csv
report nota_geral|minha_nota|horas|ano|nome insertion|merge|heap
stats
bench-search METODO consultas.txt [CAPACIDADE_HASH]
```

Os comandos `add`, `update`, `remove`, `rate` e `unrate` salvam no arquivo recebido no início da linha de comando. `rate` aceita o status opcional (1 jogando, 2 finalizado); ao informar horas, use status 0 para manter o progresso atual. As horas substituem o total registrado. Use uma cópia do CSV para demonstrações.

## Demonstração e experimentos

`docs/demo.md` contém uma sequência completa para demonstrar a interface. Os scripts em `experimentos/` geram bases artificiais, executam cinco ou mais repetições e gravam os resultados em `dados/resultados/`.

```sh
python3 experimentos/benchmark_ordenacao.py --repeticoes 5
python3 experimentos/benchmark_buscas.py --repeticoes 5 --consultas 1000
python3 experimentos/resumir_resultados.py
```

Os scripts e o alvo `make test` precisam de Python 3; os benchmarks também precisam de GNU Make para compilar o executável. Os CSVs e gráficos já incluídos estão descritos em `docs/resultados_experimentais.md`. A análise do problema, estruturas, algoritmos, corretude, complexidade, testes e limitações está em `docs/relatorio.md`.

## Conteúdo do pacote

- `core_c/`: fontes C, cabeçalhos, Makefile e testes.
- `dados/`: catálogo e resultados CSV e gráficos SVG.
- `experimentos/`: geração de bases, benchmarks e resumo dos resultados.
- `docs/`: demonstração, resultados e relatório.

## Integrantes e Contribuições

- Pedro Artur Barberá Sarni (17918418) [Implementação dos Algoritmos de Busca + Interface Web]
- Breno de Sousa Cad (17881714) [Implementação dos Algoritmos de Ordenação + Construção dos Gráficos]
- Petrus de Oliveira de Pinheiro (17828241) [Implementação do Hash + Realização dos experimentos e análises]

