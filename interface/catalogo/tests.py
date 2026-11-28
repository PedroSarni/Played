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
        with views.CSV.open(newline="", encoding="utf-8") as source:
            rows = list(csv.DictReader(source))
        jogados = sum(row["status"] in ("1", "2") for row in rows)
        self.assertEqual(response.status_code, 200)
        self.assertEqual(response.context["stats"]["total"], len(rows))
        self.assertEqual(response.context["stats"]["jogados"], jogados)
        self.assertAlmostEqual(response.context["stats"]["percentual_jogados"], 100 * jogados / len(rows), places=4)
        self.assertEqual(len(response.context["games"]), 50)
        self.assertEqual(response.context["page_obj"].paginator.num_pages, (len(rows) + 49) // 50)
        self.assertContains(response, "Imagine: Babyz")
        self.assertContains(response, "Jogados")
        self.assertNotContains(response, "Adicionar um jogo")
        self.assertNotContains(response, "Remover jogo")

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

    def test_avaliacoes_na_copia_temporaria_sem_alterar_catalogo(self):
        with views.CSV.open(newline="", encoding="utf-8") as source:
            played_id = next(int(row["id"]) for row in csv.DictReader(source) if row["status"] in ("1", "2"))
        with views.CSV.open(newline="", encoding="utf-8") as source:
            unplayed_id = next(int(row["id"]) for row in csv.DictReader(source) if row["status"] == "0")
        with tempfile.TemporaryDirectory() as tmp:
            temp_csv = Path(tmp) / "jogos.csv"
            shutil.copyfile(views.CSV, temp_csv)
            with patch.object(views, "CSV", temp_csv):
                original_unplayed = views.call_core("get", unplayed_id, "hash")
                confirmation = self.client.post("/", {"action": "rate", "id": unplayed_id, "rating": "4.0"})
                self.assertEqual(confirmation.status_code, 200)
                self.assertContains(confirmation, "Você está jogando ou já finalizou?")
                self.assertIsNotNone(confirmation.context["rate_confirmation"])
                unchanged = views.call_core("get", unplayed_id, "hash")
                self.assertEqual(unchanged["status"], 0)
                self.assertIsNone(unchanged["minha_nota"])

                confirmed = self.client.post("/", {"action": "rate", "id": unplayed_id, "rating": "4.0", "progress": "2"})
                self.assertRedirects(confirmed, "/?notice=rated", fetch_redirect_response=False)
                updated_unplayed = views.call_core("get", unplayed_id, "hash")
                self.assertEqual(updated_unplayed["status"], 2)
                self.assertEqual(updated_unplayed["minha_nota"], 4.0)
                self.assertEqual(updated_unplayed["nota_geral"], original_unplayed["nota_geral"])

                original = views.call_core("get", played_id, "hash")
                saved = self.client.post("/", {"action": "rate", "id": played_id, "rating": "0"})
                self.assertRedirects(saved, "/?notice=rated", fetch_redirect_response=False)
                got = views.call_core("get", played_id, "binaria")
                self.assertEqual(got["nota_geral"], original["nota_geral"])
                self.assertEqual(got["nome"], original["nome"])
                self.assertEqual(got["status"], original["status"])
                self.assertEqual(got["horas_jogadas"], original["horas_jogadas"])
                self.assertEqual(got["minha_nota"], 0)
                self.assertTrue(got["avaliado"])

                edited = self.client.post("/", {"action": "rate", "id": played_id, "rating": "4.7"})
                self.assertRedirects(edited, "/?notice=rated", fetch_redirect_response=False)
                self.assertEqual(views.call_core("get", played_id, "hash")["minha_nota"], 4.7)

                removed = self.client.post("/", {"action": "unrate", "id": played_id})
                self.assertRedirects(removed, "/?notice=unrated", fetch_redirect_response=False)
                got = views.call_core("get", played_id, "salto")
                self.assertIsNone(got["minha_nota"])
                self.assertFalse(got["avaliado"])
                self.assertEqual(got["nome"], original["nome"])
                self.assertEqual(got["status"], original["status"])
                self.assertEqual(got["horas_jogadas"], original["horas_jogadas"])

                for payload in (
                    {"action": "remove", "id": played_id},
                    {"action": "add", "id": 9001, "name": "Não pode entrar"},
                ):
                    unsupported = self.client.post("/", payload)
                    self.assertEqual(unsupported.status_code, 200)
                with temp_csv.open(newline="", encoding="utf-8") as f:
                    self.assertEqual(sum(1 for _ in csv.DictReader(f)), 8002)

