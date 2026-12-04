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
    if (!c || !cap || cap > SIZE_MAX / sizeof *c->baldes)
        return 0;
    HashNo **novos_baldes = calloc(cap, sizeof *novos_baldes);
    if (!novos_baldes)
        return 0;
    size_t colisoes = 0;
    for (size_t i = 0; i < c->tamanho; i++)
    {
        size_t h = hash_funcao(c->itens[i].id, cap);
        HashNo *n = malloc(sizeof *n);
        if (!n)
        {
            for (size_t b = 0; b < cap; b++)
            {
                HashNo *p = novos_baldes[b];
                while (p)
                {
                    HashNo *prox = p->proximo;
                    free(p);
                    p = prox;
                }
            }
            free(novos_baldes);
            return 0;
        }
        n->id = c->itens[i].id;
        n->indice = i;
        if (novos_baldes[h]) colisoes++;
        n->proximo = novos_baldes[h];
        novos_baldes[h] = n;
    }
    hash_limpar(c);
    c->baldes = novos_baldes;
    c->hash_capacidade = cap;
    c->hash_colisoes = colisoes;
    return 1;
}
int hash_construir(Catalogo *c)
{
    if (!c || c->tamanho > (SIZE_MAX - 1) / 2)
        return 0;
    return hash_construir_capacidade(c, c->tamanho ? c->tamanho * 2 + 1 : 17);
}
int hash_inserir(Catalogo *c, int id, size_t indice)
{
    if (!c || !c->baldes || !c->hash_capacidade || id < 0 || indice >= c->tamanho || c->itens[indice].id != id)
        return 0;
    size_t h = hash_funcao(id, c->hash_capacidade);
    for (HashNo *p = c->baldes[h]; p; p = p->proximo)
        if (p->id == id)
            return 0;
    HashNo *no = malloc(sizeof *no);
    if (!no)
        return 0;
    no->id = id;
    no->indice = indice;
    if (c->baldes[h]) c->hash_colisoes++;
    no->proximo = c->baldes[h];
    c->baldes[h] = no;
    return 1;
}
int hash_remover(Catalogo *c, int id)
{
    if (!c || !c->baldes || !c->hash_capacidade || id < 0)
        return 0;
    size_t h = hash_funcao(id, c->hash_capacidade);
    size_t tamanho_balde = 0;
    HashNo **elo = &c->baldes[h];
    while (*elo)
    {
        tamanho_balde++;
        if ((*elo)->id == id)
        {
            HashNo *removido = *elo;
            int havia_colisao = tamanho_balde > 1 || removido->proximo != NULL;
            *elo = removido->proximo;
            free(removido);
            if (havia_colisao && c->hash_colisoes) c->hash_colisoes--;
            return 1;
        }
        elo = &(*elo)->proximo;
    }
    return 0;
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
