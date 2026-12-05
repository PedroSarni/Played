#include "busca.h"
#include <stdio.h>
#include <math.h>

const Jogo *busca_sequencial(const Catalogo *catalogo, int id, int *comparacoes){
    if (comparacoes != NULL)
        *comparacoes = 0;
    if (catalogo == NULL || id < 0)
        return NULL;

    for (int i = 0; i < catalogo->tamanho; i++) {
        if (comparacoes != NULL)
            (*comparacoes)++;
        if (catalogo->itens[i].id == id)
            return &catalogo->itens[i];
    }
    return NULL;
}

const Jogo *busca_binaria(Catalogo *catalogo, int id, int *comparacoes) {
    if (comparacoes != NULL)
        *comparacoes = 0;
    if (catalogo == NULL || id < 0 || !catalogo_reindexar(catalogo))
        return NULL;

    int inicio = 0;
    int fim = catalogo->indice_tamanho;
    while (inicio < fim) {
        int meio = inicio + (fim - inicio) / 2;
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

const Jogo *busca_salto(Catalogo *catalogo, int id, int *comparacoes) {
    if (comparacoes != NULL)
        *comparacoes = 0;
    if (catalogo == NULL || id < 0 || !catalogo_reindexar(catalogo) ||
        catalogo->indice_tamanho == 0)
        return NULL;

    int tamanho = catalogo->indice_tamanho;
    int passo = (int)sqrt((double)tamanho);
    if (passo == 0)
        passo = 1;

    int inicio = 0;
    while (inicio < tamanho) {
        int fim = inicio + passo;
        if (fim > tamanho)
            fim = tamanho;

        int indice = catalogo->por_id[fim - 1];
        if (comparacoes != NULL)
            (*comparacoes)++;
        if (catalogo->itens[indice].id >= id) {
            for (int i = inicio; i < fim; i++) {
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
