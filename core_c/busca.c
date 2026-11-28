#include "busca.h"
#include <math.h>

const Jogo *busca_sequencial(const Catalogo *c, int id, size_t *cmp)
{
    if (cmp)
        *cmp = 0;
    if (!c)
        return NULL;
    for (size_t i = 0; i < c->tamanho; i++)
    {
        if (cmp)
            (*cmp)++;
        if (c->itens[i].id == id)
            return &c->itens[i];
    }
    return NULL;
}
const Jogo *busca_binaria(Catalogo *c, int id, size_t *cmp)
{
    if (cmp)
        *cmp = 0;
    if (!c || !catalogo_reindexar(c))
        return NULL;
    size_t lo = 0, hi = c->indice_tamanho;
    while (lo < hi)
    {
        size_t m = lo + (hi - lo) / 2;
        int v = c->itens[c->por_id[m]].id;
        if (cmp)
            (*cmp)++;
        if (v == id)
            return &c->itens[c->por_id[m]];
        if (v < id)
            lo = m + 1;
        else
            hi = m;
    }
    return NULL;
}
const Jogo *busca_salto(Catalogo *c, int id, size_t *cmp)
{
    if (cmp)
        *cmp = 0;
    if (!c || !catalogo_reindexar(c) || !c->indice_tamanho)
        return NULL;
    size_t n = c->indice_tamanho, step = (size_t)sqrt((double)n), lo = 0, hi = step;
    if (!step)
        step = 1;
    while (lo < n)
    {
        size_t fim = hi < n ? hi : n;
        size_t ix = c->por_id[fim - 1];
        if (cmp)
            (*cmp)++;
        if (c->itens[ix].id >= id)
        {
            for (size_t k = lo; k < fim; k++)
            {
                ix = c->por_id[k];
                if (cmp)
                    (*cmp)++;
                if (c->itens[ix].id == id)
                    return &c->itens[ix];
                if (c->itens[ix].id > id)
                    return NULL;
            }
            return NULL;
        }
        lo = hi;
        hi += step;
    }
    return NULL;
}
