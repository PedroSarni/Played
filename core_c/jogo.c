#include "jogo.h"
#include "busca.h"
#include "hash.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int jogo_validar(const Jogo *jogo) {
    if (jogo == NULL || jogo->id < 0 || jogo->nome[0] == '\0')
        return 0;
    if (memchr(jogo->nome, '\0', NOME_MAX) == NULL ||
        memchr(jogo->genero, '\0', TEXTO_MAX) == NULL ||
        memchr(jogo->plataforma, '\0', TEXTO_MAX) == NULL)
        return 0;
    if (strchr(jogo->nome, '\n') != NULL || strchr(jogo->nome, '\r') != NULL ||
        strchr(jogo->genero, '\n') != NULL || strchr(jogo->genero, '\r') != NULL ||
        strchr(jogo->plataforma, '\n') != NULL || strchr(jogo->plataforma, '\r') != NULL)
        return 0;
    if (jogo->ano_lancamento < 0 || jogo->ano_lancamento > 2100 ||
        !isfinite(jogo->nota_geral) || jogo->nota_geral < 0 || jogo->nota_geral > 5 ||
        !isfinite(jogo->horas_jogadas) || jogo->horas_jogadas < 0)
        return 0;
    if (jogo->status < NAO_INICIADO || jogo->status > FINALIZADO ||
        (jogo->avaliado != 0 && jogo->avaliado != 1))
        return 0;
    if (jogo->avaliado && (!isfinite(jogo->minha_nota) ||
        jogo->minha_nota < 0 || jogo->minha_nota > 5))
        return 0;
    if (!jogo->avaliado && jogo->minha_nota != 0)
        return 0;
    return 1;
}

int catalogo_inicializar(Catalogo *catalogo) {
    if (catalogo == NULL)
        return 0;
    memset(catalogo, 0, sizeof(*catalogo));
    if (!hash_construir(catalogo)) {
        memset(catalogo, 0, sizeof(*catalogo));
        return 0;
    }
    return 1;
}

void catalogo_liberar(Catalogo *catalogo) {
    if (catalogo == NULL)
        return;
    free(catalogo->itens);
    free(catalogo->por_id);
    hash_limpar(catalogo);
    memset(catalogo, 0, sizeof(*catalogo));
}

static int catalogo_reservar(Catalogo *catalogo) {
    if (catalogo->tamanho < catalogo->capacidade)
        return 1;
    if (catalogo->capacidade > SIZE_MAX / 2)
        return 0;

    size_t nova_capacidade = catalogo->capacidade == 0 ? 16 : catalogo->capacidade * 2;
    if (nova_capacidade > SIZE_MAX / sizeof(Jogo))
        return 0;
    Jogo *novos_itens = realloc(catalogo->itens, nova_capacidade * sizeof(Jogo));
    if (novos_itens == NULL)
        return 0;

    catalogo->itens = novos_itens;
    catalogo->capacidade = nova_capacidade;
    return 1;
}

static void ordenar_indices(Catalogo *catalogo, size_t *indices, size_t *temporario, size_t inicio, size_t fim) {
    if (fim - inicio < 2)
        return;

    size_t meio = inicio + (fim - inicio) / 2;
    ordenar_indices(catalogo, indices, temporario, inicio, meio);
    ordenar_indices(catalogo, indices, temporario, meio, fim);

    size_t esquerda = inicio;
    size_t direita = meio;
    size_t destino = inicio;
    while (esquerda < meio && direita < fim) {
        int id_esquerda = catalogo->itens[indices[esquerda]].id;
        int id_direita = catalogo->itens[indices[direita]].id;
        if (id_esquerda <= id_direita)
            temporario[destino++] = indices[esquerda++];
        else
            temporario[destino++] = indices[direita++];
    }
    while (esquerda < meio)
        temporario[destino++] = indices[esquerda++];
    while (direita < fim)
        temporario[destino++] = indices[direita++];
    for (size_t i = inicio; i < fim; i++)
        indices[i] = temporario[i];
}

