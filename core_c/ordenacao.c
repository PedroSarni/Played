#include "ordenacao.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

int criterio_parse(const char *texto, Criterio *criterio) {
    if (texto == NULL || criterio == NULL)
        return 0;

    if (strcmp(texto, "nota_geral") == 0 || strcmp(texto, "geral") == 0)
        *criterio = POR_NOTA_GERAL;
    else if (strcmp(texto, "minha_nota") == 0 || strcmp(texto, "pessoal") == 0)
        *criterio = POR_MINHA_NOTA;
    else if (strcmp(texto, "horas") == 0 || strcmp(texto, "horas_jogadas") == 0)
        *criterio = POR_HORAS;
    else if (strcmp(texto, "ano") == 0 || strcmp(texto, "ano_lancamento") == 0)
        *criterio = POR_ANO;
    else if (strcmp(texto, "nome") == 0)
        *criterio = POR_NOME;
    else
        return 0;
    return 1;
}

int jogo_comparar(const Jogo *a, const Jogo *b, Criterio criterio) {
    int resultado = 0;
    if (criterio == POR_NOTA_GERAL)
        resultado = (a->nota_geral < b->nota_geral) - (a->nota_geral > b->nota_geral);
    else if (criterio == POR_MINHA_NOTA)
        resultado = (a->minha_nota < b->minha_nota) - (a->minha_nota > b->minha_nota);
    else if (criterio == POR_HORAS)
        resultado = (a->horas_jogadas < b->horas_jogadas) - (a->horas_jogadas > b->horas_jogadas);
    else if (criterio == POR_ANO)
        resultado = (a->ano_lancamento < b->ano_lancamento) - (a->ano_lancamento > b->ano_lancamento);
    else if (criterio == POR_NOME) {
        resultado = strcasecmp(a->nome, b->nome);
        if (resultado < 0)
            resultado = -1;
        else if (resultado > 0)
            resultado = 1;
    }

    if (resultado != 0)
        return resultado;
    return (a->id > b->id) - (a->id < b->id);
}

static int vem_antes(const Jogo *a, const Jogo *b, Criterio criterio, MetricasOrdenacao *metricas) {
    metricas->comparacoes++;
    return jogo_comparar(a, b, criterio) < 0;
}

static void insertion_sort(Jogo *jogos, size_t tamanho, Criterio criterio, MetricasOrdenacao *metricas) {
    for (size_t i = 1; i < tamanho; i++) {
        Jogo atual = jogos[i];
        metricas->movimentacoes++;
        size_t posicao = i;
        while (posicao > 0 && vem_antes(&atual, &jogos[posicao - 1], criterio, metricas)) {
            jogos[posicao] = jogos[posicao - 1];
            metricas->movimentacoes++;
            posicao--;
        }
        jogos[posicao] = atual;
        metricas->movimentacoes++;
    }
}

static void merge_sort(Jogo *jogos, Jogo *temporario, size_t inicio, size_t fim, Criterio criterio, MetricasOrdenacao *metricas) {
    if (fim - inicio < 2)
        return;

    size_t meio = inicio + (fim - inicio) / 2;
    merge_sort(jogos, temporario, inicio, meio, criterio, metricas);
    merge_sort(jogos, temporario, meio, fim, criterio, metricas);

    size_t esquerda = inicio;
    size_t direita = meio;
    size_t destino = inicio;
    while (esquerda < meio && direita < fim) {
        if (vem_antes(&jogos[direita], &jogos[esquerda], criterio, metricas))
            temporario[destino++] = jogos[direita++];
        else
            temporario[destino++] = jogos[esquerda++];
        metricas->movimentacoes++;
    }
    while (esquerda < meio) {
        temporario[destino++] = jogos[esquerda++];
        metricas->movimentacoes++;
    }
    while (direita < fim) {
        temporario[destino++] = jogos[direita++];
        metricas->movimentacoes++;
    }
    for (size_t i = inicio; i < fim; i++) {
        jogos[i] = temporario[i];
        metricas->movimentacoes++;
    }
}

static void sift_down(Jogo *jogos, size_t raiz, size_t tamanho, Criterio criterio, MetricasOrdenacao *metricas) {
    while (2 * raiz + 1 < tamanho) {
        size_t filho = 2 * raiz + 1;
        if (filho + 1 < tamanho &&
            vem_antes(&jogos[filho], &jogos[filho + 1], criterio, metricas))
            filho++;
        if (!vem_antes(&jogos[raiz], &jogos[filho], criterio, metricas))
            return;

        Jogo temporario = jogos[raiz];
        jogos[raiz] = jogos[filho];
        jogos[filho] = temporario;
        metricas->movimentacoes += 3;
        raiz = filho;
    }
}

static void heap_sort(Jogo *jogos, size_t tamanho, Criterio criterio, MetricasOrdenacao *metricas) {
    for (size_t i = tamanho / 2; i > 0; i--)
        sift_down(jogos, i - 1, tamanho, criterio, metricas);

    for (size_t fim = tamanho; fim > 1; fim--) {
        Jogo temporario = jogos[0];
        jogos[0] = jogos[fim - 1];
        jogos[fim - 1] = temporario;
        metricas->movimentacoes += 3;
        sift_down(jogos, 0, fim - 1, criterio, metricas);
    }
}

int ordenar_jogos(Jogo *jogos, size_t tamanho, Criterio criterio, const char *algoritmo, MetricasOrdenacao *metricas) {
    if ((jogos == NULL && tamanho > 0) || algoritmo == NULL || metricas == NULL)
        return 0;

    metricas->comparacoes = 0;
    metricas->movimentacoes = 0;

    if (strcmp(algoritmo, "insertion") == 0) {
        insertion_sort(jogos, tamanho, criterio, metricas);
        return 1;
    }
    if (strcmp(algoritmo, "merge") == 0) {
        if (tamanho > SIZE_MAX / sizeof(Jogo))
            return 0;
        Jogo *temporario = tamanho == 0 ? NULL : malloc(tamanho * sizeof(Jogo));
        if (tamanho > 0 && temporario == NULL)
            return 0;
        merge_sort(jogos, temporario, 0, tamanho, criterio, metricas);
        free(temporario);
        return 1;
    }
    if (strcmp(algoritmo, "heap") == 0) {
        heap_sort(jogos, tamanho, criterio, metricas);
        return 1;
    }
    return 0;
}
