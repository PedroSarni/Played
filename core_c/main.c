#define _POSIX_C_SOURCE 199309L
#include "jogo.h"
#include "hash.h"
#include "ordenacao.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static Jogo *buscar_mutavel(Catalogo *catalogo, int id) {
    for (int i = 0; i < catalogo->tamanho; i++) {
        if (catalogo->itens[i].id == id)
            return &catalogo->itens[i];
    }
    return NULL;
}

static long long calcular_tempo(struct timespec inicio, struct timespec fim) {
    return (long long)(fim.tv_sec - inicio.tv_sec) * 1000000000LL +
           (fim.tv_nsec - inicio.tv_nsec);
}

static int comando_add(Catalogo *catalogo, const char *caminho, int argc, char **argv) {
    if (argc != 11)
        return 2;
    Jogo jogo = {0};
    int status;
    if (!jogo_converter_int(argv[3], &jogo.id) ||
        !jogo_converter_int(argv[7], &jogo.ano_lancamento) ||
        !jogo_converter_float(argv[8], &jogo.nota_geral) ||
        !jogo_converter_float(argv[9], &jogo.horas_jogadas) ||
        !jogo_converter_int(argv[10], &status)) {
        fputs("Campo numerico invalido para cadastro\n", stderr);
        return 2;
    }
    jogo.status = (StatusJogo)status;
    if (strlen(argv[4]) >= sizeof(jogo.nome) ||
        strlen(argv[5]) >= sizeof(jogo.genero) ||
        strlen(argv[6]) >= sizeof(jogo.plataforma)) {
        fputs("Campos invalidos para cadastro\n", stderr);
        return 2;
    }
    strcpy(jogo.nome, argv[4]);
    strcpy(jogo.genero, argv[5]);
    strcpy(jogo.plataforma, argv[6]);
    if (!jogo_validar(&jogo)) {
        fputs("Campos invalidos para cadastro\n", stderr);
        return 2;
    }
    if (!catalogo_inserir(catalogo, &jogo)) {
        fprintf(stderr, "ID ja cadastrado ou falha de memoria: %s\n", argv[3]);
        return 1;
    }
    if (!catalogo_salvar(catalogo, caminho)) {
        fputs("Erro ao salvar o CSV\n", stderr);
        return 1;
    }
    puts("{\"ok\":true}");
    return 0;
}

static int comando_update(Catalogo *catalogo, const char *caminho, int argc, char **argv) {
    if (argc != 13)
        return 2;
    int id, ano, avaliado, status;
    float nota_geral, minha_nota = 0, horas;
    if (!jogo_converter_int(argv[3], &id) ||
        !jogo_converter_int(argv[12], &avaliado) ||
        !jogo_converter_int(argv[7], &ano) ||
        !jogo_converter_int(argv[11], &status) ||
        !jogo_converter_float(argv[8], &nota_geral) ||
        !jogo_converter_float(argv[10], &horas) ||
        (strcmp(argv[9], "-") != 0 && !jogo_converter_float(argv[9], &minha_nota))) {
        fputs("Campo numerico invalido para alteracao\n", stderr);
        return 2;
    }
    Jogo *jogo = buscar_mutavel(catalogo, id);
    if (jogo == NULL) {
        fputs("Erro: ID nao encontrado\n", stderr);
        return 1;
    }

    Jogo atualizado = *jogo;
    atualizado.minha_nota = minha_nota;
    atualizado.ano_lancamento = ano;
    atualizado.nota_geral = nota_geral;
    atualizado.horas_jogadas = horas;
    atualizado.status = (StatusJogo)status;
    if (strlen(argv[4]) >= sizeof(atualizado.nome) ||
        strlen(argv[5]) >= sizeof(atualizado.genero) ||
        strlen(argv[6]) >= sizeof(atualizado.plataforma) ||
        avaliado < 0 || avaliado > 1) {
        fputs("Campos invalidos para alteracao\n", stderr);
        return 2;
    }
    strcpy(atualizado.nome, argv[4]);
    strcpy(atualizado.genero, argv[5]);
    strcpy(atualizado.plataforma, argv[6]);
    atualizado.avaliado = avaliado;
    if (!jogo_validar(&atualizado)) {
        fputs("Campos invalidos para alteracao\n", stderr);
        return 2;
    }
    if (!catalogo_atualizar(catalogo, id, &atualizado) ||
        !catalogo_salvar(catalogo, caminho)) {
        fputs("Erro ao salvar a alteracao\n", stderr);
        return 1;
    }
    puts("{\"ok\":true}");
    return 0;
}