int catalogo_reindexar(Catalogo *catalogo) {
    if (catalogo == NULL || catalogo->tamanho > SIZE_MAX / sizeof(size_t))
        return 0;
    if (catalogo->por_id != NULL && catalogo->indice_tamanho == catalogo->tamanho)
        return 1;

    size_t *indices = catalogo->tamanho == 0 ? NULL :
        malloc(catalogo->tamanho * sizeof(size_t));
    size_t *temporario = catalogo->tamanho == 0 ? NULL :
        malloc(catalogo->tamanho * sizeof(size_t));
    if (catalogo->tamanho > 0 && (indices == NULL || temporario == NULL)) {
        free(indices);
        free(temporario);
        return 0;
    }

    for (size_t i = 0; i < catalogo->tamanho; i++)
        indices[i] = i;
    ordenar_indices(catalogo, indices, temporario, 0, catalogo->tamanho);
    free(temporario);
    free(catalogo->por_id);
    catalogo->por_id = indices;
    catalogo->indice_tamanho = catalogo->tamanho;
    return 1;
}

int catalogo_inserir(Catalogo *catalogo, const Jogo *jogo) {
    if (catalogo == NULL || !jogo_validar(jogo) ||
        hash_buscar(catalogo, jogo->id, NULL) != NULL)
        return 0;
    if (!catalogo_reservar(catalogo))
        return 0;

    size_t indice = catalogo->tamanho;
    catalogo->itens[indice] = *jogo;
    catalogo->tamanho++;
    if (!hash_inserir(catalogo, jogo->id, indice)) {
        catalogo->tamanho--;
        return 0;
    }

    free(catalogo->por_id);
    catalogo->por_id = NULL;
    catalogo->indice_tamanho = 0;
    return 1;
}

int catalogo_atualizar(Catalogo *catalogo, int id, const Jogo *jogo) {
    if (catalogo == NULL || id < 0 || jogo == NULL || jogo->id != id ||
        !jogo_validar(jogo))
        return 0;

    for (size_t i = 0; i < catalogo->tamanho; i++) {
        if (catalogo->itens[i].id == id) {
            catalogo->itens[i] = *jogo;
            return 1;
        }
    }
    return 0;
}

int catalogo_remover(Catalogo *catalogo, int id) {
    if (catalogo == NULL || id < 0)
        return 0;

    size_t indice = 0;
    while (indice < catalogo->tamanho && catalogo->itens[indice].id != id)
        indice++;
    if (indice == catalogo->tamanho || !hash_remover(catalogo, id))
        return 0;

    for (size_t balde = 0; balde < catalogo->hash_capacidade; balde++) {
        for (HashNo *no = catalogo->baldes[balde]; no != NULL; no = no->proximo) {
            if (no->indice > indice)
                no->indice--;
        }
    }

    for (size_t i = indice; i + 1 < catalogo->tamanho; i++)
        catalogo->itens[i] = catalogo->itens[i + 1];
    catalogo->tamanho--;
    free(catalogo->por_id);
    catalogo->por_id = NULL;
    catalogo->indice_tamanho = 0;
    return 1;
}

const Jogo *catalogo_buscar(Catalogo *catalogo, int id, const char *metodo, size_t *comparacoes) {
    if (id < 0) {
        if (comparacoes != NULL)
            *comparacoes = 0;
        return NULL;
    }
    if (metodo == NULL || strcmp(metodo, "sequencial") == 0)
        return busca_sequencial(catalogo, id, comparacoes);
    if (strcmp(metodo, "binaria") == 0)
        return busca_binaria(catalogo, id, comparacoes);
    if (strcmp(metodo, "salto") == 0)
        return busca_salto(catalogo, id, comparacoes);
    if (strcmp(metodo, "hash") == 0)
        return hash_buscar(catalogo, id, comparacoes);
    if (comparacoes != NULL)
        *comparacoes = 0;
    return NULL;
}

