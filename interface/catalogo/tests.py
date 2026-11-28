import csv
import shutil
import tempfile
from pathlib import Path
from unittest.mock import patch

from django.test import TestCase

from . import views


class CatalogoComBaseRealTests(TestCase):
    @classmethod
    def setUpClass(cls):
        super().setUpClass()
        if not views.EXECUTABLE.exists():
            import subprocess

            subprocess.run(["make", "-C", str(views.ROOT / "core_c")], check=True)

    def test_inicio_paginado_com_o_catalogo_completo(self):
        response = self.client.get("/")
        self.assertEqual(response.status_code, 200)
        self.assertEqual(response.context["stats"]["total"], 8000)
        self.assertEqual(len(response.context["games"]), 50)
        self.assertEqual(response.context["page_obj"].paginator.num_pages, 160)
        self.assertContains(response, "Imagine: Babyz")
        self.assertContains(response, "Jogando")

    def test_buscas_por_id_nos_quatro_metodos_com_dados_reais(self):
        for method in ("sequencial", "binaria", "salto", "hash"):
            with self.subTest(method=method):
                response = self.client.get("/", {"action": "search", "id": 6608, "method": method})
                self.assertEqual(response.status_code, 200)
                self.assertEqual(response.context["page_obj"].paginator.count, 1)
                self.assertContains(response, "DS Yamamura Misa Suspense")
        missing = self.client.get("/", {"action": "search", "id": 90000, "method": "hash"})
        self.assertEqual(missing.context["page_obj"].paginator.count, 0)

    def test_pesquisa_filtro_e_relatorios_c(self):
        name = self.client.get("/", {"action": "name", "name": "Cthulhu Saves Christmas"})
        self.assertEqual(name.context["page_obj"].paginator.count, 1)
        filtered = self.client.get("/", {"action": "filter", "field": "genero", "value": "RPG"})
        self.assertGreater(filtered.context["page_obj"].paginator.count, 0)
        if filtered.context["page_obj"].paginator.num_pages > 1:
            next_page = self.client.get("/", {"action": "filter", "field": "genero", "value": "RPG", "page": 2})
            self.assertEqual(next_page.context["page_obj"].number, 2)
            self.assertEqual(next_page.context["page_obj"].paginator.count, filtered.context["page_obj"].paginator.count)
        for algorithm in ("merge", "heap", "insertion"):
            with self.subTest(algorithm=algorithm):
                report = self.client.get("/", {"action": "report", "criterion": "nota_geral", "algorithm": algorithm})
                self.assertEqual(report.status_code, 200)
                games = report.context["games"]
                self.assertEqual(len(games), 50)
                self.assertGreaterEqual(games[0]["nota_geral"], games[1]["nota_geral"])
                self.assertIn("metrics", report.context)

    def test_crud_na_copia_temporaria_da_base_de_8000(self):
        with tempfile.TemporaryDirectory() as tmp:
            temp_csv = Path(tmp) / "jogos.csv"
            shutil.copyfile(views.CSV, temp_csv)
            with patch.object(views, "CSV", temp_csv):
                created = self.client.post("/", {"action": "add", "id": 9001, "name": "Played Web Test", "genre": "Teste", "platform": "PC", "year": 2025, "general": "4.1", "personal": "", "hours": "0", "status": "0"})
                self.assertRedirects(created, "/?notice=added", fetch_redirect_response=False)
                got = views.call_core("get", 9001, "hash")
                self.assertEqual(got["nota_geral"], 4.1)
                self.assertIsNone(got["minha_nota"])

                edited = self.client.post("/", {"action": "set", "id": 9001, "field": "minha_nota", "value": "0"})
                self.assertRedirects(edited, "/?notice=updated", fetch_redirect_response=False)
                got = views.call_core("get", 9001, "binaria")
                self.assertEqual(got["nota_geral"], 4.1)
                self.assertEqual(got["minha_nota"], 0)
                self.assertTrue(got["avaliado"])

                removed = self.client.post("/", {"action": "remove", "id": 9001})
                self.assertRedirects(removed, "/?notice=removed", fetch_redirect_response=False)
                self.assertIsNone(views.call_core("get", 9001, "salto"))

                invalid = self.client.post("/", {"action": "add", "id": 1, "name": "Duplicado", "genre": "Teste", "platform": "PC", "year": 2025, "general": "4", "personal": "", "hours": "0", "status": "0"})
                self.assertEqual(invalid.status_code, 200)
                self.assertContains(invalid, "id duplicado")
                with temp_csv.open(newline="", encoding="utf-8") as f:
                    self.assertEqual(sum(1 for _ in csv.DictReader(f)), 8000)

