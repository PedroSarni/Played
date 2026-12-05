#ifndef HASH_H
#define HASH_H

#include "jogo.h"

typedef struct HashNo {
    int id;
    size_t indice;
    struct HashNo *proximo;
} HashNo;

void hash_limpar(Catalogo *catalogo);
int hash_construir(Catalogo *catalogo);
int hash_construir_capacidade(Catalogo *catalogo, size_t capacidade);
int hash_inserir(Catalogo *catalogo, int id, size_t indice);
int hash_remover(Catalogo *catalogo, int id);
const Jogo *hash_buscar(Catalogo *catalogo, int id, size_t *comparacoes);
size_t hash_funcao(int id, size_t capacidade);

#endif
