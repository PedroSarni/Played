#ifndef JOGO_H
#define JOGO_H

#define NOME_MAX 256
#define TEXTO_MAX 64

typedef enum {
    NAO_INICIADO = 0,
    JOGANDO = 1,
    FINALIZADO = 2
} StatusJogo;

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

struct HashNo;

typedef struct {
    Jogo *itens;
    int tamanho;
    int capacidade;
    int *por_id;
    int indice_tamanho;
    struct HashNo **baldes;
    int hash_capacidade;
    int hash_colisoes;
} Catalogo;

int jogo_validar(const Jogo *jogo);
int jogo_converter_int(const char *texto, int *valor);
int jogo_converter_float(const char *texto, float *valor);
int catalogo_inicializar(Catalogo *catalogo);
void catalogo_liberar(Catalogo *catalogo);
int catalogo_carregar(Catalogo *catalogo, const char *caminho);
int catalogo_salvar(const Catalogo *catalogo, const char *caminho);
int catalogo_inserir(Catalogo *catalogo, const Jogo *jogo);
int catalogo_atualizar(Catalogo *catalogo, int id, const Jogo *jogo);
int catalogo_remover(Catalogo *catalogo, int id);
const Jogo *catalogo_buscar(Catalogo *catalogo, int id, const char *metodo, int *comparacoes);
int catalogo_reindexar(Catalogo *catalogo);
void jogo_imprimir_json(const Jogo *jogo);

#endif
