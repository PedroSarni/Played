#include "jogo.h"
#include "busca.h"
#include "hash.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *pular_espacos(const char *texto) {
    while (isspace((unsigned char)*texto))
        texto++;
    return texto;
}

int jogo_converter_int(const char *texto, int *valor) {
    if (texto == NULL || valor == NULL)
        return 0;
    texto = pular_espacos(texto);
    if (*texto == '\0')
        return 0;

    errno = 0;
    char *fim;
    long convertido = strtol(texto, &fim, 10);
    if (fim == texto || errno == ERANGE || convertido < INT_MIN || convertido > INT_MAX)
        return 0;
    fim = (char *)pular_espacos(fim);
    if (*fim != '\0')
        return 0;
    *valor = (int)convertido;
    return 1;
}

int jogo_converter_float(const char *texto, float *valor) {
    if (texto == NULL || valor == NULL)
        return 0;
    texto = pular_espacos(texto);
    if (*texto == '\0')
        return 0;

    errno = 0;
    char *fim;
    float convertido = strtof(texto, &fim);
    if (fim == texto || errno == ERANGE || !isfinite(convertido))
        return 0;
    fim = (char *)pular_espacos(fim);
    if (*fim != '\0')
        return 0;
    *valor = convertido;
    return 1;
}

int jogo_validar(const Jogo *jogo) {
    if (jogo == NULL || jogo->id < 0 || jogo->nome[0] == '\0')
        return 0;
    if (memchr(jogo->nome, '\0', sizeof(jogo->nome)) == NULL ||
        memchr(jogo->genero, '\0', sizeof(jogo->genero)) == NULL ||
        memchr(jogo->plataforma, '\0', sizeof(jogo->plataforma)) == NULL)
        return 0;
    if (jogo->ano_lancamento < 0 || jogo->ano_lancamento > 2100 ||
        !isfinite(jogo->nota_geral) || !isfinite(jogo->minha_nota) ||
        !isfinite(jogo->horas_jogadas) || jogo->nota_geral < 0 ||
        jogo->nota_geral > 5 || jogo->horas_jogadas < 0)
        return 0;
    if (jogo->status < NAO_INICIADO || jogo->status > FINALIZADO ||
        (jogo->avaliado != 0 && jogo->avaliado != 1))
        return 0;
    if (jogo->avaliado && (jogo->minha_nota < 0 || jogo->minha_nota > 5))
        return 0;
    if (!jogo->avaliado && jogo->minha_nota != 0)
        return 0;
    return 1;
}

int catalogo_inicializar(Catalogo *catalogo) {
    if (catalogo == NULL)
        return 0;
    catalogo->itens = NULL;
    catalogo->tamanho = 0;
    catalogo->capacidade = 0;
    catalogo->por_id = NULL;
    catalogo->indice_tamanho = 0;
    catalogo->baldes = NULL;
    catalogo->hash_capacidade = 0;
    catalogo->hash_colisoes = 0;
    if (!hash_construir(catalogo)) {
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
    catalogo->itens = NULL;
    catalogo->tamanho = 0;
    catalogo->capacidade = 0;
    catalogo->por_id = NULL;
    catalogo->indice_tamanho = 0;
    catalogo->baldes = NULL;
    catalogo->hash_capacidade = 0;
    catalogo->hash_colisoes = 0;
}

static int catalogo_reservar(Catalogo *catalogo) {
    if (catalogo->tamanho < catalogo->capacidade)
        return 1;
    int nova_capacidade;
    if (catalogo->capacidade == 0)
        nova_capacidade = 16;
    else
        nova_capacidade = catalogo->capacidade * 2;
    Jogo *novos_itens = realloc(catalogo->itens, nova_capacidade * sizeof(Jogo));
    if (novos_itens == NULL)
        return 0;

    catalogo->itens = novos_itens;
    catalogo->capacidade = nova_capacidade;
    return 1;
}

static void ordenar_indices(Catalogo *catalogo, int *indices, int *temporario, int inicio, int fim) {
    if (fim - inicio < 2)
        return;

    int meio = inicio + (fim - inicio) / 2;
    ordenar_indices(catalogo, indices, temporario, inicio, meio);
    ordenar_indices(catalogo, indices, temporario, meio, fim);

    int esquerda = inicio;
    int direita = meio;
    int destino = inicio;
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
    for (int i = inicio; i < fim; i++)
        indices[i] = temporario[i];
}

int catalogo_reindexar(Catalogo *catalogo) {
    if (catalogo == NULL)
        return 0;
    if (catalogo->por_id != NULL && catalogo->indice_tamanho == catalogo->tamanho)
        return 1;

    int *indices = NULL;
    int *temporario = NULL;
    if (catalogo->tamanho > 0) {
        indices = malloc(catalogo->tamanho * sizeof(int));
        temporario = malloc(catalogo->tamanho * sizeof(int));
    }
    if (catalogo->tamanho > 0 && (indices == NULL || temporario == NULL)) {
        free(indices);
        free(temporario);
        return 0;
    }

    for (int i = 0; i < catalogo->tamanho; i++)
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

    int indice = catalogo->tamanho;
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

    for (int i = 0; i < catalogo->tamanho; i++) {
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

    int indice = 0;
    while (indice < catalogo->tamanho && catalogo->itens[indice].id != id)
        indice++;
    if (indice == catalogo->tamanho || !hash_remover(catalogo, id))
        return 0;

    for (int balde = 0; balde < catalogo->hash_capacidade; balde++) {
        for (HashNo *no = catalogo->baldes[balde]; no != NULL; no = no->proximo) {
            if (no->indice > indice)
                no->indice--;
        }
    }

    for (int i = indice; i + 1 < catalogo->tamanho; i++)
        catalogo->itens[i] = catalogo->itens[i + 1];
    catalogo->tamanho--;
    free(catalogo->por_id);
    catalogo->por_id = NULL;
    catalogo->indice_tamanho = 0;
    return 1;
}

const Jogo *catalogo_buscar(Catalogo *catalogo, int id, const char *metodo, int *comparacoes) {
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
        int tamanho = 0;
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
        int tamanho_linha = strlen(linha);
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
        if (!jogo_converter_int(campos[0], &jogo.id) ||
            !jogo_converter_int(campos[4], &jogo.ano_lancamento) ||
            !jogo_converter_float(campos[5], &jogo.nota_geral) ||
            !jogo_converter_float(campos[7], &jogo.horas_jogadas) ||
            !jogo_converter_int(campos[8], &status) ||
            !jogo_converter_int(campos[9], &jogo.avaliado) ||
            (campos[6][0] != '\0' && !jogo_converter_float(campos[6], &jogo.minha_nota)) ||
            (campos[6][0] == '\0' && jogo.avaliado != 0)) {
            fprintf(stderr, "CSV invalido na linha %d: campo numerico invalido\n", numero_linha);
            correto = 0;
            break;
        }
        jogo.status = (StatusJogo)status;
        if (strlen(campos[1]) >= sizeof(jogo.nome) ||
            strlen(campos[2]) >= sizeof(jogo.genero) ||
            strlen(campos[3]) >= sizeof(jogo.plataforma)) {
            correto = 0;
            break;
        }
        strcpy(jogo.nome, campos[1]);
        strcpy(jogo.genero, campos[2]);
        strcpy(jogo.plataforma, campos[3]);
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
    for (int i = 0; i < catalogo->tamanho && correto; i++) {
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
    printf(",\"horas_jogadas\":%.2f,\"status\":%d,\"avaliado\":",
           jogo->horas_jogadas, jogo->status);
    if (jogo->avaliado)
        printf("true}");
    else
        printf("false}");
}
