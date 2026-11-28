"""Cria tabelas de mediana/MAD e os três gráficos mínimos da disciplina."""
import argparse
import csv
import html
import statistics
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
TAMANHOS=(500,2000,8000)

def ler(path):
    with path.open(encoding="utf-8",newline="") as f:return list(csv.DictReader(f))

def resumo(rows,group_keys,metricas):
    groups={}
    for row in rows:groups.setdefault(tuple(row[k] for k in group_keys),[]).append(row)
    out=[]
    for keys,items in groups.items():
        r=dict(zip(group_keys,keys));r["n_repeticoes"]=len(items)
        for metric in metricas:
            vals=[float(x[metric]) for x in items];med=statistics.median(vals);r[f"mediana_{metric}"]=med;r[f"mad_{metric}"]=statistics.median(abs(x-med) for x in vals)
        out.append(r)
    return out

def salvar(path,rows):
    path.parent.mkdir(parents=True,exist_ok=True)
    with path.open("w",encoding="utf-8",newline="") as f:w=csv.DictWriter(f,fieldnames=rows[0].keys(),lineterminator="\n");w.writeheader();w.writerows(rows)

def validar_ordenacoes(rows):
    esperado={(str(n),cenario,alg) for n in TAMANHOS for cenario in ("aleatoria","ordenada","inversa","empates") for alg in ("insertion","merge","heap")}
    grupos={}
    for row in rows:grupos.setdefault((row["n"],row["cenario"],row["algoritmo"]),[]).append(row["repeticao"])
    if set(grupos)!=esperado:raise ValueError("ordenacoes.csv nao contem a matriz completa de tamanhos, cenarios e algoritmos")
    if any(len(reps)<5 or len(set(reps))!=len(reps) for reps in grupos.values()):raise ValueError("cada configuracao de ordenacao precisa de pelo menos cinco repeticoes distintas")

def validar_buscas(rows):
    esperado={(str(n),ids,"",metodo) for n in TAMANHOS for ids in ("regulares","lacunas") for metodo in ("sequencial","binaria","salto","hash")}
    esperado|={(str(n),"concentrados",str(alpha),"hash") for n in TAMANHOS for alpha in (0.25,0.5,0.75)}
    grupos={};lotes={};sequencias={}
    for row in rows:
        consultas=int(row["consultas"]);hits=int(row["hits"])
        if consultas<1000 or consultas%2 or hits!=consultas//2:raise ValueError("cada lote de busca precisa ter >=1.000 consultas pares, com metade presente")
        chave=(row["n"],row["ids"],row["alpha"],row["metodo"])
        if row["metodo"]=="hash":
            capacidade=int(row["capacidade"])
            carga_real=float(row["alpha_real"])
            if capacidade<=0 or abs(carga_real-int(row["n"])/capacidade)>1e-12:
                raise ValueError("alpha_real nao corresponde a N/capacidade")
            if row["alpha"] and abs(carga_real-float(row["alpha"]))>0.002:
                raise ValueError("fator de carga real distante do alvo informado")
        elif row["alpha_real"]:
            raise ValueError("alpha_real so se aplica a execucoes hash")
        grupos.setdefault(chave,[]).append(row["repeticao"])
        lote=(row["n"],row["ids"],row["repeticao"])
        lotes.setdefault(lote,set()).add(consultas)
        sequencias.setdefault(lote,set()).add(row["consultas_hash"])
    if set(grupos)!=esperado:raise ValueError("buscas.csv nao contem a matriz completa de tamanhos, IDs, metodos e cargas")
    if any(len(reps)<5 or len(set(reps))!=len(reps) for reps in grupos.values()):raise ValueError("cada configuracao de busca precisa de pelo menos cinco repeticoes distintas")
    if any(len(qtds)!=1 for qtds in lotes.values()):raise ValueError("metodos do mesmo lote nao usaram o mesmo tamanho de sequencia")
    if any(len(hashes)!=1 for hashes in sequencias.values()):raise ValueError("metodos ou cargas do mesmo lote nao usaram a mesma sequencia de consultas")

