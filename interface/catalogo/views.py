import json
import math
import os
import subprocess
from pathlib import Path

from django.core.paginator import Paginator
from django.http import QueryDict
from django.shortcuts import redirect, render

ROOT = Path(__file__).resolve().parents[2]
CORE_DIR = ROOT / "core_c"
EXECUTABLE = CORE_DIR / ("played.exe" if os.name == "nt" else "played")
CSV = ROOT / "dados" / "jogos.csv"
STATUS_NAMES = {0: "Não iniciado", 1: "Jogando", 2: "Finalizado"}


def call_core(*args):
    """Compila o núcleo C quando os fontes mudam e executa um comando."""
    sources = [*CORE_DIR.glob("*.c"), *CORE_DIR.glob("*.h"), CORE_DIR / "Makefile"]
    rebuild = not EXECUTABLE.exists() or any(path.stat().st_mtime_ns > EXECUTABLE.stat().st_mtime_ns for path in sources if path.exists())
    if rebuild:
        if os.name == "nt":
            sources = [CORE_DIR / name for name in ("main.c", "jogo.c", "busca.c", "hash.c", "ordenacao.c")]
            subprocess.run(
                ["gcc", "-D_GNU_SOURCE", "-std=c11", "-O2", "-Wall", "-Wextra", "-Wpedantic", "-o", str(EXECUTABLE), *map(str, sources), "-lm"],
                check=True,
                capture_output=True,
                text=True,
                encoding="utf-8",
            )
        else:
            subprocess.run(
                ["make", "-C", str(CORE_DIR)],
                check=True,
                capture_output=True,
                text=True,
                encoding="utf-8",
            )
    result = subprocess.run(
        [str(EXECUTABLE), str(CSV), *map(str, args)],
        check=False,
        capture_output=True,
        text=True,
        encoding="utf-8",
    )
    if result.returncode:
        if len(args) >= 2 and args[0] == "get" and result.stdout.strip() == "null":
            return None
        raise subprocess.CalledProcessError(
            result.returncode, result.args, output=result.stdout, stderr=result.stderr
        )
    return json.loads(result.stdout)


def _presentation_games(games):
    for game in games:
        game["status_label"] = STATUS_NAMES.get(game["status"], "Desconhecido")
    return games


def _next_game_id():
    games = call_core("list")
    return max((game["id"] for game in games), default=0) + 1


def index(request):
    context = {"games": [], "error": "", "stats": None}
    notices = {
        "rated": "Avaliação salva.",
        "unrated": "Avaliação removida.",
        "removed": "Jogo removido do catálogo.",
    }
    context["message"] = notices.get(request.GET.get("notice", ""), "")
    try:
        context["stats"] = call_core("stats")
        if request.method == "GET" and request.GET.get("notice") == "added":
            added_id = request.GET.get("id", "")
            if added_id.isdigit():
                context["added_game"] = call_core("get", added_id, "hash")
                if context["added_game"]:
                    context["message"] = f"{context['added_game']['nome']} foi adicionado ao catálogo."
        action = request.POST.get("action", "") if request.method == "POST" else request.GET.get("action", "")
        data = request.POST if request.method == "POST" else request.GET
        if action == "add":
            name = request.POST.get("name", "").strip()
            genre = request.POST.get("genre", "").strip()
            platform = request.POST.get("platform", "").strip()
            year_text = request.POST.get("year", "").strip()
            rating_text = request.POST.get("general_rating", "").strip()
            context["add_values"] = {
                "name": name,
                "genre": genre,
                "platform": platform,
                "year": year_text,
                "general_rating": rating_text,
            }
            try:
                year = int(year_text)
                general_rating = float(rating_text)
            except ValueError:
                year = -1
                general_rating = math.nan

            if not name or not genre or not platform:
                context["error"] = "Preencha o nome, o gênero e a plataforma."
            elif len(name) >= 256 or len(genre) >= 64 or len(platform) >= 64:
                context["error"] = "O nome deve ter até 255 caracteres; gênero e plataforma, até 63."
            elif not 0 <= year <= 2100:
                context["error"] = "Informe um ano entre 0 e 2100."
            elif not math.isfinite(general_rating) or not 0 <= general_rating <= 5:
                context["error"] = "Informe uma nota geral entre 0 e 5."
            else:
                game_id = _next_game_id()
                call_core(
                    "add",
                    str(game_id),
                    name,
                    genre,
                    platform,
                    str(year),
                    str(general_rating),
                    "0",
                    "0",
                )
                return redirect(f"/?notice=added&id={game_id}")
        elif action == "search":
            game = call_core("get", data.get("id", ""), data.get("method", "sequencial"))
            context["games"] = [game] if game else []
        elif action == "name":
            context["games"] = call_core("find-name", data.get("name", ""))
        elif action == "filter":
            context["games"] = call_core("filter", data.get("field", "genero"), data.get("value", ""))
        elif action == "report":
            report = call_core("report", data.get("criterion", "nota_geral"), data.get("algorithm", "merge"))
            context["games"] = report["jogos"]
            context["metrics"] = report
        elif action == "rate":
            game_id = request.POST.get("id", "")
            rating_text = request.POST.get("rating", "")
            hours_text = request.POST.get("hours", "")
            try:
                rating = float(rating_text)
            except ValueError:
                rating = math.nan
            try:
                hours = float(hours_text)
            except ValueError:
                hours = math.nan
            if not math.isfinite(rating) or not 0 <= rating <= 5:
                context["error"] = "Informe uma avaliação entre 0 e 5."
            elif not math.isfinite(hours) or hours < 0:
                context["error"] = "Informe as horas jogadas (zero ou mais)."
            else:
                game = call_core("get", game_id, "hash")
                if not game:
                    context["error"] = "Não encontrei um jogo com esse ID."
                elif game["status"] == 0 and not request.POST.get("progress"):
                    context["rate_confirmation"] = {
                        "id": game_id,
                        "rating": rating_text,
                        "hours": hours_text,
                        "name": game["nome"],
                    }
                    context["games"] = [game]
                elif game["status"] == 0:
                    progress = request.POST.get("progress", "")
                    if progress not in ("1", "2"):
                        context["error"] = "Escolha se está jogando ou se já finalizou."
                    else:
                        call_core("rate", game_id, rating_text, progress, hours_text)
                        return redirect("/?notice=rated")
                else:
                    call_core("rate", game_id, rating_text, "0", hours_text)
                    return redirect("/?notice=rated")
        elif action == "unrate":
            call_core("unrate", request.POST.get("id", ""))
            return redirect("/?notice=unrated")
        elif action == "remove":
            call_core("remove", request.POST.get("id", ""))
            return redirect("/?notice=removed")
        else:
            context["games"] = call_core("list")
        context["games"] = _presentation_games(context["games"])
        page = Paginator(context["games"], 50).get_page(request.GET.get("page"))
        context["page_obj"] = page
        context["games"] = page.object_list
        query = QueryDict(mutable=True)
        query.update(request.GET)
        query.pop("page", None)
        context["page_query"] = query.urlencode()
    except (subprocess.CalledProcessError, json.JSONDecodeError, ValueError) as exc:
        context["error"] = getattr(exc, "stderr", "") or str(exc) or "Falha ao consultar o núcleo C."
    return render(request, "catalogo/index.html", context)
