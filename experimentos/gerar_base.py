"""Gera registros artificiais exclusivamente para medir algoritmos."""
import argparse
import csv
import random
from pathlib import Path

FIELDS = ["id", "nome", "genero", "plataforma", "ano_lancamento", "nota_geral", "minha_nota", "horas_jogadas", "status", "avaliado"]

def gerar(n, seed, scenario):
    rng = random.Random(seed)
    jogos = []
    for i in range(n):
        grade = round(rng.uniform(1, 5), 2)
        if scenario == "empates": grade = [2.0, 3.0, 4.0][i % 3]
        jogos.append({"id": i * 7 + 3, "nome": f"Registro experimental {i:05d}", "genero": "Teste", "plataforma": "Fixture", "ano_lancamento": 1990 + i % 36, "nota_geral": grade, "minha_nota": "", "horas_jogadas": 0, "status": 0, "avaliado": 0})
    if scenario == "ordenada": jogos.sort(key=lambda x: (-x["nota_geral"], x["id"]))
    elif scenario == "inversa": jogos.sort(key=lambda x: (x["nota_geral"], -x["id"]))
    else: rng.shuffle(jogos)
    return jogos

def salvar(path, rows):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=FIELDS, lineterminator="\n"); w.writeheader(); w.writerows(rows)

if __name__ == "__main__":
    p = argparse.ArgumentParser(); p.add_argument("saida", type=Path); p.add_argument("--n", type=int, default=500); p.add_argument("--seed", type=int, default=2026); p.add_argument("--cenario", choices=["aleatoria", "ordenada", "inversa", "empates"], default="aleatoria")
    a = p.parse_args(); salvar(a.saida, gerar(a.n, a.seed, a.cenario))