static int comando_remove(Catalogo *catalogo, const char *caminho, int argc, char **argv) {
    if (argc != 4)
        return 2;
    int id;
    if (!jogo_converter_int(argv[3], &id)) {
        fputs("ID invalido para remocao\n", stderr);
        return 2;
    }
    if (!catalogo_remover(catalogo, id)) {
        fputs("ID nao encontrado\n", stderr);
        return 1;
    }
    if (!catalogo_salvar(catalogo, caminho)) {
        fputs("Erro ao salvar o CSV\n", stderr);
        return 1;
    }
    puts("{\"ok\":true}");
    return 0;
}

static int comando_get(Catalogo *catalogo, int argc, char **argv) {
    if (argc != 4 && argc != 5)
        return 2;
    int id;
    if (!jogo_converter_int(argv[3], &id)) {
        fputs("ID de consulta invalido\n", stderr);
        return 2;
    }
    const char *metodo;
    if (argc == 5)
        metodo = argv[4];
    else
        metodo = "sequencial";
    const Jogo *jogo = catalogo_buscar(catalogo, id, metodo, NULL);
    jogo_imprimir_json(jogo);
    putchar('\n');
    if (jogo == NULL)
        return 1;
    return 0;
}

static int comando_find_name(const Catalogo *catalogo, int argc, char **argv) {
    if (argc != 4)
        return 2;
    putchar('[');
    int primeiro = 1;
    for (int i = 0; i < catalogo->tamanho; i++) {
        if (strstr(catalogo->itens[i].nome, argv[3]) != NULL) {
            if (!primeiro)
                putchar(',');
            jogo_imprimir_json(&catalogo->itens[i]);
            primeiro = 0;
        }
    }
    puts("]");
    return 0;
}

static int comando_filter(const Catalogo *catalogo, int argc, char **argv) {
    if (argc != 5)
        return 2;
    int por_status = strcmp(argv[3], "status") == 0;
    int status = 0;
    if (strcmp(argv[3], "genero") != 0 && strcmp(argv[3], "plataforma") != 0 && !por_status) {
        fputs("Campo de filtro invalido\n", stderr);
        return 2;
    }
    if (por_status && !jogo_converter_int(argv[4], &status)) {
        fputs("Status invalido\n", stderr);
        return 2;
    }
    if (por_status && (status < NAO_INICIADO || status > FINALIZADO)) {
        fputs("Status invalido\n", stderr);
        return 2;
    }

    int primeiro = 1;
    putchar('[');
    for (int i = 0; i < catalogo->tamanho; i++) {
        const Jogo *jogo = &catalogo->itens[i];
        int combina;
        if (por_status)
            combina = jogo->status == (StatusJogo)status;
        else if (strcmp(argv[3], "genero") == 0)
            combina = strcmp(jogo->genero, argv[4]) == 0;
        else
            combina = strcmp(jogo->plataforma, argv[4]) == 0;

        if (combina) {
            if (!primeiro)
                putchar(',');
            jogo_imprimir_json(jogo);
            primeiro = 0;
        }
    }
    puts("]");
    return 0;
}

static int ler_consultas(const char *caminho, int **ids, int *quantidade) {
    FILE *arquivo = fopen(caminho, "r");
    if (arquivo == NULL)
        return 0;
    int capacidade = 0;
    char linha[100];
    while (fgets(linha, sizeof(linha), arquivo) != NULL) {
        int valor;
        size_t comprimento = strlen(linha);
        if (comprimento == sizeof(linha) - 1 && linha[comprimento - 1] != '\n') {
            free(*ids);
            *ids = NULL;
            fclose(arquivo);
            return 0;
        }
        if (!jogo_converter_int(linha, &valor)) {
            free(*ids);
            *ids = NULL;
            fclose(arquivo);
            return 0;
        }
        if (*quantidade == capacidade) {
            int nova_capacidade;
            if (capacidade == 0)
                nova_capacidade = 128;
            else
                nova_capacidade = capacidade * 2;
            int *novos_ids = realloc(*ids, nova_capacidade * sizeof(int));
            if (novos_ids == NULL) {
                free(*ids);
                *ids = NULL;
                fclose(arquivo);
                return 0;
            }
            *ids = novos_ids;
            capacidade = nova_capacidade;
        }
        (*ids)[(*quantidade)++] = valor;
    }
    int correto = !ferror(arquivo);
    fclose(arquivo);
    return correto;
}