static int separar_csv(char *linha, char campos[10][512]) {
    char *p = linha;
    for (int campo = 0; campo < 10; campo++) {
        size_t tamanho = 0;
        int fechado = 0;
        if (*p == '"') {
            p++;
            while (*p != '\0') {
                if (*p == '"' && p[1] == '"') {
                    if (tamanho >= 511)
                        return 0;
                    campos[campo][tamanho++] = '"';
                    p += 2;
                } else if (*p == '"') {
                    p++;
                    fechado = 1;
                    break;
                } else {
                    if (tamanho >= 511)
                        return 0;
                    campos[campo][tamanho++] = *p++;
                }
            }
            if (!fechado || (*p != ',' && *p != '\0'))
                return 0;
        } else {
            while (*p != ',' && *p != '\0') {
                if (*p == '"' || tamanho >= 511)
                    return 0;
                campos[campo][tamanho++] = *p++;
            }
        }
        campos[campo][tamanho] = '\0';
        if (campo < 9) {
            if (*p != ',')
                return 0;
            p++;
        } else if (*p != '\0') {
            return 0;
        }
    }
    return 1;
}

static int ler_inteiro(const char *texto, int *valor) {
    char *fim;
    errno = 0;
    long numero = strtol(texto, &fim, 10);
    if (errno != 0 || fim == texto || *fim != '\0' || numero < 0 || numero > 2147483647L)
        return 0;
    *valor = (int)numero;
    return 1;
}

static int ler_real(const char *texto, float *valor, int permite_vazio) {
    if (permite_vazio && texto[0] == '\0') {
        *valor = 0;
        return 1;
    }
    char *fim;
    errno = 0;
    float numero = strtof(texto, &fim);
    if (errno != 0 || fim == texto || *fim != '\0' || !isfinite(numero))
        return 0;
    *valor = numero;
    return 1;
}

int catalogo_carregar(Catalogo *catalogo, const char *caminho) {
    if (catalogo == NULL || caminho == NULL)
        return 0;
    Catalogo novo;
    if (!catalogo_inicializar(&novo))
        return 0;

    FILE *arquivo = fopen(caminho, "r");
    if (arquivo == NULL) {
        catalogo_liberar(&novo);
        return 0;
    }

    const char *cabecalho = "id,nome,genero,plataforma,ano_lancamento,nota_geral,minha_nota,horas_jogadas,status,avaliado";
    char linha[8192];
    int numero_linha = 0;
    int correto = 1;

    while (fgets(linha, sizeof(linha), arquivo) != NULL) {
        numero_linha++;
        size_t tamanho_linha = strlen(linha);
        if (tamanho_linha == sizeof(linha) - 1 && linha[tamanho_linha - 1] != '\n') {
            correto = 0;
            break;
        }
        while (tamanho_linha > 0 &&
               (linha[tamanho_linha - 1] == '\n' || linha[tamanho_linha - 1] == '\r'))
            linha[--tamanho_linha] = '\0';

        if (numero_linha == 1) {
            if (strcmp(linha, cabecalho) != 0)
                correto = 0;
            if (!correto)
                break;
            continue;
        }
        if (linha[0] == '\0')
            continue;

        char campos[10][512];
        if (!separar_csv(linha, campos)) {
            correto = 0;
            break;
        }
        Jogo jogo = {0};
        int status;
        if (!ler_inteiro(campos[0], &jogo.id) ||
            strlen(campos[1]) >= sizeof(jogo.nome) ||
            strlen(campos[2]) >= sizeof(jogo.genero) ||
            strlen(campos[3]) >= sizeof(jogo.plataforma) ||
            !ler_inteiro(campos[4], &jogo.ano_lancamento) ||
            !ler_real(campos[5], &jogo.nota_geral, 0) ||
            !ler_real(campos[6], &jogo.minha_nota, 1) ||
            !ler_real(campos[7], &jogo.horas_jogadas, 0) ||
            !ler_inteiro(campos[8], &status) ||
            !ler_inteiro(campos[9], &jogo.avaliado)) {
            correto = 0;
            break;
        }
        strcpy(jogo.nome, campos[1]);
        strcpy(jogo.genero, campos[2]);
        strcpy(jogo.plataforma, campos[3]);
        jogo.status = (StatusJogo)status;
        if (!jogo_validar(&jogo) || !catalogo_inserir(&novo, &jogo)) {
            correto = 0;
            break;
        }
    }

    if (ferror(arquivo) || numero_linha == 0)
        correto = 0;
    if (fclose(arquivo) != 0)
        correto = 0;
    if (correto && !hash_construir(&novo))
        correto = 0;
    if (!correto) {
        catalogo_liberar(&novo);
        return 0;
    }

    catalogo_liberar(catalogo);
    *catalogo = novo;
    return 1;
}

