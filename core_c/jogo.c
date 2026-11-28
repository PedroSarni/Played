#define _POSIX_C_SOURCE 200809L
#include "jogo.h"
#include "busca.h"
#include "hash.h"
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <limits.h>
#include <sys/stat.h>
#include "line_reader.h"

static void err(char *e, size_t n, const char *s)
{
    if (e && n)
        snprintf(e, n, "%s", s);
}
static int texto_ok(const char *s, size_t max)
{
    if (!s) return 0;
    const char *fim = memchr(s, '\0', max);
    if (!fim) return 0;
    for (const char *p = s; p < fim; p++)
        if (*p == '\n' || *p == '\r') return 0;
    return 1;
}
int jogo_validar(const Jogo *j, char *e, size_t n)
{
    if (!j)
    {
        err(e, n, "registro ausente");
        return 0;
    }
    if (j->id < 0)
    {
        err(e, n, "id deve ser nao negativo");
        return 0;
    }
    if (!texto_ok(j->nome, NOME_MAX) || !j->nome[0] || !texto_ok(j->genero, TEXTO_MAX) || !texto_ok(j->plataforma, TEXTO_MAX))
    {
        err(e, n, "nome, genero ou plataforma invalido/maior que o limite");
        return 0;
    }
    if (j->ano_lancamento < 0 || j->ano_lancamento > 2100 || !isfinite(j->nota_geral) || j->nota_geral < 0 || j->nota_geral > 5 || !isfinite(j->horas_jogadas) || j->horas_jogadas < 0 || j->status < NAO_INICIADO || j->status > FINALIZADO || !(j->avaliado == 0 || j->avaliado == 1))
    {
        err(e, n, "campo numerico fora do intervalo");
        return 0;
    }
    if (j->avaliado && (!isfinite(j->minha_nota) || j->minha_nota < 0 || j->minha_nota > 5))
    {
        err(e, n, "minha_nota deve estar entre 0 e 5");
        return 0;
    }
    if (!j->avaliado && j->minha_nota != 0)
    {
        err(e, n, "minha_nota deve ser vazia quando avaliado=0");
        return 0;
    }
    return 1;
}
int catalogo_inicializar(Catalogo *c)
{
    if (!c)
        return 0;
    memset(c, 0, sizeof *c);
    return hash_construir(c);
}
static int reservar(Catalogo *c);
void catalogo_liberar(Catalogo *c)
{
    if (!c)
        return;
    free(c->itens);
    free(c->por_id);
    hash_limpar(c);
    memset(c, 0, sizeof *c);
}
static void merge_indices(const Catalogo *c, size_t *v, size_t *tmp, size_t lo, size_t hi)
{
    if (hi - lo < 2) return;
    size_t mid = lo + (hi - lo) / 2;
    merge_indices(c, v, tmp, lo, mid);
    merge_indices(c, v, tmp, mid, hi);
    size_t i = lo, j = mid, k = lo;
    while (i < mid && j < hi)
        tmp[k++] = c->itens[v[i]].id <= c->itens[v[j]].id ? v[i++] : v[j++];
    while (i < mid) tmp[k++] = v[i++];
    while (j < hi) tmp[k++] = v[j++];
    for (i = lo; i < hi; i++) v[i] = tmp[i];
}
int catalogo_reindexar(Catalogo *c)
{
    if (!c)
        return 0;
    if (c->tamanho > SIZE_MAX / sizeof *c->por_id)
        return 0;
    if (c->indice_tamanho == c->tamanho && c->por_id)
        return 1;
    free(c->por_id);
    c->por_id = c->tamanho ? malloc(c->tamanho * sizeof *c->por_id) : NULL;
    if (c->tamanho && !c->por_id)
    {
        c->indice_tamanho = 0;
        return 0;
    }
    c->indice_tamanho = c->tamanho;
    for (size_t i = 0; i < c->tamanho; i++) c->por_id[i] = i;
    size_t *tmp = c->tamanho ? malloc(c->tamanho * sizeof *tmp) : NULL;
    if (c->tamanho && !tmp) { free(c->por_id); c->por_id = NULL; c->indice_tamanho = 0; return 0; }
    merge_indices(c, c->por_id, tmp, 0, c->tamanho);
    free(tmp);
    return 1;
}
static int reservar(Catalogo *c)
{
    if (c->tamanho < c->capacidade)
        return 1;
    if (c->capacidade > SIZE_MAX / 2)
        return 0;
    size_t cap = c->capacidade ? c->capacidade * 2 : 16;
    if (cap > SIZE_MAX / sizeof *c->itens)
        return 0;
    Jogo *p = realloc(c->itens, cap * sizeof *p);
    if (!p)
        return 0;
    c->itens = p;
    c->capacidade = cap;
    return 1;
}
int catalogo_inserir(Catalogo *c, const Jogo *j, char *e, size_t n)
{
    if (!c || !jogo_validar(j, e, n))
        return 0;
    if (hash_buscar(c, j->id, NULL))
    {
        err(e, n, "id duplicado");
        return 0;
    }
    if (!reservar(c))
    {
        err(e, n, "falha de memoria ao reservar registro");
        return 0;
    }
    size_t indice = c->tamanho;
    c->itens[c->tamanho++] = *j;
    if (!hash_inserir(c, j->id, indice))
    {
        c->tamanho--;
        err(e, n, "falha ao inserir registro na tabela hash");
        return 0;
    }
    free(c->por_id);
    c->por_id = NULL;
    c->indice_tamanho = 0;
    return 1;
}
int catalogo_atualizar(Catalogo *c, int id, const Jogo *j, char *e, size_t n)
{
    if (!c || !j || j->id != id || !jogo_validar(j, e, n))
    {
        if (e && n && j && j->id != id)
            err(e, n, "id e imutavel");
        return 0;
    }
    for (size_t i = 0; i < c->tamanho; i++)
        if (c->itens[i].id == id)
        {
            c->itens[i] = *j;
            return 1;
        }
    err(e, n, "id nao encontrado");
    return 0;
}
int catalogo_remover(Catalogo *c, int id, char *e, size_t n)
{
    if (!c || id < 0)
    {
        err(e, n, "id invalido");
        return 0;
    }
    size_t indice = 0;
    while (indice < c->tamanho && c->itens[indice].id != id)
        indice++;
    if (indice == c->tamanho)
    {
        err(e, n, "id nao encontrado");
        return 0;
    }
    size_t novo_tamanho = c->tamanho - 1;
    Jogo *novos_itens = novo_tamanho ? malloc(novo_tamanho * sizeof *novos_itens) : NULL;
    if (novo_tamanho && !novos_itens)
    {
        err(e, n, "falha de memoria ao preparar remocao");
        return 0;
    }
    for (size_t origem = 0, destino = 0; origem < c->tamanho; origem++)
        if (origem != indice) novos_itens[destino++] = c->itens[origem];
    Catalogo novo_indice = {0};
    novo_indice.itens = novos_itens;
    novo_indice.tamanho = novo_tamanho;
    novo_indice.capacidade = novo_tamanho;
    size_t capacidade_hash = c->hash_capacidade ? c->hash_capacidade : 17;
    if (!hash_construir_capacidade(&novo_indice, capacidade_hash))
    {
        free(novos_itens);
        err(e, n, "falha ao preparar tabela hash apos remocao");
        return 0;
    }
    if (!hash_remover(c, id))
    {
        hash_limpar(&novo_indice);
        free(novos_itens);
        err(e, n, "id ausente na tabela hash");
        return 0;
    }
    memmove(&c->itens[indice], &c->itens[indice + 1], (c->tamanho - indice - 1) * sizeof *c->itens);
    c->tamanho = novo_tamanho;
    hash_limpar(c);
    c->baldes = novo_indice.baldes;
    c->hash_capacidade = novo_indice.hash_capacidade;
    c->hash_colisoes = novo_indice.hash_colisoes;
    novo_indice.baldes = NULL;
    novo_indice.hash_capacidade = 0;
    free(novos_itens);
    free(c->por_id);
    c->por_id = NULL;
    c->indice_tamanho = 0;
    return 1;
}
const Jogo *catalogo_buscar(Catalogo *c, int id, const char *m, size_t *cmp)
{
    if (!m || !strcmp(m, "sequencial"))
        return busca_sequencial(c, id, cmp);
    if (!strcmp(m, "binaria"))
        return busca_binaria(c, id, cmp);
    if (!strcmp(m, "salto"))
        return busca_salto(c, id, cmp);
    if (!strcmp(m, "hash"))
        return hash_buscar(c, id, cmp);
    if (cmp)
        *cmp = 0;
    return NULL;
}