static int comando_bench_search(Catalogo *catalogo, int argc, char **argv) {
    if (argc != 5 && argc != 6)
        return 2;
    const char *metodo = argv[3];
    if (strcmp(metodo, "sequencial") != 0 && strcmp(metodo, "binaria") != 0 &&
        strcmp(metodo, "salto") != 0 && strcmp(metodo, "hash") != 0) {
        fputs("Metodo de busca invalido\n", stderr);
        return 2;
    }

    int *ids = NULL;
    int quantidade = 0;
    if (!ler_consultas(argv[4], &ids, &quantidade)) {
        fputs("Arquivo de consultas invalido\n", stderr);
        return 2;
    }

    long long tempo_preparacao = 0;
    struct timespec inicio, fim;
    if (strcmp(metodo, "binaria") == 0 || strcmp(metodo, "salto") == 0) {
        clock_gettime(CLOCK_MONOTONIC, &inicio);
        int correto = catalogo_reindexar(catalogo);
        clock_gettime(CLOCK_MONOTONIC, &fim);
        tempo_preparacao = calcular_tempo(inicio, fim);
        if (!correto) {
            free(ids);
            fputs("Falha ao criar indice\n", stderr);
            return 1;
        }
    } else if (strcmp(metodo, "hash") == 0) {
        int capacidade = catalogo->hash_capacidade;
        if (argc == 6) {
            int numero;
            if (!jogo_converter_int(argv[5], &numero) || numero <= 0) {
                free(ids);
                fputs("Capacidade hash invalida\n", stderr);
                return 2;
            }
            capacidade = numero;
        }
        clock_gettime(CLOCK_MONOTONIC, &inicio);
        int correto = hash_construir_capacidade(catalogo, capacidade);
        clock_gettime(CLOCK_MONOTONIC, &fim);
        tempo_preparacao = calcular_tempo(inicio, fim);
        if (!correto) {
            free(ids);
            fputs("Falha ao construir hash\n", stderr);
            return 1;
        }
    }

    int encontradas = 0;
    int comparacoes = 0;
    clock_gettime(CLOCK_MONOTONIC, &inicio);
    for (int i = 0; i < quantidade; i++) {
        int feitas = 0;
        if (catalogo_buscar(catalogo, ids[i], metodo, &feitas) != NULL)
            encontradas++;
        comparacoes += feitas;
    }
    clock_gettime(CLOCK_MONOTONIC, &fim);
    long long tempo = calcular_tempo(inicio, fim);
    printf("{\"consultas\":%d,\"encontradas\":%d,\"comparacoes\":%d,"
           "\"preparacao_ns\":%lld,\"tempo_ns\":%lld,\"capacidade\":%d,"
           "\"colisoes\":%d}\n", quantidade, encontradas, comparacoes,
           tempo_preparacao, tempo, catalogo->hash_capacidade, catalogo->hash_colisoes);
    free(ids);
    return 0;
}

