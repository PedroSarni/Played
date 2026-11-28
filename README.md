# Played

Catálogo pessoal de jogos desenvolvido para SSC0503 (ICC2). A base principal em [jogos.csv](dados/jogos.csv) contém 8.000 jogos. `nota_geral` é a referência do catálogo; `minha_nota` é a avaliação pessoal e fica vazia quando `avaliado=0`.

## Iniciar

Compile o núcleo C e inicie a aplicação Django:

```sh
make -C core_c
./venv/bin/python interface/manage.py runserver
```

Se o ambiente virtual estiver em outro local, ative-o e use `python interface/manage.py runserver`. O núcleo também é compilado automaticamente na primeira solicitação se o executável não existir.

A interface permite buscar por ID usando os quatro métodos, pesquisar por nome, filtrar por gênero/plataforma/status, gerar rankings, consultar estatísticas, cadastrar, editar e remover jogos. A listagem é paginada em 50 itens. Django encaminha as operações avaliadas ao executável C; não reimplementa algoritmos em Python.

## Testes

```sh
make -C core_c test
./venv/bin/python interface/manage.py check
./venv/bin/python interface/manage.py test catalogo
```

Os testes Django exercitam a interface com os 8.000 registros reais da base local. O teste de CRUD usa uma cópia temporária do CSV, preservando o catálogo original.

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
core_c/played dados/jogos.csv add 9001 "Jogo" "RPG" "PC" 2024 4.2 vazio 0 0
core_c/played dados/jogos.csv set 9001 status 1
core_c/played dados/jogos.csv remove 9001
```

Cada comando lê o CSV; mutações gravam o arquivo de volta. Evite mutações concorrentes no mesmo catálogo.

## Estrutura

- `core_c/`: modelo, CSV, CRUD, índices, quatro buscas, três ordenações e hash encadeada, todos os algoritmos avaliados em C.
- `interface/`: projeto Django e página responsiva, integrada ao núcleo por subprocesso/JSON.
- `experimentos/`: gerador determinístico, benchmarks C, sumarização e notebook Jupyter.
- `dados/resultados/`: medições brutas, resumos por mediana/MAD e gráficos SVG.
- `docs/`: invariantes, complexidade, protocolo e interpretação dos resultados.

Os fixtures dos benchmarks são artificiais e separados do catálogo. Veja [análise dos algoritmos](docs/algoritmos.md) e [resultados experimentais](docs/resultados_experimentais.md).
