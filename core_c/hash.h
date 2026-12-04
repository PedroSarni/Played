#ifndef PLAYED_HASH_H
#define PLAYED_HASH_H
#include "jogo.h"
typedef struct HashNo { int id; size_t indice; struct HashNo *proximo; } HashNo;
void hash_limpar(Catalogo *c);
int hash_construir(Catalogo *c);
int hash_construir_capacidade(Catalogo *c, size_t capacidade);
int hash_inserir(Catalogo *c, int id, size_t indice);
int hash_remover(Catalogo *c, int id);
const Jogo *hash_buscar(Catalogo *c, int id, size_t *comparacoes);
size_t hash_funcao(int id, size_t capacidade);
#endif