static void escrever_texto_csv(FILE *arquivo, const char *texto) {
    fputc('"', arquivo);
    while (*texto != '\0') {
        if (*texto == '"')
            fputc('"', arquivo);
        fputc(*texto++, arquivo);
    }
    fputc('"', arquivo);
}

int catalogo_salvar(const Catalogo *catalogo, const char *caminho) {
    if (catalogo == NULL || caminho == NULL || caminho[0] == '\0')
        return 0;
    FILE *arquivo = fopen(caminho, "w");
    if (arquivo == NULL)
        return 0;

    int correto = fputs("id,nome,genero,plataforma,ano_lancamento,nota_geral,minha_nota,horas_jogadas,status,avaliado\n", arquivo) >= 0;
    for (size_t i = 0; i < catalogo->tamanho && correto; i++) {
        const Jogo *jogo = &catalogo->itens[i];
        if (!jogo_validar(jogo)) {
            correto = 0;
            break;
        }
        if (fprintf(arquivo, "%d,", jogo->id) < 0)
            correto = 0;
        escrever_texto_csv(arquivo, jogo->nome);
        fputc(',', arquivo);
        escrever_texto_csv(arquivo, jogo->genero);
        fputc(',', arquivo);
        escrever_texto_csv(arquivo, jogo->plataforma);
        if (fprintf(arquivo, ",%d,%.9g,", jogo->ano_lancamento, jogo->nota_geral) < 0)
            correto = 0;
        if (jogo->avaliado && fprintf(arquivo, "%.9g", jogo->minha_nota) < 0)
            correto = 0;
        if (fprintf(arquivo, ",%.9g,%d,%d\n", jogo->horas_jogadas,
                    jogo->status, jogo->avaliado) < 0)
            correto = 0;
    }
    if (ferror(arquivo))
        correto = 0;
    if (fclose(arquivo) != 0)
        correto = 0;
    return correto;
}

static void escrever_json_texto(const char *texto) {
    putchar('"');
    while (*texto != '\0') {
        unsigned char caractere = (unsigned char)*texto++;
        if (caractere == '"' || caractere == '\\') {
            putchar('\\');
            putchar(caractere);
        } else if (caractere < 32) {
            printf("\\u%04x", caractere);
        } else {
            putchar(caractere);
        }
    }
    putchar('"');
}

void jogo_imprimir_json(const Jogo *jogo) {
    if (jogo == NULL) {
        printf("null");
        return;
    }
    printf("{\"id\":%d,\"nome\":", jogo->id);
    escrever_json_texto(jogo->nome);
    printf(",\"genero\":");
    escrever_json_texto(jogo->genero);
    printf(",\"plataforma\":");
    escrever_json_texto(jogo->plataforma);
    printf(",\"ano_lancamento\":%d,\"nota_geral\":%.2f,\"minha_nota\":",
           jogo->ano_lancamento, jogo->nota_geral);
    if (jogo->avaliado)
        printf("%.2f", jogo->minha_nota);
    else
        printf("null");
    printf(",\"horas_jogadas\":%.2f,\"status\":%d,\"avaliado\":%s}",
           jogo->horas_jogadas, jogo->status, jogo->avaliado ? "true" : "false");
}
