#include "jogo.h"
#include "busca.h"
#include "hash.h"
#include "ordenacao.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <stdint.h>

static void uso(const char *programa) {
    fprintf(stderr, "Uso: %s catalogo.csv comando [argumentos]\n", programa);
}

static int ler_inteiro(const char *texto, int *valor) {
    char *fim;
    errno = 0;
    long numero = strtol(texto, &fim, 10);
    if (errno != 0 || fim == texto || *fim != '\0' || numero < 0 || numero > 2147483647L)
        return 0;
    *valor = (int)numero;
    return 1;
}

static int ler_real(const char *texto, float *valor) {
    char *fim;
    errno = 0;
    float numero = strtof(texto, &fim);
    if (errno != 0 || fim == texto || *fim != '\0' || !isfinite(numero))
        return 0;
    *valor = numero;
    return 1;
}

static int copiar_texto(char *destino, size_t tamanho, const char *origem) {
    if (strlen(origem) >= tamanho)
        return 0;
    strcpy(destino, origem);
    return 1;
}

static int ler_status(const char *texto, StatusJogo *status) {
    int valor;
    if (!ler_inteiro(texto, &valor) || valor > FINALIZADO)
        return 0;
    *status = (StatusJogo)valor;
    return 1;
}

static Jogo *buscar_mutavel(Catalogo *catalogo, int id) {
    for (size_t i = 0; i < catalogo->tamanho; i++) {
        if (catalogo->itens[i].id == id)
            return &catalogo->itens[i];
    }
    return NULL;
}

static int contem_texto(const char *texto, const char *busca) {
    size_t tamanho = strlen(busca);
    if (tamanho == 0)
        return 1;
    while (*texto != '\0') {
        if (strncasecmp(texto, busca, tamanho) == 0)
            return 1;
        texto++;
    }
    return 0;
}

static void imprimir_catalogo(const Catalogo *catalogo) {
    putchar('[');
    for (size_t i = 0; i < catalogo->tamanho; i++) {
        if (i > 0)
            putchar(',');
        jogo_imprimir_json(&catalogo->itens[i]);
    }
    puts("]");
}

static long long calcular_tempo(struct timespec inicio, struct timespec fim) {
    return (long long)(fim.tv_sec - inicio.tv_sec) * 1000000000LL +
           (fim.tv_nsec - inicio.tv_nsec);
}

static void ler_relogio(struct timespec *tempo) {
    clock_gettime(CLOCK_MONOTONIC, tempo);
}