static int csv_ler_linha(char *linha, char campos[][512], size_t max)
{
    size_t k = 0;
    char *p = linha;
    while (*p && k < max)
    {
        char *out = campos[k++];
        size_t z = 0;
        if (*p == '"')
        {
            p++;
            int fechou = 0;
            while (*p)
            {
                if (*p == '"' && p[1] == '"')
                {
                    if (z >= 511)
                        return -1;
                    out[z++] = '"';
                    p += 2;
                }
                else if (*p == '"')
                {
                    p++;
                    fechou = 1;
                    break;
                }
                else
                {
                    if (z >= 511)
                        return -1;
                    out[z++] = *p++;
                }
            }
            if (!fechou || (*p && *p != ',')) return -1;
        }
        else
            while (*p && *p != ',' && *p != '\n' && *p != '\r')
            {
                if (*p == '"') return -1;
                if (z >= 511)
                    return -1;
                out[z++] = *p++;
            }
        out[z] = 0;
        if (*p == ',')
        {
            if (k == max) return -1;
            p++;
        }
        else if (*p == '\0')
            break;
        else
            return -1;
    }
    return k == max && !*p ? (int)k : -1;
}
static int num_i(const char *s, int *v)
{
    char *q;
    errno = 0;
    long x = strtol(s, &q, 10);
    if (errno || q == s || *q || x < 0 || x > 2147483647L)
        return 0;
    *v = (int)x;
    return 1;
}
static int num_f(const char *s, float *v, int vazio)
{
    if (vazio && !s[0])
    {
        *v = 0;
        return 1;
    }
    char *q;
    errno = 0;
    float x = strtof(s, &q);
    if (errno || q == s || *q || !isfinite(x))
        return 0;
    *v = x;
    return 1;
}
int catalogo_carregar(Catalogo *c, const char *path, char *e, size_t n)
{
    Catalogo novo;
    if (!c || !path || !catalogo_inicializar(&novo))
    {
        err(e, n, "falha ao iniciar catalogo");
        return 0;
    }
    FILE *f = fopen(path, "r");
    if (!f)
    {
        err(e, n, "nao foi possivel abrir CSV");
        catalogo_liberar(&novo);
        return 0;
    }
    char *line = NULL;
    size_t cap = 0;
    ssize_t len;
    int linha = 0, ok = 1, cabecalho = 0;
    for (;;)
    {
        errno = 0;
        len = getline(&line, &cap, f);
        if (len == -1)
        {
            if (errno || ferror(f)) ok = 0;
            break;
        }
        linha++;
        if (linha == 1)
        {
            while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) line[--len] = 0;
            cabecalho = !strcmp(line, "id,nome,genero,plataforma,ano_lancamento,nota_geral,minha_nota,horas_jogadas,status,avaliado");
            if (!cabecalho) ok = 0;
            if (!ok) break;
            continue;
        }
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) line[--len] = 0;
        if (len == 0) continue;
        char campos[10][512];
        char *v[10];
        for (int k = 0; k < 10; k++)
            v[k] = campos[k];
        if (csv_ler_linha(line, campos, 10) != 10)
        {
            ok = 0;
            break;
        }
        Jogo j = {0};
        int status = 0;
        int valid = num_i(v[0], &j.id) && num_i(v[4], &j.ano_lancamento) && num_f(v[5], &j.nota_geral, 0) && num_f(v[6], &j.minha_nota, 1) && num_f(v[7], &j.horas_jogadas, 0) && num_i(v[8], &status) && num_i(v[9], &j.avaliado);
        j.status = (StatusJogo)status;
        if (!valid || strlen(v[1]) >= sizeof j.nome || strlen(v[2]) >= sizeof j.genero || strlen(v[3]) >= sizeof j.plataforma)
        {
            ok = 0;
            break;
        }
        strcpy(j.nome, v[1]);
        strcpy(j.genero, v[2]);
        strcpy(j.plataforma, v[3]);
        if (!jogo_validar(&j, e, n))
        {
            ok = 0;
            break;
        }
        int duplicado = 0;
        for (size_t i = 0; i < novo.tamanho; i++) if (novo.itens[i].id == j.id) { duplicado = 1; break; }
        if (duplicado || !reservar(&novo)) { ok = 0; break; }
        novo.itens[novo.tamanho++] = j;
    }
    free(line);
    if (ferror(f)) ok = 0;
    if (fclose(f)) ok = 0;
    if (!cabecalho) ok = 0;
    if (!ok)
    {
        char msg[128];
        snprintf(msg, sizeof msg, "CSV invalido ou registro duplicado na linha %d", linha);
        err(e, n, msg);
        catalogo_liberar(&novo);
        return 0;
    }
    if (!hash_construir(&novo)) { err(e, n, "falha ao construir tabela hash"); catalogo_liberar(&novo); return 0; }
    catalogo_liberar(c);
    *c = novo;
    return 1;
}
static void csv_text(FILE *f, const char *s)
{
    fputc('"', f);
    for (; *s; s++)
    {
        if (*s == '"')
            fputc('"', f);
        fputc(*s, f);
    }
    fputc('"', f);
}
int catalogo_salvar(const Catalogo *c, const char *path, char *e, size_t n)
{
    if (!c || !path || !path[0] || (c->tamanho && !c->itens))
    {
        err(e, n, "catalogo ou caminho de saida invalido");
        return 0;
    }
    for (size_t i = 0; i < c->tamanho; i++)
        if (!jogo_validar(&c->itens[i], e, n)) return 0;
    size_t caminho_tam = strlen(path);
    if (caminho_tam > SIZE_MAX - 16)
    {
        err(e, n, "caminho de saida muito longo");
        return 0;
    }
    char *temporario = malloc(caminho_tam + 16);
    if (!temporario)
    {
        err(e, n, "falha de memoria ao preparar CSV");
        return 0;
    }
    snprintf(temporario, caminho_tam + 16, "%s.tmp.XXXXXX", path);
    int fd = mkstemp(temporario);
    if (fd < 0)
    {
        free(temporario);
        err(e, n, "nao foi possivel criar arquivo CSV temporario");
        return 0;
    }
    struct stat estado_anterior;
    if (stat(path, &estado_anterior) == 0 && fchmod(fd, estado_anterior.st_mode & 0777) != 0)
    {
        close(fd);
        unlink(temporario);
        free(temporario);
        err(e, n, "nao foi possivel preservar permissoes do CSV");
        return 0;
    }
    FILE *f = fdopen(fd, "w");
    if (!f)
    {
        close(fd);
        unlink(temporario);
        free(temporario);
        err(e, n, "nao foi possivel abrir arquivo CSV temporario");
        return 0;
    }
    int ok = fputs("id,nome,genero,plataforma,ano_lancamento,nota_geral,minha_nota,horas_jogadas,status,avaliado\n", f) >= 0;
    for (size_t i = 0; i < c->tamanho; i++)
    {
        const Jogo *j = &c->itens[i];
        if (fprintf(f, "%d,", j->id) < 0) ok = 0;
        csv_text(f, j->nome);
        if (fputc(',', f) == EOF) ok = 0;
        csv_text(f, j->genero);
        if (fputc(',', f) == EOF) ok = 0;
        csv_text(f, j->plataforma);
        if (fprintf(f, ",%d,%.9g,", j->ano_lancamento, j->nota_geral) < 0) ok = 0;
        if (j->avaliado)
            if (fprintf(f, "%.9g", j->minha_nota) < 0) ok = 0;
        if (fprintf(f, ",%.9g,%d,%d\n", j->horas_jogadas, j->status, j->avaliado) < 0) ok = 0;
    }
    if (ferror(f)) ok = 0;
    if (fclose(f)) ok = 0;
    if (ok && rename(temporario, path) == 0)
    {
        free(temporario);
        return 1;
    }
    unlink(temporario);
    free(temporario);
    if (!ok)
    {
        err(e, n, "falha ao gravar CSV");
        return 0;
    }
    err(e, n, "falha ao substituir CSV de destino");
    return 0;
}
static void json_str(const char *s)
{
    putchar('"');
    for (; *s; s++)
    {
        unsigned char c = *s;
        if (c == '"' || c == '\\')
            printf("\\%c", c);
        else if (c < 32)
            printf("\\u%04x", c);
        else
            putchar(c);
    }
    putchar('"');
}
void jogo_imprimir_json(const Jogo *j)
{
    if (!j)
    {
        puts("null");
        return;
    }
    printf("{\"id\":%d,\"nome\":", j->id);
    json_str(j->nome);
    printf(",\"genero\":");
    json_str(j->genero);
    printf(",\"plataforma\":");
    json_str(j->plataforma);
    printf(",\"ano_lancamento\":%d,\"nota_geral\":%.2f,\"minha_nota\":", j->ano_lancamento, j->nota_geral);
    if (j->avaliado)
        printf("%.2f", j->minha_nota);
    else
        printf("null");
    printf(",\"horas_jogadas\":%.2f,\"status\":%d,\"avaliado\":%s}", j->horas_jogadas, j->status, j->avaliado ? "true" : "false");
}