static int comando_report(const Catalogo *catalogo, int argc, char **argv) {
    if (argc != 5)
        return 2;
    Criterio criterio;
    if (!criterio_parse(argv[3], &criterio)) {
        fputs("Criterio invalido\n", stderr);
        return 2;
    }

    int quantidade = 0;
    for (int i = 0; i < catalogo->tamanho; i++) {
        if (criterio != POR_MINHA_NOTA || catalogo->itens[i].avaliado)
            quantidade++;
    }
    Jogo *jogos = NULL;
    if (quantidade > 0)
        jogos = malloc(quantidade * sizeof(Jogo));
    if (quantidade > 0 && jogos == NULL) {
        fputs("Falha de memoria\n", stderr);
        return 1;
    }
    int posicao = 0;
    for (int i = 0; i < catalogo->tamanho; i++) {
        if (criterio != POR_MINHA_NOTA || catalogo->itens[i].avaliado)
            jogos[posicao++] = catalogo->itens[i];
    }

    MetricasOrdenacao metricas;
    struct timespec inicio, fim;
    clock_gettime(CLOCK_MONOTONIC, &inicio);
    int correto = ordenar_jogos(jogos, quantidade, criterio, argv[4], &metricas);
    clock_gettime(CLOCK_MONOTONIC, &fim);
    if (!correto) {
        free(jogos);
        fputs("Falha na ordenacao ou algoritmo invalido\n", stderr);
        return 2;
    }

    printf("{\"jogos\":[");
    for (int i = 0; i < quantidade; i++) {
        if (i > 0)
            putchar(',');
        jogo_imprimir_json(&jogos[i]);
    }
    printf("],\"comparacoes\":%llu,\"movimentacoes\":%llu,\"tempo_ns\":%lld}\n",
           metricas.comparacoes, metricas.movimentacoes, calcular_tempo(inicio, fim));
    free(jogos);
    return 0;
}

static int comando_stats(const Catalogo *catalogo) {
    int status[3] = {0, 0, 0};
    int avaliados = 0;
    double total_horas = 0;
    double soma_notas = 0;
    for (int i = 0; i < catalogo->tamanho; i++) {
        const Jogo *jogo = &catalogo->itens[i];
        status[jogo->status]++;
        total_horas += jogo->horas_jogadas;
        if (jogo->avaliado) {
            avaliados++;
            soma_notas += jogo->minha_nota;
        }
    }
    int jogados = status[JOGANDO] + status[FINALIZADO];
    double percentual = 0;
    if (catalogo->tamanho > 0)
        percentual = 100.0 * (double)jogados / (double)catalogo->tamanho;
    printf("{\"total\":%d,\"jogados\":%d,\"percentual_jogados\":%.4f,"
           "\"avaliados\":%d,\"media_pessoal\":", catalogo->tamanho,
           jogados, percentual, avaliados);
    if (avaliados == 0)
        printf("null");
    else
        printf("%.2f", soma_notas / avaliados);
    printf(",\"horas\":%.2f,\"status\":[%d,%d,%d]}\n",
           total_horas, status[0], status[1], status[2]);
    return 0;
}

static int comando_rate(Catalogo *catalogo, const char *caminho, int argc, char **argv) {
    if (argc != 5 && argc != 6 && argc != 7)
        return 2;
    int id;
    float nota;
    int novo_status = -1;
    int atualizar_horas = argc == 7;
    float horas = 0;
    if (!jogo_converter_int(argv[3], &id) || !jogo_converter_float(argv[4], &nota) ||
        nota < 0 || nota > 5) {
        fputs("ID ou nota invalida\n", stderr);
        return 2;
    }
    if (argc == 6) {
        if (!jogo_converter_int(argv[5], &novo_status)) {
            fputs("Status invalido\n", stderr);
            return 2;
        }
    }
    if (atualizar_horas) {
        if (!jogo_converter_int(argv[5], &novo_status) ||
            !jogo_converter_float(argv[6], &horas) ||
            novo_status < NAO_INICIADO || novo_status > FINALIZADO || horas < 0) {
            fputs("Status ou horas invalidos\n", stderr);
            return 2;
        }
    }
    if (argc == 6 && novo_status != JOGANDO && novo_status != FINALIZADO) {
        return 2;
    }
    Jogo *jogo = buscar_mutavel(catalogo, id);
    if (jogo == NULL) {
        fputs("ID nao encontrado\n", stderr);
        return 1;
    }
    if (jogo->status == NAO_INICIADO &&
        (novo_status == -1 || novo_status == NAO_INICIADO)) {
        fputs("Informe se esta jogando (1) ou finalizou (2)\n", stderr);
        return 1;
    }
    if (jogo->status != NAO_INICIADO && novo_status != -1 &&
        novo_status != NAO_INICIADO) {
        fputs("Status so pode ser definido para jogo nao iniciado\n", stderr);
        return 2;
    }

    Jogo atualizado = *jogo;
    atualizado.minha_nota = nota;
    atualizado.avaliado = 1;
    if (novo_status != -1 && novo_status != NAO_INICIADO)
        atualizado.status = (StatusJogo)novo_status;
    if (atualizar_horas)
        atualizado.horas_jogadas = horas;
    if (!catalogo_atualizar(catalogo, id, &atualizado) ||
        !catalogo_salvar(catalogo, caminho)) {
        fputs("Erro ao salvar a avaliacao\n", stderr);
        return 1;
    }
    puts("{\"ok\":true}");
    return 0;
}

