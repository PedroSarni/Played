#include "hash.h"
#include <stdint.h>
#include <stdlib.h>

size_t hash_funcao(int id, size_t capacidade) {
    if (capacidade == 0 || id < 0)
        return 0;
    return (size_t)((uint64_t)(unsigned)id * UINT64_C(2654435761) % capacidade);
}

static void liberar_nos(HashNo **baldes, size_t capacidade) {
    for (size_t i = 0; i < capacidade; i++) {
        HashNo *no = baldes[i];
        while (no != NULL) {
            HashNo *proximo = no->proximo;
            free(no);
            no = proximo;
        }
    }
}

void hash_limpar(Catalogo *catalogo) {
    if (catalogo == NULL)
        return;

    liberar_nos(catalogo->baldes, catalogo->hash_capacidade);
    free(catalogo->baldes);
    catalogo->baldes = NULL;
    catalogo->hash_capacidade = 0;
    catalogo->hash_colisoes = 0;
}

int hash_construir_capacidade(Catalogo *catalogo, size_t capacidade) {
    if (catalogo == NULL || capacidade == 0 ||
        capacidade > SIZE_MAX / sizeof(HashNo *))
        return 0;

    HashNo **novos_baldes = calloc(capacidade, sizeof(HashNo *));
    if (novos_baldes == NULL)
        return 0;

    size_t colisoes = 0;
    for (size_t i = 0; i < catalogo->tamanho; i++) {
        size_t posicao = hash_funcao(catalogo->itens[i].id, capacidade);
        HashNo *novo = malloc(sizeof(HashNo));
        if (novo == NULL) {
            liberar_nos(novos_baldes, capacidade);
            free(novos_baldes);
            return 0;
        }

        novo->id = catalogo->itens[i].id;
        novo->indice = i;
        novo->proximo = novos_baldes[posicao];
        if (novo->proximo != NULL)
            colisoes++;
        novos_baldes[posicao] = novo;
    }

    hash_limpar(catalogo);
    catalogo->baldes = novos_baldes;
    catalogo->hash_capacidade = capacidade;
    catalogo->hash_colisoes = colisoes;
    return 1;
}

int hash_construir(Catalogo *catalogo) {
    if (catalogo == NULL || catalogo->tamanho > (SIZE_MAX - 1) / 2)
        return 0;

    size_t capacidade = catalogo->tamanho * 2 + 1;
    if (catalogo->tamanho == 0)
        capacidade = 17;
    return hash_construir_capacidade(catalogo, capacidade);
}

int hash_inserir(Catalogo *catalogo, int id, size_t indice) {
    if (catalogo == NULL || id < 0 || catalogo->baldes == NULL || catalogo->hash_capacidade == 0 || indice >= catalogo->tamanho || catalogo->itens[indice].id != id)
        return 0;

    size_t posicao = hash_funcao(id, catalogo->hash_capacidade);
    for (HashNo *no = catalogo->baldes[posicao]; no != NULL; no = no->proximo) {
        if (no->id == id)
            return 0;
    }

    HashNo *novo = malloc(sizeof(HashNo));
    if (novo == NULL)
        return 0;

    novo->id = id;
    novo->indice = indice;
    novo->proximo = catalogo->baldes[posicao];
    if (novo->proximo != NULL)
        catalogo->hash_colisoes++;
    catalogo->baldes[posicao] = novo;
    return 1;
}

int hash_remover(Catalogo *catalogo, int id) {
    if (catalogo == NULL || id < 0 || catalogo->baldes == NULL || catalogo->hash_capacidade == 0)
        return 0;

    size_t posicao = hash_funcao(id, catalogo->hash_capacidade);
    HashNo **elo = &catalogo->baldes[posicao];
    while (*elo != NULL) {
        if ((*elo)->id == id) {
            HashNo *removido = *elo;
            *elo = removido->proximo;
            if (removido->proximo != NULL || elo != &catalogo->baldes[posicao])
                catalogo->hash_colisoes--;
            free(removido);
            return 1;
        }
        elo = &(*elo)->proximo;
    }
    return 0;
}

const Jogo *hash_buscar(Catalogo *catalogo, int id, size_t *comparacoes) {
    if (comparacoes != NULL)
        *comparacoes = 0;
    if (catalogo == NULL || id < 0 || catalogo->baldes == NULL || catalogo->hash_capacidade == 0)
        return NULL;

    size_t posicao = hash_funcao(id, catalogo->hash_capacidade);
    for (HashNo *no = catalogo->baldes[posicao]; no != NULL; no = no->proximo) {
        if (comparacoes != NULL)
            (*comparacoes)++;
        if (no->id == id && no->indice < catalogo->tamanho)
            return &catalogo->itens[no->indice];
    }
    return NULL;
}
