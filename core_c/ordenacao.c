#include "ordenacao.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

int criterio_parse(const char *s, Criterio *c)
{
    if (!s || !c)
        return 0;
    if (!strcmp(s, "nota_geral") || !strcmp(s, "geral"))
        *c = POR_NOTA_GERAL;
    else if (!strcmp(s, "minha_nota") || !strcmp(s, "pessoal"))
        *c = POR_MINHA_NOTA;
    else if (!strcmp(s, "horas") || !strcmp(s, "horas_jogadas"))
        *c = POR_HORAS;
    else if (!strcmp(s, "ano") || !strcmp(s, "ano_lancamento"))
        *c = POR_ANO;
    else if (!strcmp(s, "nome"))
        *c = POR_NOME;
    else
        return 0;
    return 1;
}
int jogo_comparar(const Jogo *a, const Jogo *b, Criterio c)
{
    int r = 0;
    switch (c)
    {
    case POR_NOTA_GERAL:
        r = (a->nota_geral < b->nota_geral) - (a->nota_geral > b->nota_geral);
        break;
    case POR_MINHA_NOTA:
        r = (a->minha_nota < b->minha_nota) - (a->minha_nota > b->minha_nota);
        break;
    case POR_HORAS:
        r = (a->horas_jogadas < b->horas_jogadas) - (a->horas_jogadas > b->horas_jogadas);
        break;
    case POR_ANO:
        r = (a->ano_lancamento < b->ano_lancamento) - (a->ano_lancamento > b->ano_lancamento);
        break;
    case POR_NOME:
        r = strcasecmp(a->nome, b->nome);
        if (r < 0)
            r = -1;
        if (r > 0)
            r = 1;
        break;
    }
    if (r)
        return r;
    return (a->id > b->id) - (a->id < b->id);
}
static int antes(const Jogo *a, const Jogo *b, Criterio c, MetricasOrdenacao *m)
{
    m->comparacoes++;
    return jogo_comparar(a, b, c) < 0;
}
static void insertion(Jogo *v, size_t n, Criterio c, MetricasOrdenacao *m)
{
    for (size_t i = 1; i < n; i++)
    {
        Jogo chave = v[i];
        m->movimentacoes++;
        size_t j = i;
        while (j > 0 && antes(&chave, &v[j - 1], c, m))
        {
            v[j] = v[j - 1];
            m->movimentacoes++;
            j--;
        }
        v[j] = chave;
        m->movimentacoes++;
    }
}
static void merge_rec(Jogo *v, Jogo *tmp, size_t lo, size_t hi, Criterio c, MetricasOrdenacao *m)
{
    if (hi - lo < 2)
        return;
    size_t mid = lo + (hi - lo) / 2;
    merge_rec(v, tmp, lo, mid, c, m);
    merge_rec(v, tmp, mid, hi, c, m);
    size_t i = lo, j = mid, k = lo;
    while (i < mid && j < hi)
    {
        if (antes(&v[i], &v[j], c, m))
            tmp[k++] = v[i++];
        else
            tmp[k++] = v[j++];
        m->movimentacoes++;
    }
    while (i < mid)
    {
        tmp[k++] = v[i++];
        m->movimentacoes++;
    }
    while (j < hi)
    {
        tmp[k++] = v[j++];
        m->movimentacoes++;
    }
    for (i = lo; i < hi; i++)
    {
        v[i] = tmp[i];
        m->movimentacoes++;
    }
}
static void sift(Jogo *v, size_t raiz, size_t n, Criterio c, MetricasOrdenacao *m)
{
    for (;;)
    {
        size_t filho = 2 * raiz + 1;
        if (filho >= n)
            break;
        if (filho + 1 < n && antes(&v[filho], &v[filho + 1], c, m))
            filho++;
        if (!antes(&v[raiz], &v[filho], c, m))
            break;
        Jogo t = v[raiz];
        v[raiz] = v[filho];
        v[filho] = t;
        m->movimentacoes += 3;
        raiz = filho;
    }
}
static void heap(Jogo *v, size_t n, Criterio c, MetricasOrdenacao *m)
{
    for (size_t i = n / 2; i > 0; i--)
        sift(v, i - 1, n, c, m);
    for (size_t fim = n; fim > 1; fim--)
    {
        Jogo t = v[0];
        v[0] = v[fim - 1];
        v[fim - 1] = t;
        m->movimentacoes += 3;
        sift(v, 0, fim - 1, c, m);
    }
}
int ordenar_jogos(Jogo *v, size_t n, Criterio c, const char *alg, MetricasOrdenacao *m)
{
    if ((!v && n) || !alg || !m)
        return 0;
    m->comparacoes = m->movimentacoes = 0;
    if (!strcmp(alg, "insertion"))
    {
        insertion(v, n, c, m);
        return 1;
    }
    if (!strcmp(alg, "merge"))
    {
        Jogo *tmp = n ? malloc(n * sizeof *tmp) : NULL;
        if (n && !tmp)
            return 0;
        merge_rec(v, tmp, 0, n, c, m);
        free(tmp);
        return 1;
    }
    if (!strcmp(alg, "heap"))
    {
        heap(v, n, c, m);
        return 1;
    }
    return 0;
}
