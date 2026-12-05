"""Mede as três ordenações próprias em C com entradas idênticas por repetição."""
import argparse
import csv
import json
import os
import statistics
import subprocess
import tempfile
from pathlib import Path
from gerar_base import gerar, salvar

ROOT = Path(__file__).resolve().parents[1]
BIN = ROOT / "core_c" / ("played.exe" if os.name == "nt" else "played")

def main():
    p = argparse.ArgumentParser(); p.add_argument("--repeticoes", type=int, default=5); p.add_argument("--saida", type=Path, default=ROOT / "dados/resultados/ordenacoes.csv"); a = p.parse_args()
    if a.repeticoes < 5: p.error("use pelo menos cinco repeticoes por configuracao")
    subprocess.run(["make", "-C", str(ROOT / "core_c")], check=True)
    linhas = []
    with tempfile.TemporaryDirectory() as tmp:
        for n in (500, 2000, 8000):
            for cenario in ("aleatoria", "ordenada", "inversa", "empates"):
                for rep in range(a.repeticoes):
                    arquivo = Path(tmp) / "base.csv"; seed = 9000 + n + rep
                    salvar(arquivo, gerar(n, seed, cenario))
                    for alg in ("insertion", "merge", "heap"):
                        out = subprocess.check_output([str(BIN), str(arquivo), "report", "nota_geral", alg], text=True)
                        met = json.loads(out)
                        linhas.append({"n": n, "cenario": cenario, "repeticao": rep, "semente": seed, "algoritmo": alg, "tempo_ns": met["tempo_ns"], "comparacoes": met["comparacoes"], "movimentacoes": met["movimentacoes"]})
    a.saida.parent.mkdir(parents=True, exist_ok=True)
    with a.saida.open("w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=linhas[0].keys(), lineterminator="\n"); w.writeheader(); w.writerows(linhas)
    print(f"{len(linhas)} medições gravadas em {a.saida}")

if __name__ == "__main__": main()
