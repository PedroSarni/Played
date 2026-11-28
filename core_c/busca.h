#ifndef PLAYED_BUSCA_H
#define PLAYED_BUSCA_H
#include "jogo.h"
const Jogo *busca_sequencial(const Catalogo *c, int id, size_t *cmp);
const Jogo *busca_binaria(Catalogo *c, int id, size_t *cmp);
const Jogo *busca_salto(Catalogo *c, int id, size_t *cmp);
#endif
