#include "hash.h"
#include <stdlib.h>

int hash_funcao(int id, int capacidade) {
    return id % capacidade;
}

static void liberar_nos(HashNo **baldes, int capacidade) {
    for (int i = 0; i < capacidade; i++) {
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

int hash_construir_capacidade(Catalogo *catalogo, int capacidade) {
    if (catalogo == NULL || capacidade <= 0)
        return 0;

    HashNo **novos_baldes = calloc(capacidade, sizeof(HashNo *));
    if (novos_baldes == NULL)
        return 0;

    int colisoes = 0;
    for (int i = 0; i < catalogo->tamanho; i++) {
        int posicao = hash_funcao(catalogo->itens[i].id, capacidade);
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
    if (catalogo == NULL)
        return 0;

    return hash_construir_capacidade(catalogo,
        catalogo->tamanho * 2 + 1);
}

int hash_inserir(Catalogo *catalogo, int id, int indice) {
    if (catalogo == NULL || catalogo->baldes == NULL || indice < 0 || indice >= catalogo->tamanho)
        return 0;

    int posicao = hash_funcao(id, catalogo->hash_capacidade);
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

    int posicao = hash_funcao(id, catalogo->hash_capacidade);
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

const Jogo *hash_buscar(Catalogo *catalogo, int id, int *comparacoes) {
    if (comparacoes != NULL)
        *comparacoes = 0;
    if (catalogo == NULL || id < 0 || catalogo->baldes == NULL || catalogo->hash_capacidade == 0)
        return NULL;

    int posicao = hash_funcao(id, catalogo->hash_capacidade);
    for (HashNo *no = catalogo->baldes[posicao]; no != NULL; no = no->proximo) {
        if (comparacoes != NULL)
            (*comparacoes)++;
        if (no->id == id)
            return &catalogo->itens[no->indice];
    }
    return NULL;
}
