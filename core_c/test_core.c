#include "jogo.h"
#include "ordenacao.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TESTAR(condicao) do { \
    if (!(condicao)) { \
        fprintf(stderr, "Falha no teste: %s (linha %d)\n", #condicao, __LINE__); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

#define CSV_HEADER "id,nome,genero,plataforma,ano_lancamento,nota_geral,minha_nota,horas_jogadas,status,avaliado\n"
#define CSV_THREE CSV_HEADER "1,\"Alfa, Base\",\"Teste\",\"PC\",2020,4.0,,0,0,0\n8,\"Beta\",\"Teste\",\"PC\",2020,4.0,,0,1,0\n31,\"Delta\",\"Teste\",\"PC\",2020,2.0,,0,2,0\n"

static void write_text(const char *path, const char *text) {
    FILE *f = fopen(path, "w");
    TESTAR(f != NULL);
    fputs(text, f);
    TESTAR(fclose(f) == 0);
}

static void assert_busca_em_todos(Catalogo *c, int id, int encontrado) {
    const char *metodos[] = {"sequencial", "binaria", "salto", "hash"};
    for (int i = 0; i < 4; i++)
    {
        const Jogo *j = catalogo_buscar(c, id, metodos[i], NULL);
        TESTAR((j != NULL) == encontrado);
        if (j) TESTAR(j->id == id);
    }
}

int main(void) {
    const char *path = "played-test.csv";
    int inteiro;
    float real;
    TESTAR(jogo_converter_int(" 42 \n", &inteiro) && inteiro == 42);
    TESTAR(!jogo_converter_int("", &inteiro));
    TESTAR(!jogo_converter_int("42x", &inteiro));
    TESTAR(!jogo_converter_int("999999999999999999999999", &inteiro));
    TESTAR(jogo_converter_float("0", &real) && real == 0.0f);
    TESTAR(jogo_converter_float(" 4.25 \t", &real) && real == 4.25f);
    TESTAR(!jogo_converter_float("", &real));
    TESTAR(!jogo_converter_float("4.25x", &real));
    TESTAR(!jogo_converter_float("1e1000", &real));
    TESTAR(!jogo_converter_float("NaN", &real));
    TESTAR(!jogo_converter_float("Infinity", &real));
    TESTAR(!jogo_converter_float("-Infinity", &real));
    write_text(path, CSV_THREE);

    Catalogo c;
    TESTAR(catalogo_inicializar(&c));
    TESTAR(!catalogo_buscar(&c, 99, "binaria", NULL));
    MetricasOrdenacao vazias;
    TESTAR(ordenar_jogos(NULL, 0, POR_NOME, "merge", &vazias));
    TESTAR(catalogo_carregar(&c, path));
    TESTAR(c.tamanho == 3 && c.hash_colisoes > 0);

    const char *metodos[] = {"sequencial", "binaria", "salto", "hash"};
    for (int i = 0; i < 4; i++)
    {
        int comparacoes;
        const Jogo *j = catalogo_buscar(&c, 8, metodos[i], &comparacoes);
        TESTAR(j && j->id == 8);
        TESTAR(!catalogo_buscar(&c, 77, metodos[i], &comparacoes));
    }

    const Jogo *b = catalogo_buscar(&c, 8, "hash", NULL);
    TESTAR(b);
    Jogo atualizado = *b;
    atualizado.avaliado = 1;
    atualizado.minha_nota = 0;
    TESTAR(catalogo_atualizar(&c, 8, &atualizado));
    TESTAR(catalogo_buscar(&c, 8, "hash", NULL)->minha_nota == 0);
    Jogo id_alterado = atualizado;
    id_alterado.id = 80;
    TESTAR(!catalogo_atualizar(&c, 8, &id_alterado));

    TESTAR(catalogo_salvar(&c, path));
    Catalogo copia;
    TESTAR(catalogo_inicializar(&copia));
    TESTAR(catalogo_carregar(&copia, path));
    TESTAR(copia.tamanho == 3);
    TESTAR(!strcmp(catalogo_buscar(&copia, 1, "hash", NULL)->nome, "Alfa, Base"));
    TESTAR(catalogo_buscar(&copia, 8, "hash", NULL)->avaliado == 1);
    TESTAR(catalogo_buscar(&copia, 8, "hash", NULL)->minha_nota == 0);
    write_text(path, CSV_HEADER "not-a-number\n");
    TESTAR(!catalogo_carregar(&copia, path));
    TESTAR(copia.tamanho == 3 && catalogo_buscar(&copia, 8, "hash", NULL));
    catalogo_liberar(&copia);

    const Jogo *a = catalogo_buscar(&c, 1, "sequencial", NULL);
    const Jogo *d = catalogo_buscar(&c, 31, "sequencial", NULL);
    TESTAR(a && d);
    for (int alg = 0; alg < 3; alg++)
    {
        Jogo jogos[3] = {*a, atualizado, *d};
        MetricasOrdenacao metricas;
        const char *nome;
        if (alg == 0)
            nome = "insertion";
        else if (alg == 1)
            nome = "merge";
        else
            nome = "heap";
        TESTAR(ordenar_jogos(jogos, 3, POR_NOTA_GERAL, nome, &metricas));
        TESTAR(jogos[0].id == 1 && jogos[1].id == 8 && jogos[2].id == 31);
        TESTAR(!strcmp(jogos[0].nome, a->nome) && !strcmp(jogos[2].nome, d->nome));
        TESTAR(jogos[2].nota_geral == d->nota_geral && jogos[1].minha_nota == 0);
        TESTAR(jogos[1].avaliado == 1 && jogos[2].status == d->status);
    }

    Catalogo vazio;
    TESTAR(catalogo_inicializar(&vazio));
    assert_busca_em_todos(&vazio, 15, 0);
    TESTAR(!catalogo_remover(&vazio, 15));
    catalogo_liberar(&vazio);

    Catalogo mutavel;
    TESTAR(catalogo_inicializar(&mutavel));
    write_text(path, CSV_THREE);
    TESTAR(catalogo_carregar(&mutavel, path));
    Jogo novo = {0};
    novo.id = 50;
    strcpy(novo.nome, "Novo, \"Jogo\"");
    strcpy(novo.genero, "Ação");
    strcpy(novo.plataforma, "PC");
    novo.ano_lancamento = 2025;
    novo.nota_geral = 4.25f;
    novo.horas_jogadas = 1.125f;
    novo.status = JOGANDO;
    TESTAR(jogo_validar(&novo));
    int colisoes_antes = mutavel.hash_colisoes;
    TESTAR(catalogo_inserir(&mutavel, &novo));
    TESTAR(mutavel.tamanho == 4);
    TESTAR(mutavel.hash_colisoes == colisoes_antes + 1);
    assert_busca_em_todos(&mutavel, 50, 1);
    TESTAR(!catalogo_inserir(&mutavel, &novo));
    TESTAR(mutavel.tamanho == 4);
    Jogo negativo = novo;
    negativo.id = -1;
    TESTAR(!catalogo_inserir(&mutavel, &negativo));
    TESTAR(mutavel.tamanho == 4);

    Jogo alterado = *catalogo_buscar(&mutavel, 50, "hash", NULL);
    strcpy(alterado.nome, "Nome atualizado");
    alterado.horas_jogadas = 2.375f;
    TESTAR(catalogo_atualizar(&mutavel, 50, &alterado));
    TESTAR(strcmp(catalogo_buscar(&mutavel, 50, "hash", NULL)->nome, "Nome atualizado") == 0);
    TESTAR(!catalogo_atualizar(&mutavel, 999, &alterado));
    Jogo troca_id = alterado;
    troca_id.id = 51;
    TESTAR(!catalogo_atualizar(&mutavel, 50, &troca_id));
    assert_busca_em_todos(&mutavel, 50, 1);

    TESTAR(!catalogo_remover(&mutavel, 999));
    TESTAR(catalogo_remover(&mutavel, 50));
    TESTAR(mutavel.tamanho == 3);
    TESTAR(mutavel.hash_colisoes == 1);
    assert_busca_em_todos(&mutavel, 50, 0);
    TESTAR(catalogo_salvar(&mutavel, path));
    Catalogo exportado;
    TESTAR(catalogo_inicializar(&exportado));
    TESTAR(catalogo_carregar(&exportado, path));
    TESTAR(exportado.tamanho == mutavel.tamanho);
    TESTAR(!strcmp(catalogo_buscar(&exportado, 8, "hash", NULL)->nome, "Beta"));
    catalogo_liberar(&exportado);
    TESTAR(catalogo_remover(&mutavel, 1));
    TESTAR(mutavel.hash_colisoes == 0);
    assert_busca_em_todos(&mutavel, 1, 0);
    assert_busca_em_todos(&mutavel, 8, 1);
    TESTAR(catalogo_remover(&mutavel, 8));
    TESTAR(catalogo_remover(&mutavel, 31));
    TESTAR(mutavel.tamanho == 0);
    assert_busca_em_todos(&mutavel, 8, 0);
    catalogo_liberar(&mutavel);

    Catalogo um;
    TESTAR(catalogo_inicializar(&um));
    write_text(path, CSV_HEADER "31,\"Delta\",\"Teste\",\"PC\",2020,2.0,,0,2,0\n");
    TESTAR(catalogo_carregar(&um, path));
    TESTAR(um.tamanho == 1);
    for (int i = 0; i < 4; i++) TESTAR(catalogo_buscar(&um, 31, metodos[i], NULL));
    TESTAR(catalogo_remover(&um, 31));
    TESTAR(um.tamanho == 0);
    assert_busca_em_todos(&um, 31, 0);
    catalogo_liberar(&um);

    Jogo invalido = {0};
    invalido.id = 99;
    strcpy(invalido.nome, "Inválido");
    strcpy(invalido.genero, "Teste");
    strcpy(invalido.plataforma, "PC");
    invalido.nota_geral = 4;
    invalido.avaliado = 1;
    invalido.minha_nota = 6;
    TESTAR(!jogo_validar(&invalido));
    invalido.minha_nota = NAN;
    TESTAR(!jogo_validar(&invalido));

    remove(path);
    catalogo_liberar(&c);
    puts("core C: ok");
    return 0;
}
