import csv
import json
import subprocess
import sys
import tempfile
from pathlib import Path

HEADER = "id,nome,genero,plataforma,ano_lancamento,nota_geral,minha_nota,horas_jogadas,status,avaliado\n"

def main():
    executable = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory(prefix="played-cli-test-") as directory:
        base = Path(directory) / "jogos.csv"
        base.write_text(HEADER + '1,"Inicial","Teste","PC",2020,3.5,,0,0,0\n', encoding="utf-8")

        def run(*arguments, expected=0, error_text=None):
            result = subprocess.run(
                [str(executable), str(base), *map(str, arguments)],
                capture_output=True,
                text=True,
            )
            assert result.returncode == expected, (arguments, result.returncode, result.stdout, result.stderr)
            if error_text:
                assert error_text in result.stderr, (arguments, result.stderr)
            return result

        original = base.read_text(encoding="utf-8")
        run("add", -5, "Invalido", "Teste", "PC", 2025, 4, 0, 0, expected=2)
        assert base.read_text(encoding="utf-8") == original

        run("add", 2, 'Novo, "Jogo"', "Acao", "PC", 2025, 4.25, 1.125, 1)
        run("add", 2, "Duplicado", "Teste", "PC", 2025, 4, 0, 0, expected=1, error_text="ID ja cadastrado")
        run("update", 2, 'Editado, "Jogo"', "Acao", "PC", 2025, 4.75, 0, 2.375, 2, 1)
        run("update", 999, "Ausente", "Teste", "PC", 2025, 4, "-", 0, 0, 0, expected=1, error_text="nao encontrado")

        for method in ("sequencial", "binaria", "salto", "hash"):
            found = json.loads(run("get", 2, method).stdout)
            assert found["id"] == 2 and found["nome"] == 'Editado, "Jogo"' and found["minha_nota"] == 0

        queries = Path(directory) / "consultas.txt"
        queries.write_text("1\n2\n999\n", encoding="ascii")
        for method in ("sequencial", "binaria", "salto", "hash"):
            measured = json.loads(run("bench-search", method, queries).stdout)
            assert measured["consultas"] == 3 and measured["encontradas"] == 2

        exported = Path(directory) / "exportado.csv"
        run("export", exported)
        with exported.open(newline="", encoding="utf-8") as stream:
            exported_rows = list(csv.DictReader(stream))
        assert len(exported_rows) == 2
        updated_row = next(row for row in exported_rows if row["id"] == "2")
        assert updated_row["nome"] == 'Editado, "Jogo"'
        assert float(updated_row["nota_geral"]) == 4.75
        assert float(updated_row["minha_nota"]) == 0
        assert float(updated_row["horas_jogadas"]) == 2.375
        assert updated_row["status"] == "2" and updated_row["avaliado"] == "1"
        failed_export = Path(directory) / "missing" / "export.csv"
        run("export", failed_export, expected=1, error_text="Erro ao exportar o CSV")

        run("remove", 999, expected=1, error_text="nao encontrado")
        run("remove", 2)
        for method in ("sequencial", "binaria", "salto", "hash"):
            assert json.loads(run("get", 2, method, expected=1).stdout) is None
        run("remove", 1)
        assert json.loads(run("stats").stdout)["total"] == 0

        empty_export = Path(directory) / "catalogo_vazio.csv"
        run("export", empty_export)
        result = subprocess.run([str(executable), str(empty_export), "stats"], capture_output=True, text=True, check=True)
        assert json.loads(result.stdout)["total"] == 0

    print("CLI C: cadastro, validação, edição, remoção, buscas e exportação: ok")


if __name__ == "__main__":
    main()
