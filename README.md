# Played

Catálogo pessoal de jogos desenvolvido para SSC0503 (ICC2). A base principal em [jogos.csv](dados/jogos.csv) mantém 8.002 jogos catalogados. Atualmente 161 jogos (2,01% da base) têm progresso diferente de Não iniciado. Ao avaliar um jogo ainda Não iniciado, o jogador confirma se está jogando ou se já finalizou, atualizando o progresso. `nota_geral` pertence ao catálogo; `minha_nota` é a avaliação pessoal e fica vazia quando `avaliado=0`.

## Instalação e execução

Com Python 3.10 ou posterior, Django instalado e um compilador C com `make` (ambiente POSIX):

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r interface/requirements.txt
make -C core_c
python interface/manage.py runserver
```

No Windows PowerShell, ative `.venv\Scripts\Activate.ps1` antes dos comandos seguintes. O núcleo também é compilado automaticamente na primeira solicitação Django se o executável não existir. O código C usa interfaces POSIX; a compilação em Windows nativo não foi validada.

O CSV usa uma linha de cabeçalho seguida por uma linha por jogo, nesta ordem: `id,nome,genero,plataforma,ano_lancamento,nota_geral,minha_nota,horas_jogadas,status,avaliado`. Campos textuais seguem o escaping CSV: quando contêm vírgula ou aspas, ficam entre aspas e uma aspa interna é duplicada. ID deve ser inteiro não negativo e único; `nota_geral` e `horas_jogadas` são numéricos; `minha_nota` pode ficar vazia somente quando `avaliado=0`. Status é `0` (Não iniciado), `1` (Jogando) ou `2` (Finalizado); `avaliado` é `0` ou `1`.

A interface Django permite consultar e filtrar o catálogo, gerar rankings e adicionar, editar ou remover a avaliação pessoal de um jogo existente. Por decisão do projeto, a interface Django não cadastra nem exclui registros do catálogo. A listagem é paginada em 50 itens. Django encaminha buscas, ordenações e avaliações ao executável C.

## Problema e funcionalidades

O projeto organiza um catálogo amplo em CSV e permite consultar jogos por ID ou nome, filtrar por gênero, plataforma e progresso, ordenar relatórios e manter progresso e avaliações pessoais. O núcleo C mantém o vetor principal e seus índices de busca ordenada e hash; a interface Django consome essas operações por subprocesso e JSON.

## Testes

```sh
make -C core_c test
python interface/manage.py check
python interface/manage.py test catalogo
```

Os testes Django exercitam a interface com os 8.002 registros da base local. Os testes de avaliação usam uma cópia temporária do CSV e verificam que a quantidade de jogos e os dados gerais do catálogo não mudam.

## Operações do catálogo pelo executável C

O executável aceita operações persistentes. Nomes com espaços devem ficar entre aspas no terminal. `add` cria um registro sem avaliação pessoal; `update` recebe todos os campos mutáveis e usa `-` para limpar `minha_nota`. O ID é informado como chave e não pode ser alterado. `status` aceita `0` (não iniciado), `1` (jogando) ou `2` (finalizado). `avaliado` aceita `0` ou `1`.

```sh
core_c/played dados/jogos.csv add 9000 "Novo jogo" "Ação" "PC" 2025 4.5 0 0
core_c/played dados/jogos.csv update 9000 "Nome editado" "Ação" "PC" 2025 4.6 - 0 0 0
core_c/played dados/jogos.csv remove 9000
core_c/played dados/jogos.csv export dados/catalogo_exportado.csv
```

O cadastro insere o registro na tabela hash e invalida o índice ordenado por ID. A edição conserva o ID e não altera esses índices. A remoção desliga o nó da cadeia hash pelo ID, compacta a coleção e prepara uma nova hash para atualizar as posições; o índice ordenado é invalidado. As alterações só são gravadas após a validação, por substituição atômica do CSV. `export` grava um CSV compatível com a importação e não altera o catálogo de origem.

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
- `experimentos/`: gerador determinístico, benchmarks C, sumarização e notebook auxiliar.
- `dados/resultados/`: medições brutas, resumos por mediana/MAD e gráficos SVG.
- `docs/`: invariantes, complexidade, protocolo e interpretação dos resultados.

Os fixtures dos benchmarks são artificiais e separados do catálogo. Os scripts experimentais usam apenas a biblioteca padrão do Python. O notebook `experimentos/resultados.ipynb` é opcional, requer Jupyter (`python -m pip install jupyter`) e lê os resumos atuais dos CSVs. Para reproduzir as medições e gráficos:

```sh
python experimentos/benchmark_ordenacao.py --repeticoes 5
python experimentos/benchmark_buscas.py --repeticoes 5 --consultas 1000
python experimentos/resumir_resultados.py
```

Veja [análise dos algoritmos](docs/algoritmos.md) e [resultados experimentais](docs/resultados_experimentais.md).

## Limitações

- A interface Django mantém avaliações; cadastro e remoção estrutural do catálogo estão disponíveis na linha de comando C.
- Cada comando lê o CSV inteiro. Não há bloqueio para coordenar gravações simultâneas; execute uma mutação por vez.
- O núcleo C usa interfaces POSIX. A compilação nativa em Windows não foi validada.
- Os benchmarks usam dados sintéticos e medem este ambiente; os tempos não estimam diretamente a experiência na base real.

## Integrantes, referências e ferramentas

O histórico Git registra Pedro Sarni no commit inicial e em melhorias posteriores na interface e avaliação; Petrus em um commit descrito como design da interface; e Breno Cad/`brenocad77` em atualizações da base e integrações. O histórico não detalha as tarefas de cada integrante nem confirma se os dois identificadores de Breno são a mesma pessoa. A equipe deve confirmar os nomes completos, mapear esses registros aos integrantes e acrescentar contribuições feitas fora do Git.

Não encontrei referências bibliográficas nem créditos de código externo no repositório. A equipe deve listar as fontes realmente consultadas e identificar a origem/licença de trechos reaproveitados ou declarar que não houve reaproveitamento, se isso for confirmado. A revisão e as correções desta etapa tiveram assistência do OpenAI Codex; registrem o uso conforme a política da disciplina.