static int comando_add(Catalogo *catalogo, const char *caminho, int argc, char **argv) {
    if (argc != 11)
        return 2;
    Jogo jogo = {0};
    if (!ler_inteiro(argv[3], &jogo.id) ||
        !copiar_texto(jogo.nome, sizeof(jogo.nome), argv[4]) ||
        !copiar_texto(jogo.genero, sizeof(jogo.genero), argv[5]) ||
        !copiar_texto(jogo.plataforma, sizeof(jogo.plataforma), argv[6]) ||
        !ler_inteiro(argv[7], &jogo.ano_lancamento) ||
        !ler_real(argv[8], &jogo.nota_geral) ||
        !ler_real(argv[9], &jogo.horas_jogadas) ||
        !ler_status(argv[10], &jogo.status) || !jogo_validar(&jogo)) {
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
    int id;
    if (!ler_inteiro(argv[3], &id)) {
        fputs("Erro: ID invalido\n", stderr);
        return 2;
    }
    Jogo *jogo = buscar_mutavel(catalogo, id);
    if (jogo == NULL) {
        fputs("Erro: ID nao encontrado\n", stderr);
        return 1;
    }

    Jogo atualizado = *jogo;
    int avaliado;
    int nota_pessoal_valida;
    if (strcmp(argv[9], "-") == 0) {
        atualizado.minha_nota = 0;
        nota_pessoal_valida = 1;
    } else {
        nota_pessoal_valida = ler_real(argv[9], &atualizado.minha_nota);
    }
    if (!copiar_texto(atualizado.nome, sizeof(atualizado.nome), argv[4]) ||
        !copiar_texto(atualizado.genero, sizeof(atualizado.genero), argv[5]) ||
        !copiar_texto(atualizado.plataforma, sizeof(atualizado.plataforma), argv[6]) ||
        !ler_inteiro(argv[7], &atualizado.ano_lancamento) ||
        !ler_real(argv[8], &atualizado.nota_geral) ||
        !nota_pessoal_valida ||
        !ler_real(argv[10], &atualizado.horas_jogadas) ||
        !ler_status(argv[11], &atualizado.status) ||
        !ler_inteiro(argv[12], &avaliado) || avaliado > 1) {
        fputs("Campos invalidos para alteracao\n", stderr);
        return 2;
    }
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
    int id;
    if (argc != 4 || !ler_inteiro(argv[3], &id)) {
        fputs("ID invalido\n", stderr);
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
    int id;
    if ((argc != 4 && argc != 5) || !ler_inteiro(argv[3], &id)) {
        fputs("ID invalido\n", stderr);
        return 2;
    }
    const char *metodo = argc == 5 ? argv[4] : "sequencial";
    const Jogo *jogo = catalogo_buscar(catalogo, id, metodo, NULL);
    jogo_imprimir_json(jogo);
    putchar('\n');
    return jogo == NULL ? 1 : 0;
}

static int comando_find_name(const Catalogo *catalogo, int argc, char **argv) {
    if (argc != 4)
        return 2;
    putchar('[');
    int primeiro = 1;
    for (size_t i = 0; i < catalogo->tamanho; i++) {
        if (contem_texto(catalogo->itens[i].nome, argv[3])) {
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
    if (por_status && (!ler_inteiro(argv[4], &status) || status > FINALIZADO)) {
        fputs("Status invalido\n", stderr);
        return 2;
    }

    int primeiro = 1;
    putchar('[');
    for (size_t i = 0; i < catalogo->tamanho; i++) {
        const Jogo *jogo = &catalogo->itens[i];
        int combina;
        if (por_status)
            combina = jogo->status == (StatusJogo)status;
        else if (strcmp(argv[3], "genero") == 0)
            combina = strcasecmp(jogo->genero, argv[4]) == 0;
        else
            combina = strcasecmp(jogo->plataforma, argv[4]) == 0;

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

static int ler_consultas(const char *caminho, int **ids, size_t *quantidade) {
    FILE *arquivo = fopen(caminho, "r");
    if (arquivo == NULL)
        return 0;
    size_t capacidade = 0;
    char linha[100];
    while (fgets(linha, sizeof(linha), arquivo) != NULL) {
        char *fim;
        errno = 0;
        long valor = strtol(linha, &fim, 10);
        while (*fim == ' ' || *fim == '\t' || *fim == '\r' || *fim == '\n')
            fim++;
        if (errno != 0 || fim == linha || *fim != '\0' || valor < 0 || valor > 2147483647L) {
            free(*ids);
            *ids = NULL;
            fclose(arquivo);
            return 0;
        }
        if (*quantidade == capacidade) {
            size_t nova_capacidade = capacidade == 0 ? 128 : capacidade * 2;
            if (nova_capacidade > SIZE_MAX / sizeof(int)) {
                free(*ids);
                *ids = NULL;
                fclose(arquivo);
                return 0;
            }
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
        (*ids)[(*quantidade)++] = (int)valor;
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
    size_t quantidade = 0;
    if (!ler_consultas(argv[4], &ids, &quantidade)) {
        fputs("Arquivo de consultas invalido\n", stderr);
        return 2;
    }

    long long tempo_preparacao = 0;
    struct timespec inicio, fim;
    if (strcmp(metodo, "binaria") == 0 || strcmp(metodo, "salto") == 0) {
        ler_relogio(&inicio);
        int correto = catalogo_reindexar(catalogo);
        ler_relogio(&fim);
        tempo_preparacao = calcular_tempo(inicio, fim);
        if (!correto) {
            free(ids);
            fputs("Falha ao criar indice\n", stderr);
            return 1;
        }
    } else if (strcmp(metodo, "hash") == 0) {
        size_t capacidade = catalogo->hash_capacidade;
        if (argc == 6) {
            char *fim_numero;
            errno = 0;
            unsigned long long numero = strtoull(argv[5], &fim_numero, 10);
            if (errno != 0 || fim_numero == argv[5] || *fim_numero != '\0' || numero == 0 ||
                numero > SIZE_MAX) {
                free(ids);
                fputs("Capacidade hash invalida\n", stderr);
                return 2;
            }
            capacidade = (size_t)numero;
        }
        ler_relogio(&inicio);
        int correto = hash_construir_capacidade(catalogo, capacidade);
        ler_relogio(&fim);
        tempo_preparacao = calcular_tempo(inicio, fim);
        if (!correto) {
            free(ids);
            fputs("Falha ao construir hash\n", stderr);
            return 1;
        }
    }

    size_t encontradas = 0;
    size_t comparacoes = 0;
    ler_relogio(&inicio);
    for (size_t i = 0; i < quantidade; i++) {
        size_t feitas = 0;
        if (catalogo_buscar(catalogo, ids[i], metodo, &feitas) != NULL)
            encontradas++;
        comparacoes += feitas;
    }
    ler_relogio(&fim);
    long long tempo = calcular_tempo(inicio, fim);
    printf("{\"consultas\":%zu,\"encontradas\":%zu,\"comparacoes\":%zu,"
           "\"preparacao_ns\":%lld,\"tempo_ns\":%lld,\"capacidade\":%zu,"
           "\"colisoes\":%zu}\n", quantidade, encontradas, comparacoes,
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

    size_t quantidade = 0;
    for (size_t i = 0; i < catalogo->tamanho; i++) {
        if (criterio != POR_MINHA_NOTA || catalogo->itens[i].avaliado)
            quantidade++;
    }
    if (quantidade > SIZE_MAX / sizeof(Jogo))
        return 1;
    Jogo *jogos = quantidade == 0 ? NULL : malloc(quantidade * sizeof(Jogo));
    if (quantidade > 0 && jogos == NULL) {
        fputs("Falha de memoria\n", stderr);
        return 1;
    }
    size_t posicao = 0;
    for (size_t i = 0; i < catalogo->tamanho; i++) {
        if (criterio != POR_MINHA_NOTA || catalogo->itens[i].avaliado)
            jogos[posicao++] = catalogo->itens[i];
    }

    MetricasOrdenacao metricas;
    struct timespec inicio, fim;
    ler_relogio(&inicio);
    int correto = ordenar_jogos(jogos, quantidade, criterio, argv[4], &metricas);
    ler_relogio(&fim);
    if (!correto) {
        free(jogos);
        fputs("Falha na ordenacao ou algoritmo invalido\n", stderr);
        return 2;
    }

    printf("{\"jogos\":[");
    for (size_t i = 0; i < quantidade; i++) {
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
    size_t status[3] = {0, 0, 0};
    size_t avaliados = 0;
    double total_horas = 0;
    double soma_notas = 0;
    for (size_t i = 0; i < catalogo->tamanho; i++) {
        const Jogo *jogo = &catalogo->itens[i];
        status[jogo->status]++;
        total_horas += jogo->horas_jogadas;
        if (jogo->avaliado) {
            avaliados++;
            soma_notas += jogo->minha_nota;
        }
    }
    size_t jogados = status[JOGANDO] + status[FINALIZADO];
    double percentual = catalogo->tamanho == 0 ? 0 :
        100.0 * (double)jogados / (double)catalogo->tamanho;
    printf("{\"total\":%zu,\"jogados\":%zu,\"percentual_jogados\":%.4f,"
           "\"avaliados\":%zu,\"media_pessoal\":", catalogo->tamanho,
           jogados, percentual, avaliados);
    if (avaliados == 0)
        printf("null");
    else
        printf("%.2f", soma_notas / avaliados);
    printf(",\"horas\":%.2f,\"status\":[%zu,%zu,%zu]}\n",
           total_horas, status[0], status[1], status[2]);
    return 0;
}

static int comando_rate(Catalogo *catalogo, const char *caminho, int argc, char **argv) {
    if (argc != 5 && argc != 6)
        return 2;
    int id;
    float nota;
    int novo_status = -1;
    if (!ler_inteiro(argv[3], &id) || !ler_real(argv[4], &nota) || nota < 0 || nota > 5) {
        fputs("ID ou nota invalida\n", stderr);
        return 2;
    }
    if (argc == 6 && (!ler_inteiro(argv[5], &novo_status) ||
        (novo_status != JOGANDO && novo_status != FINALIZADO))) {
        fputs("Status invalido\n", stderr);
        return 2;
    }
    Jogo *jogo = buscar_mutavel(catalogo, id);
    if (jogo == NULL) {
        fputs("ID nao encontrado\n", stderr);
        return 1;
    }
    if (jogo->status == NAO_INICIADO && novo_status == -1) {
        fputs("Informe se esta jogando (1) ou finalizou (2)\n", stderr);
        return 1;
    }
    if (jogo->status != NAO_INICIADO && novo_status != -1) {
        fputs("Status so pode ser definido para jogo nao iniciado\n", stderr);
        return 2;
    }

    Jogo atualizado = *jogo;
    atualizado.minha_nota = nota;
    atualizado.avaliado = 1;
    if (novo_status != -1)
        atualizado.status = (StatusJogo)novo_status;
    if (!catalogo_atualizar(catalogo, id, &atualizado) ||
        !catalogo_salvar(catalogo, caminho)) {
        fputs("Erro ao salvar a avaliacao\n", stderr);
        return 1;
    }
    puts("{\"ok\":true}");
    return 0;
}

static int comando_unrate(Catalogo *catalogo, const char *caminho, int argc, char **argv) {
    int id;
    if (argc != 4 || !ler_inteiro(argv[3], &id)) {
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
        uso(argv[0]);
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
        imprimir_catalogo(&catalogo);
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
        uso(argv[0]);
        resultado = 2;
    }

    catalogo_liberar(&catalogo);
    return resultado;
}
