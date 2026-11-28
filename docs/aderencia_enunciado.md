# Auditoria de aderência ao enunciado SSC0503

Revisão do projeto contra `Enunciado_Projeto_Final_SSC0503.md` em 28/11/2026. Os requisitos dirigidos ao produto e à entrega foram verificados no código, nos testes e nos artefatos. A seção de apresentação descreve uma obrigação da equipe; ela não é uma funcionalidade do programa.

## Requisitos funcionais

| ID | Situação | Evidência |
|---|---|---|
| R1 — importar/exportar CSV | Atende | `core_c/jogo.c` valida e carrega CSV e exporta por gravação atômica; `core_c/test_core.c` e `core_c/test_cli.py` verificam aspas, campos e exportação. Formato documentado em `README.md`. |
| R2 — struct e campos | Atende | `Jogo` tem ID inteiro não negativo, nome textual, gênero/plataforma textuais, ano e métricas numéricas; validação em `jogo_validar`. |
| R3 — cadastrar/alterar/remover | Atende | CLI C oferece `add`, `update`, `remove`; ID permanece imutável e duplicatas são rejeitadas com mensagem. Testado por `test_core.c` e `test_cli.py`. A interface web preserva o catálogo e altera somente progresso/avaliações, conforme decisão anterior do projeto. |
| R4 — quatro mecanismos de consulta | Atende | Sequencial, binária, salto e hash em C; seleção por comando e tratamento de chave ausente. Os testes comparam os quatro após atualizações. |
| R5 — três ordenações e desempate | Atende | Insertion Sort, Merge Sort recursivo e Heapsort em relatórios; critérios comuns e desempate por ID crescente. |
| R6 — resultados/medições em CSV | Atende | Exportação do catálogo e dados brutos/resumos experimentais em CSV; os métodos recebem a mesma sequência de consultas e as ordenações cópias idênticas. |
| R7 — entradas inválidas e memória | Atende nos casos exercitados | Validação de campos, IDs e CSV; falha de leitura/alocação retorna erro e a carga/remoção preserva o estado anterior quando a preparação falha. Testes funcionais e AddressSanitizer/UBSan executados; ver limitações abaixo para LeakSanitizer. |

## Estruturas, algoritmos e consistência

| Requisito | Situação | Evidência |
|---|---|---|
| Coleção principal e índices coerentes após mutações | Atende | `Catalogo.itens` é a coleção canônica; índice ordenado por ID é invalidado e reconstruído; hash guarda índices e remove nós por chave. Invariantes em `docs/algoritmos.md`. |
| 3 ordenações: elementar, recursiva e heapsort bottom-up | Atende | Implementadas em `core_c/ordenacao.c`; análise de custos, recorrência de Merge Sort, invariantes e exemplo de construção/duas extrações do heap em `docs/algoritmos.md`. |
| 3 buscas e hash com inserção/consulta/remoção | Atende | Hash encadeada, colisões deliberadas e busca depois de remoção; fator de carga `N/M`, custo esperado e pior caso documentados. |
| Demonstrar carregamento, consultas, atualização, relatório, remoção e consultas posteriores; base vazia | Atende por testes automatizados | `make -C core_c test` executa testes do núcleo e CLI, incluindo conjunto vazio, um registro, duplicidade, ausência, colisões e atualizações. `docs/demo.md` descreve execução manual. |

## Análise e experimentos

| Requisito | Situação | Evidência |
|---|---|---|
| Complexidade de cada implementação, pré-condições, espaço, recorrência e invariantes | Atende | `docs/algoritmos.md`; inclui hipóteses do custo médio do hash e da busca por salto. |
| Três tamanhos comuns, cenários de ordenação, IDs regulares/lacunas, consultas pareadas | Atende | Scripts em `experimentos/`; 500, 2.000 e 8.000 registros, quatro cenários de ordenação, 1.000 consultas (metade presente), mesmos lotes por método. |
| Cinco repetições, sementes, mediana e dispersão | Atende | Geradores determinísticos e sumarizador validam o protocolo e calculam mediana e MAD. |
| Preparação separada, relógio, operações, colisões e fator de carga real | Atende | Medição C com `CLOCK_MONOTONIC`; CSVs separam preparação/consulta e registram comparações, movimentações, colisões, alvo e `alpha_real`. |
| Tabelas e três gráficos com interpretação | Atende | CSVs brutos/resumidos e três SVG em `dados/resultados/`; discussão em `docs/resultados_experimentais.md`. |

## Entrega e pontos que exigem confirmação da equipe

- O README contém instalação, execução, testes e comandos de benchmarks; `docs/demo.md` dá uma sequência de demonstração segura sobre uma cópia do catálogo. O projeto pode ser compilado pelo terminal com `make`.
- Foi preparado o pacote ZIP reproduzível `Played_SSC0503.zip`, sem ambientes virtuais nem executáveis locais.
- **Pendente da equipe:** confirmar grupo de 2 ou 3 pessoas, nomes completos e correspondência dos autores/aliases vistos no Git; registrar contribuições individuais, inclusive as feitas fora do Git.
- **Pendente da equipe:** acrescentar as referências realmente consultadas e declarar a origem/licença de código reaproveitado, ou confirmar que não houve trechos reaproveitados. O repositório não permite inferir isso com segurança.
- **Pendente da equipe:** ensaiar e realizar a apresentação de 10 minutos com todos os integrantes e preparar respostas às perguntas. Isto depende dos estudantes e não é substituído por código ou documentação.

## Limitações verificadas

- Os benchmarks são sintéticos e os tempos caracterizam apenas a máquina indicada no relatório.
- O núcleo C usa interfaces POSIX; Windows nativo não foi validado.
- A suíte C e Django passa; neste ambiente, o Python não conseguiu iniciar o executável C como subprocesso por uma restrição de execução, embora o binário rode diretamente e os testes do núcleo passem. A suíte CLI automatizada deve ser repetida num terminal local sem essa restrição antes da entrega.
- AddressSanitizer e UndefinedBehaviorSanitizer passam com `ASAN_OPTIONS=detect_leaks=0`; LeakSanitizer não inicializa neste ambiente e Valgrind não está disponível.
