#include "busca.h"
#include <math.h>

const Jogo *busca_sequencial(const Catalogo *catalogo, int id, size_t *comparacoes){
    if (comparacoes != NULL)
        *comparacoes = 0;
    if (catalogo == NULL || id < 0)
        return NULL;

    for (size_t i = 0; i < catalogo->tamanho; i++) {
        if (comparacoes != NULL)
            (*comparacoes)++;
        if (catalogo->itens[i].id == id)
            return &catalogo->itens[i];
    }
    return NULL;
}

const Jogo *busca_binaria(Catalogo *catalogo, int id, size_t *comparacoes) {
    if (comparacoes != NULL)
        *comparacoes = 0;
    if (catalogo == NULL || id < 0 || !catalogo_reindexar(catalogo))
        return NULL;

    size_t inicio = 0;
    size_t fim = catalogo->indice_tamanho;
    while (inicio < fim) {
        size_t meio = inicio + (fim - inicio) / 2;
        const Jogo *jogo = &catalogo->itens[catalogo->por_id[meio]];
        if (comparacoes != NULL)
            (*comparacoes)++;

        if (jogo->id == id)
            return jogo;
        if (jogo->id < id)
            inicio = meio + 1;
        else
            fim = meio;
    }
    return NULL;
}

const Jogo *busca_salto(Catalogo *catalogo, int id, size_t *comparacoes) {
    if (comparacoes != NULL)
        *comparacoes = 0;
    if (catalogo == NULL || id < 0 || !catalogo_reindexar(catalogo) ||
        catalogo->indice_tamanho == 0)
        return NULL;

    size_t tamanho = catalogo->indice_tamanho;
    size_t passo = (size_t)sqrt((double)tamanho);
    if (passo == 0)
        passo = 1;

    size_t inicio = 0;
    while (inicio < tamanho) {
        size_t fim = inicio + passo;
        if (fim > tamanho)
            fim = tamanho;

        size_t indice = catalogo->por_id[fim - 1];
        if (comparacoes != NULL)
            (*comparacoes)++;
        if (catalogo->itens[indice].id >= id) {
            for (size_t i = inicio; i < fim; i++) {
                indice = catalogo->por_id[i];
                if (comparacoes != NULL)
                    (*comparacoes)++;
                if (catalogo->itens[indice].id == id)
                    return &catalogo->itens[indice];
                if (catalogo->itens[indice].id > id)
                    return NULL;
            }
            return NULL;
        }
        inicio = fim;
    }
    return NULL;
}
