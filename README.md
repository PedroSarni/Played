# Played

Catálogo pessoal de jogos desenvolvido para SSC0503 (ICC2). A base principal em [jogos.csv](dados/jogos.csv) mantém 8.002 jogos catalogados. O progresso pessoal foi reduzido a 160 jogos (2% da base); fora deles, status e horas estão zerados e a avaliação pessoal está vazia. `nota_geral` pertence ao catálogo; `minha_nota` é a avaliação pessoal e fica vazia quando `avaliado=0`.

## Iniciar

Compile o núcleo C e inicie a aplicação Django:

```sh
make -C core_c
./venv/bin/python interface/manage.py runserver
```

Se o ambiente virtual estiver em outro local, ative-o e use `python interface/manage.py runserver`. O núcleo também é compilado automaticamente na primeira solicitação se o executável não existir.

A interface permite consultar e filtrar o catálogo, gerar rankings e adicionar, editar ou remover a avaliação pessoal de um jogo existente. O catálogo permanece fixo pela interface; não há operações para cadastrar ou excluir jogos. A listagem é paginada em 50 itens. Django encaminha buscas, ordenações e avaliações ao executável C.

## Testes

```sh
make -C core_c test
./venv/bin/python interface/manage.py check
./venv/bin/python interface/manage.py test catalogo
```

Os testes Django exercitam a interface com os 8.002 registros da base local. Os testes de avaliação usam uma cópia temporária do CSV e verificam que a quantidade de jogos e os dados gerais do catálogo não mudam.

## Linha de comando C

```sh
core_c/played dados/jogos.csv list
core_c/played dados/jogos.csv get 6608 hash
core_c/played dados/jogos.csv find-name "Cthulhu"
core_c/played dados/jogos.csv report nota_geral merge
core_c/played dados/jogos.csv stats
```

Busca: `sequencial`, `binaria`, `salto`, `hash`. Critérios: `nota_geral`, `minha_nota`, `horas`, `ano`, `nome`. Ordenações: `insertion`, `merge`, `heap`. Notas, horas e ano são decrescentes; nome é crescente; empates usam ID crescente. O ranking pessoal inclui somente jogos avaliados. Status: `0` Não iniciado, `1` Jogando, `2` Finalizado.

Operações persistentes:

```sh
core_c/played dados/jogos.csv rate 68 4.5
core_c/played dados/jogos.csv rate 1 4.5 1
core_c/played dados/jogos.csv unrate 68
```

`rate ID NOTA` cria ou edita a avaliação pessoal de um jogo em andamento ou finalizado. No terminal, um terceiro argumento (`1` Jogando ou `2` Finalizado) registra o progresso quando o jogo está como Não iniciado; na interface, o jogador escolhe uma dessas opções na confirmação e a escolha é salva junto da nota. `unrate ID` limpa `minha_nota` e `avaliado`; nenhum deles exclui o jogo ou altera seu progresso. Cada comando lê o CSV, e as avaliações gravam o arquivo de volta. Evite mutações concorrentes no mesmo catálogo.

## Estrutura

- `core_c/`: modelo, CSV, operações internas da coleção, avaliações pessoais, índices, quatro buscas, três ordenações e hash encadeada, todos os algoritmos avaliados em C.
- `interface/`: projeto Django e página responsiva, integrada ao núcleo por subprocesso/JSON.
- `experimentos/`: gerador determinístico, benchmarks C, sumarização e notebook Jupyter.
- `dados/resultados/`: medições brutas, resumos por mediana/MAD e gráficos SVG.
- `docs/`: invariantes, complexidade, protocolo e interpretação dos resultados.

Os fixtures dos benchmarks são artificiais e separados do catálogo. Veja [análise dos algoritmos](docs/algoritmos.md) e [resultados experimentais](docs/resultados_experimentais.md).