static int comando_unrate(Catalogo *catalogo, const char *caminho, int argc, char **argv) {
    if (argc != 4)
        return 2;
    int id;
    if (!jogo_converter_int(argv[3], &id)) {
        fputs("ID invalido\n", stderr);
        return 2;
    }
    Jogo *jogo = buscar_mutavel(catalogo, id);
    if (jogo == NULL) {
        fputs("ID nao encontrado\n", stderr);
        return 1;
    }
    Jogo atualizado = *jogo;
    atualizado.minha_nota = 0;
    atualizado.avaliado = 0;
    if (!catalogo_atualizar(catalogo, id, &atualizado) ||
        !catalogo_salvar(catalogo, caminho)) {
        fputs("Erro ao remover a avaliacao\n", stderr);
        return 1;
    }
    puts("{\"ok\":true}");
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "Uso: %s catalogo.csv comando [argumentos]\n", argv[0]);
        return 2;
    }

    Catalogo catalogo;
    if (!catalogo_inicializar(&catalogo)) {
        fputs("Falha de memoria\n", stderr);
        return 1;
    }
    if (!catalogo_carregar(&catalogo, argv[1])) {
        fputs("Erro ao carregar o CSV\n", stderr);
        catalogo_liberar(&catalogo);
        return 1;
    }

    int resultado;
    if (strcmp(argv[2], "add") == 0)
        resultado = comando_add(&catalogo, argv[1], argc, argv);
    else if (strcmp(argv[2], "update") == 0)
        resultado = comando_update(&catalogo, argv[1], argc, argv);
    else if (strcmp(argv[2], "remove") == 0)
        resultado = comando_remove(&catalogo, argv[1], argc, argv);
    else if (strcmp(argv[2], "get") == 0)
        resultado = comando_get(&catalogo, argc, argv);
    else if (strcmp(argv[2], "find-name") == 0)
        resultado = comando_find_name(&catalogo, argc, argv);
    else if (strcmp(argv[2], "filter") == 0)
        resultado = comando_filter(&catalogo, argc, argv);
    else if (strcmp(argv[2], "bench-search") == 0)
        resultado = comando_bench_search(&catalogo, argc, argv);
    else if (strcmp(argv[2], "report") == 0)
        resultado = comando_report(&catalogo, argc, argv);
    else if (strcmp(argv[2], "stats") == 0)
        resultado = comando_stats(&catalogo);
    else if (strcmp(argv[2], "rate") == 0)
        resultado = comando_rate(&catalogo, argv[1], argc, argv);
    else if (strcmp(argv[2], "unrate") == 0)
        resultado = comando_unrate(&catalogo, argv[1], argc, argv);
    else if (strcmp(argv[2], "list") == 0 && argc == 3) {
        putchar('[');
        for (int i = 0; i < catalogo.tamanho; i++) {
            if (i > 0)
                putchar(',');
            jogo_imprimir_json(&catalogo.itens[i]);
        }
        puts("]");
        resultado = 0;
    } else if (strcmp(argv[2], "export") == 0 && argc == 4) {
        if (!catalogo_salvar(&catalogo, argv[3])) {
            fputs("Erro ao exportar o CSV\n", stderr);
            resultado = 1;
        } else {
            puts("{\"ok\":true}");
            resultado = 0;
        }
    } else {
        fprintf(stderr, "Uso: %s catalogo.csv comando [argumentos]\n", argv[0]);
        resultado = 2;
    }

    catalogo_liberar(&catalogo);
    return resultado;
}
