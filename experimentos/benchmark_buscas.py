"""Compara quatro buscas C com lotes idênticos de consultas."""
import argparse
import csv
import hashlib
import json
import math
import os
import random
import subprocess
import tempfile
from pathlib import Path
from gerar_base import gerar, salvar

ROOT=Path(__file__).resolve().parents[1]
BIN=ROOT/"core_c"/("played.exe" if os.name=="nt" else "played")

def main():
    p=argparse.ArgumentParser();p.add_argument("--repeticoes",type=int,default=5);p.add_argument("--consultas",type=int,default=1000);p.add_argument("--saida",type=Path,default=ROOT/"dados/resultados/buscas.csv");a=p.parse_args()
    if a.repeticoes<5:p.error("use pelo menos cinco repeticoes por configuracao")
    if a.consultas<1000 or a.consultas%2: p.error("use quantidade par de pelo menos 1.000 consultas")
    subprocess.run(["make","-C",str(ROOT/"core_c")],check=True);rows=[]
    with tempfile.TemporaryDirectory() as tmp:
        base=Path(tmp)/"base.csv"; queryfile=Path(tmp)/"queries.txt"
        for n in (500,2000,8000):
            for ids_mode in ("regulares","lacunas"):
                records=gerar(n,700+n,"aleatoria")
                if ids_mode=="regulares":
                    for i,r in enumerate(records):r["id"]=i
                salvar(base,records);available=[r["id"] for r in records]
                for rep in range(a.repeticoes):
                    rng=random.Random(44000+n+rep);queries=[rng.choice(available) for _ in range(a.consultas//2)]+[n*100+rep*a.consultas+i for i in range(a.consultas//2)];rng.shuffle(queries)
                    consultas_hash=hashlib.sha256("\n".join(map(str,queries)).encode("ascii")).hexdigest()
                    queryfile.write_text("".join(f"{q}\n" for q in queries),encoding="ascii")
                    for method in ("sequencial","binaria","salto","hash"):
                        data=json.loads(subprocess.check_output([str(BIN),str(base),"bench-search",method,str(queryfile)],text=True))
                        alpha_real=n/data["capacidade"] if method=="hash" else ""
                        rows.append({"n":n,"ids":ids_mode,"repeticao":rep,"metodo":method,"alpha":"","alpha_real":alpha_real,"consultas_hash":consultas_hash,"capacidade":data["capacidade"],"colisoes":data["colisoes"],"consultas":data["consultas"],"hits":data["encontradas"],"comparacoes":data["comparacoes"],"preparacao_ns":data["preparacao_ns"],"tempo_ns":data["tempo_ns"]})
            stride=math.ceil(n/.75);records=gerar(n,900+n,"aleatoria")
            for i,r in enumerate(records):r["id"]=i*stride+17
            available=[r["id"] for r in records]
            for alpha in (.25,.50,.75):
                m=math.ceil(n/alpha);salvar(base,records)
                for rep in range(a.repeticoes):
                    rng=random.Random(55000+n+rep);queries=[rng.choice(available) for _ in range(a.consultas//2)]+[(n+i)*stride+17 for i in range(a.consultas//2)];rng.shuffle(queries)
                    consultas_hash=hashlib.sha256("\n".join(map(str,queries)).encode("ascii")).hexdigest()
                    queryfile.write_text("".join(f"{q}\n" for q in queries),encoding="ascii")
                    data=json.loads(subprocess.check_output([str(BIN),str(base),"bench-search","hash",str(queryfile),str(m)],text=True))
                    rows.append({"n":n,"ids":"concentrados","repeticao":rep,"metodo":"hash","alpha":alpha,"alpha_real":n/data["capacidade"],"consultas_hash":consultas_hash,"capacidade":m,"colisoes":data["colisoes"],"consultas":data["consultas"],"hits":data["encontradas"],"comparacoes":data["comparacoes"],"preparacao_ns":data["preparacao_ns"],"tempo_ns":data["tempo_ns"]})
    a.saida.parent.mkdir(parents=True,exist_ok=True)
    with a.saida.open("w",newline="",encoding="utf-8") as f:w=csv.DictWriter(f,fieldnames=rows[0].keys(),lineterminator="\n");w.writeheader();w.writerows(rows)
    print(f"{len(rows)} medições gravadas em {a.saida}")

if __name__=="__main__":main()