def grafico(path,title,xlabel,ylabel,categories,series):
    width,height=900,520;left,right,top,bottom=90,30,55,85;pw,ph=width-left-right,height-top-bottom
    vals=[v for _,points in series for v in points];ymax=max(vals or [1]);ymax=ymax or 1
    palette=["#2563eb","#dc2626","#059669","#9333ea"]
    out=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}">','<rect width="100%" height="100%" fill="white"/>']
    out.append(f'<text x="{width/2}" y="28" text-anchor="middle" font-family="sans-serif" font-size="19" font-weight="bold">{html.escape(title)}</text>')
    for tick in range(6):
        y=top+ph-tick*ph/5;value=ymax*tick/5
        out.append(f'<line x1="{left}" y1="{y:.1f}" x2="{left+pw}" y2="{y:.1f}" stroke="#ddd"/>')
        out.append(f'<text x="{left-10}" y="{y+4:.1f}" text-anchor="end" font-family="sans-serif" font-size="11">{value:.3g}</text>')
    out.append(f'<line x1="{left}" y1="{top}" x2="{left}" y2="{top+ph}" stroke="#333"/><line x1="{left}" y1="{top+ph}" x2="{left+pw}" y2="{top+ph}" stroke="#333"/>')
    for i,label in enumerate(categories):
        x=left+(pw*i/(len(categories)-1) if len(categories)>1 else pw/2)
        out.append(f'<text x="{x:.1f}" y="{top+ph+23}" text-anchor="middle" font-family="sans-serif" font-size="11">{html.escape(str(label))}</text>')
    for si,(label,points) in enumerate(series):
        color=palette[si%len(palette)];coords=[]
        for i,v in enumerate(points):
            x=left+(pw*i/(len(points)-1) if len(points)>1 else pw/2);y=top+ph-(v/ymax*ph);coords.append(f"{x:.1f},{y:.1f}")
            out.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="3.5" fill="{color}"/>')
        if coords:out.append(f'<polyline points="{" ".join(coords)}" fill="none" stroke="{color}" stroke-width="2.5"/>')
        ly=top+15+si*20;out.append(f'<line x1="{left+pw-145}" y1="{ly}" x2="{left+pw-125}" y2="{ly}" stroke="{color}" stroke-width="3"/><text x="{left+pw-118}" y="{ly+4}" font-family="sans-serif" font-size="12">{html.escape(label)}</text>')
    out.append(f'<text x="{left+pw/2}" y="{height-18}" text-anchor="middle" font-family="sans-serif" font-size="13">{html.escape(xlabel)}</text>')
    out.append(f'<text x="20" y="{top+ph/2}" text-anchor="middle" transform="rotate(-90 20 {top+ph/2})" font-family="sans-serif" font-size="13">{html.escape(ylabel)}</text></svg>')
    path.write_text("\n".join(out),encoding="utf-8")

def main():
    p=argparse.ArgumentParser();p.add_argument("--diretorio",type=Path,default=ROOT/"dados/resultados");a=p.parse_args();d=a.diretorio
    ordenacoes=ler(d/"ordenacoes.csv");buscas=ler(d/"buscas.csv");validar_ordenacoes(ordenacoes);validar_buscas(buscas)
    s= resumo(ordenacoes,["n","cenario","algoritmo"],["tempo_ns","comparacoes","movimentacoes"]);salvar(d/"resumo_ordenacoes.csv",s)
    cats=sorted({int(r["n"]) for r in s});series=[]
    for alg in ("insertion","merge","heap"):
        lookup={int(r["n"]):float(r["mediana_tempo_ns"])/1e6 for r in s if r["cenario"]=="aleatoria" and r["algoritmo"]==alg};series.append((alg,[lookup[n] for n in cats]))
    grafico(d/"crescimento_ordenacoes.svg","Crescimento das ordenações — entrada aleatória","Quantidade de jogos","Tempo mediano (ms)",cats,series)
    s2=resumo(buscas,["n","ids","metodo","alpha"],["tempo_ns","preparacao_ns","comparacoes","colisoes"])
    for linha in s2:
        amostras=[float(r["alpha_real"]) for r in buscas if (r["n"],r["ids"],r["metodo"],r["alpha"])==(linha["n"],linha["ids"],linha["metodo"],linha["alpha"]) and r["alpha_real"]]
        linha["alpha_real_mediana"]=statistics.median(amostras) if amostras else ""
    salvar(d/"resumo_buscas.csv",s2)
    cats=sorted({int(r["n"]) for r in s2});series=[]
    for metodo in ("sequencial","binaria","salto","hash"):
        lookup={int(r["n"]):float(r["mediana_tempo_ns"])/1e6 for r in s2 if r["ids"]=="lacunas" and r["metodo"]==metodo and r["alpha"]==""}
        if lookup:series.append((metodo,[lookup[n] for n in cats]))
    grafico(d/"custo_buscas.svg","Custo das buscas — IDs com lacunas","Jogos na base","Tempo mediano por lote (ms)",cats,series)
    rows=[r for r in s2 if r["metodo"]=="hash" and r["ids"]=="concentrados"]
    cats=sorted({float(r["alpha"]) for r in rows});series=[]
    for n in ("500","2000","8000"):
        lookup={float(r["alpha"]):float(r["mediana_comparacoes"]) for r in rows if r["n"]==n};series.append((f"n={n}",[lookup[x] for x in cats]))
    grafico(d/"fator_carga_hash.svg","Efeito do fator de carga na tabela hash","Fator de carga-alvo α","Comparações medianas no lote",cats,series)
    print(f"Resumos e gráficos gravados em {d}")

if __name__=="__main__":main()
