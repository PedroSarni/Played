#ifndef HASH_H
#define HASH_H

#include "jogo.h"

typedef struct HashNo {
    int id;
    int indice;
    struct HashNo *proximo;
} HashNo;

void hash_limpar(Catalogo *catalogo);
int hash_construir(Catalogo *catalogo);
int hash_construir_capacidade(Catalogo *catalogo, int capacidade);
int hash_inserir(Catalogo *catalogo, int id, int indice);
int hash_remover(Catalogo *catalogo, int id);
const Jogo *hash_buscar(Catalogo *catalogo, int id, int *comparacoes);
int hash_funcao(int id, int capacidade);

#endif
