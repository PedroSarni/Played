import json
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
    """Chama o núcleo C, compilando-o uma vez se o executável não existir."""
    if not EXECUTABLE.exists():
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


def index(request):
    context = {"games": [], "error": "", "stats": None}
    notices = {
        "added": "Jogo cadastrado.",
        "updated": "Registro atualizado.",
        "removed": "Jogo removido.",
    }
    context["message"] = notices.get(request.GET.get("notice", ""), "")
    try:
        context["stats"] = call_core("stats")
        action = request.POST.get("action", "") if request.method == "POST" else request.GET.get("action", "")
        data = request.POST if request.method == "POST" else request.GET
        if action == "search":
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
        elif action == "add":
            fields = [request.POST.get(k, "") for k in ("id", "name", "genre", "platform", "year", "general", "personal", "hours", "status")]
            if not fields[6]:
                fields[6] = "vazio"
            call_core("add", *fields)
            return redirect("/?notice=added")
        elif action == "set":
            call_core("set", request.POST.get("id", ""), request.POST.get("field", ""), request.POST.get("value", ""))
            return redirect("/?notice=updated")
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
