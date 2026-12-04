#ifndef PLAYED_ORDENACAO_H
#define PLAYED_ORDENACAO_H
#include "jogo.h"
typedef enum
{
    POR_NOTA_GERAL,
    POR_MINHA_NOTA,
    POR_HORAS,
    POR_ANO,
    POR_NOME
} Criterio;
typedef struct
{
    unsigned long long comparacoes, movimentacoes;
} MetricasOrdenacao;
int criterio_parse(const char *s, Criterio *c);
int jogo_comparar(const Jogo *a, const Jogo *b, Criterio c);
int ordenar_jogos(Jogo *v, size_t n, Criterio c, const char *algoritmo, MetricasOrdenacao *m);
#endif
