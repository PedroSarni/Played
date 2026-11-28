#include "hash.h"
#include <stdint.h>
#include <stdlib.h>

size_t hash_funcao(int id, size_t capacidade) { return capacidade ? ((uint64_t)(unsigned)id * UINT64_C(2654435761)) % capacidade : 0; }
void hash_limpar(Catalogo *c)
{
    if (!c)
        return;
    if (c->baldes) for (size_t i = 0; i < c->hash_capacidade; i++)
    {
        HashNo *p = c->baldes[i];
        while (p)
        {
            HashNo *n = p->proximo;
            free(p);
            p = n;
        }
    }
    free(c->baldes);
    c->baldes = NULL;
    c->hash_capacidade = 0;
    c->hash_colisoes = 0;
}
int hash_construir_capacidade(Catalogo *c, size_t cap)
{
    hash_limpar(c);
    if (!cap) return 0;
    c->baldes = calloc(cap, sizeof *c->baldes);
    if (!c->baldes)
        return 0;
    c->hash_capacidade = cap;
    for (size_t i = 0; i < c->tamanho; i++)
    {
        size_t h = hash_funcao(c->itens[i].id, cap);
        HashNo *n = malloc(sizeof *n);
        if (!n)
        {
            hash_limpar(c);
            return 0;
        }
        n->id = c->itens[i].id;
        n->indice = i;
        if (c->baldes[h]) c->hash_colisoes++;
        n->proximo = c->baldes[h];
        c->baldes[h] = n;
    }
    return 1;
}
int hash_construir(Catalogo *c)
{
    return hash_construir_capacidade(c, c->tamanho ? c->tamanho * 2 + 1 : 17);
}
const Jogo *hash_buscar(Catalogo *c, int id, size_t *cmp)
{
    if (cmp)
        *cmp = 0;
    if (!c || !c->baldes)
        return NULL;
    for (HashNo *p = c->baldes[hash_funcao(id, c->hash_capacidade)]; p; p = p->proximo)
    {
        if (cmp)
            (*cmp)++;
        if (p->id == id)
            return &c->itens[p->indice];
    }
    return NULL;
}
