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

        invalid_values = ("", "texto", "4x", "999999999999999999999999", "NaN", "Infinity", "-Infinity")
        for value in invalid_values:
            result = run("add", 3, "Invalido", "Teste", "PC", value, 4, 0, 0, expected=2)
            assert "numerico invalido" in result.stderr
            assert base.read_text(encoding="utf-8") == original
        result = run("add", 3, "Invalido", "Teste", "PC", -1, 4, 0, 0, expected=2)
        assert "Campos invalidos" in result.stderr
        for value in ("", "texto", "4.5x", "NaN", "Infinity", "-Infinity", "1e1000"):
            result = run("add", 3, "Invalido", "Teste", "PC", 2025, value, 0, 0, expected=2)
            assert "numerico invalido" in result.stderr
            assert base.read_text(encoding="utf-8") == original
        result = run("add", 3, "Invalido", "Teste", "PC", 2025, 4, "-1", 0, expected=2)
        assert "Campos invalidos" in result.stderr
        assert base.read_text(encoding="utf-8") == original
        run("add", 3, "Zero", "Teste", "PC", 2025, 0, 0, 0)
        run("remove", 3)

        # A malformed CSV numeric field must fail the load, never become zero.
        csv_cases = [
            ('"texto"', "nota_geral"),
            ('"4.0x"', "nota_geral"),
            ('"NaN"', "nota_geral"),
            ('"Infinity"', "nota_geral"),
            ('"-Infinity"', "nota_geral"),
            ('"1e1000"', "nota_geral"),
            ('""', "ano_lancamento"),
            ('"-1"', "ano_lancamento"),
            ('"999999999999999999999999"', "id"),
        ]
        for malformed, field in csv_cases:
            columns = {
                "id": "1", "nome": '"CSV"', "genero": '"Teste"', "plataforma": '"PC"',
                "ano_lancamento": "2020", "nota_geral": "4.0", "minha_nota": "",
                "horas_jogadas": "0", "status": "0", "avaliado": "0",
            }
            columns[field] = malformed
            bad_csv = Path(directory) / "invalido.csv"
            bad_csv.write_text(HEADER + ",".join(columns[name] for name in HEADER.strip().split(",")) + "\n", encoding="utf-8")
            rejected = subprocess.run([str(executable), str(bad_csv), "stats"], capture_output=True, text=True)
            assert rejected.returncode != 0, (field, malformed, rejected.stdout, rejected.stderr)
            assert "Erro ao carregar" in rejected.stderr

        # Invalid CLI numeric arguments, including update fields, leave data untouched.
        before_invalid_cli = base.read_text(encoding="utf-8")
        for value in ("texto", "2x", "NaN", "Infinity", "-Infinity", "1e1000"):
            run("add", value, "Invalido", "Teste", "PC", 2025, 4, 0, 0, expected=2)
            run("add", 3, "Invalido", "Teste", "PC", 2025, value, 0, 0, expected=2)
            run("update", 1, "Alterado", "Teste", "PC", 2025, value, 0, 0, 0, 0, expected=2)
        assert base.read_text(encoding="utf-8") == before_invalid_cli

        run("add", 2, 'Novo, "Jogo"', "Acao", "PC", 2025, 4.25, 1.125, 1)
        run("add", 2, "Duplicado", "Teste", "PC", 2025, 4, 0, 0, expected=1, error_text="ID ja cadastrado")
        run("get", "2x", "hash", expected=2, error_text="ID de consulta invalido")
        run("remove", "2x", expected=2, error_text="ID invalido")
        run("filter", "status", "texto", expected=2, error_text="Status invalido")
        run("rate", 2, "NaN", expected=2, error_text="invalida")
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
        malformed_queries = Path(directory) / "consultas-invalidas.txt"
        malformed_queries.write_text("1\ntexto\n", encoding="ascii")
        run("bench-search", "hash", malformed_queries, expected=2, error_text="Arquivo de consultas invalido")
        run("bench-search", "hash", queries, "2x", expected=2, error_text="Capacidade hash invalida")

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
