# Roteiro de demonstração

Execute a partir da raiz do projeto. As alterações são feitas em cópias temporárias. O ID 68 existe na base entregue.

## 1. Carregar e selecionar um jogo

```sh
cp dados/jogos.csv /tmp/played-demo.csv
core_c/played /tmp/played-demo.csv stats
core_c/played /tmp/played-demo.csv get 68 sequencial
```

O campo `total` em `stats` informa quantos registros foram carregados. O comando seguinte mostra o registro escolhido e seu conteúdo inicial.

## 2. Consultar pelos quatro métodos

```sh
core_c/played /tmp/played-demo.csv get 68 sequencial
core_c/played /tmp/played-demo.csv get 68 binaria
core_c/played /tmp/played-demo.csv get 68 salto
core_c/played /tmp/played-demo.csv get 68 hash
```

Os quatro comandos devem imprimir o mesmo objeto JSON.

## 3. Alterar e consultar novamente

O formato de `update` é `update ID NOME GENERO PLATAFORMA ANO NOTA_GERAL NOTA_PESSOAL|- HORAS STATUS AVALIADO`. Este exemplo muda os campos não identificadores do jogo 68:

```sh
core_c/played /tmp/played-demo.csv update 68 "Nome editado para demonstracao" Acao PC 2025 4.5 4.0 2 2 1
core_c/played /tmp/played-demo.csv get 68 sequencial
core_c/played /tmp/played-demo.csv get 68 binaria
core_c/played /tmp/played-demo.csv get 68 salto
core_c/played /tmp/played-demo.csv get 68 hash
```

Para verificar igualdade byte a byte do objeto retornado por cada método:

```sh
for metodo in sequencial binaria salto hash; do
  core_c/played /tmp/played-demo.csv get 68 "$metodo" > "/tmp/played-$metodo.json"
done
cmp /tmp/played-sequencial.json /tmp/played-binaria.json
cmp /tmp/played-sequencial.json /tmp/played-salto.json
cmp /tmp/played-sequencial.json /tmp/played-hash.json
```

## 4. Gerar os relatórios e comparar

O comparador usado nos três algoritmos ordena nota geral decrescente e usa ID crescente para desempatar. Cada relatório também contém todos os campos do registro.

```sh
core_c/played /tmp/played-demo.csv report nota_geral insertion > /tmp/played-insertion.json
core_c/played /tmp/played-demo.csv report nota_geral merge > /tmp/played-merge.json
core_c/played /tmp/played-demo.csv report nota_geral heap > /tmp/played-heap.json
python3 - <<'PY'
import json
from pathlib import Path

relatorios = [json.loads(Path(f"/tmp/played-{alg}.json").read_text()) for alg in ("insertion", "merge", "heap")]
assert relatorios[0]["jogos"] == relatorios[1]["jogos"] == relatorios[2]["jogos"]
jogos = relatorios[0]["jogos"]
assert all((-a["nota_geral"], a["id"]) <= (-b["nota_geral"], b["id"]) for a, b in zip(jogos, jogos[1:]))
print(f"Relatórios concordam: {len(jogos)} jogos, campos preservados e desempate por ID crescente.")
PY
```

## 5. Remover e repetir as quatro consultas

```sh
core_c/played /tmp/played-demo.csv remove 68
for metodo in sequencial binaria salto hash; do
  saida=$(core_c/played /tmp/played-demo.csv get 68 "$metodo" 2>/dev/null || true)
  test "$saida" = null || exit 1
  printf '%s: ausência confirmada\n' "$metodo"
done
```

## 6. Esvaziar uma base e conferir operações

Este bloco demonstra tanto a remoção do último registro como o comportamento das operações sobre a base vazia:

```sh
cat > /tmp/played-so-um.csv <<'CSV'
id,nome,genero,plataforma,ano_lancamento,nota_geral,minha_nota,horas_jogadas,status,avaliado
1,"Jogo","Teste","PC",2025,4.0,,0,0,0
CSV
core_c/played /tmp/played-so-um.csv remove 1
core_c/played /tmp/played-so-um.csv stats
core_c/played /tmp/played-so-um.csv list
for metodo in sequencial binaria salto hash; do
  saida=$(core_c/played /tmp/played-so-um.csv get 1 "$metodo" 2>/dev/null || true)
  test "$saida" = null || exit 1
done
for algoritmo in insertion merge heap; do
  core_c/played /tmp/played-so-um.csv report nota_geral "$algoritmo"
done
core_c/played /tmp/played-so-um.csv remove 1 || true
```

`stats` deve indicar total zero, `list` deve retornar `[]`, as quatro buscas devem retornar `null`, os três relatórios devem retornar listas vazias e a segunda remoção deve ser recusada com mensagem de chave ausente.

## Testes e experimentos

```sh
make -C core_c clean
make -C core_c
make -C core_c test
python3 experimentos/benchmark_ordenacao.py --repeticoes 5
python3 experimentos/benchmark_buscas.py --repeticoes 5 --consultas 1000
python3 experimentos/resumir_resultados.py
```
