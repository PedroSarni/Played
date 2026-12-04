# Roteiro de demonstração

Faça as alterações numa cópia temporária para preservar o catálogo pessoal:

```sh
cp dados/jogos.csv /tmp/played-demo.csv
core_c/played /tmp/played-demo.csv stats
core_c/played /tmp/played-demo.csv get 68 sequencial
core_c/played /tmp/played-demo.csv get 68 binaria
core_c/played /tmp/played-demo.csv get 68 salto
core_c/played /tmp/played-demo.csv get 68 hash
core_c/played /tmp/played-demo.csv update 68 "Nome editado para demonstracao" Acao PC 2025 4.5 4.0 2 2 1
core_c/played /tmp/played-demo.csv report minha_nota heap
core_c/played /tmp/played-demo.csv remove 68
core_c/played /tmp/played-demo.csv get 68 hash
```

O ID 68 existe na base atual. O último comando informa que a chave não foi encontrada, como esperado após a remoção. Para uma demonstração que deixe a cópia vazia, use um CSV de um único registro:

```sh
printf 'id,nome,genero,plataforma,ano_lancamento,nota_geral,minha_nota,horas_jogadas,status,avaliado\n1,"Jogo","Teste","PC",2025,4.0,,0,0,0\n' > /tmp/played-vazio.csv
core_c/played /tmp/played-vazio.csv remove 1
core_c/played /tmp/played-vazio.csv stats
```

Para executar os testes e reproduzir tabelas e gráficos:

```sh
make -C core_c test
python3 experimentos/benchmark_ordenacao.py --repeticoes 5
python3 experimentos/benchmark_buscas.py --repeticoes 5 --consultas 1000
python3 experimentos/resumir_resultados.py
```
