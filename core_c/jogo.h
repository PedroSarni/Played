#ifndef PLAYED_JOGO_H
#define PLAYED_JOGO_H

#include <stddef.h>

#define NOME_MAX 256
#define TEXTO_MAX 64

typedef enum { NAO_INICIADO = 0, JOGANDO = 1, FINALIZADO = 2 } StatusJogo;
typedef struct {
    int id;
    char nome[NOME_MAX];
    char genero[TEXTO_MAX];
    char plataforma[TEXTO_MAX];
    int ano_lancamento;
    float nota_geral;
    float minha_nota;
    float horas_jogadas;
    StatusJogo status;
    int avaliado;
} Jogo;

typedef struct {
    Jogo *itens;
    size_t tamanho, capacidade;
    size_t *por_id;
    size_t indice_tamanho;
    struct HashNo **baldes;
    size_t hash_capacidade;
    size_t hash_colisoes;
} Catalogo;

int jogo_validar(const Jogo *j, char *erro, size_t erro_tam);
int catalogo_inicializar(Catalogo *c);
void catalogo_liberar(Catalogo *c);
int catalogo_carregar(Catalogo *c, const char *caminho, char *erro, size_t erro_tam);
int catalogo_salvar(const Catalogo *c, const char *caminho, char *erro, size_t erro_tam);
int catalogo_inserir(Catalogo *c, const Jogo *j, char *erro, size_t erro_tam);
int catalogo_atualizar(Catalogo *c, int id, const Jogo *j, char *erro, size_t erro_tam);
int catalogo_remover(Catalogo *c, int id, char *erro, size_t erro_tam);
const Jogo *catalogo_buscar(Catalogo *c, int id, const char *metodo, size_t *comparacoes);
int catalogo_reindexar(Catalogo *c);
void jogo_imprimir_json(const Jogo *j);

#endif
