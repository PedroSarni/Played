#define _POSIX_C_SOURCE 200809L
#include "busca.h"
#include "jogo.h"
#include "ordenacao.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define CSV_HEADER "id,nome,genero,plataforma,ano_lancamento,nota_geral,minha_nota,horas_jogadas,status,avaliado\n"
#define CSV_THREE CSV_HEADER "1,\"Alfa, Base\",\"Teste\",\"PC\",2020,4.0,,0,0,0\n8,\"Beta\",\"Teste\",\"PC\",2020,4.0,,0,1,0\n31,\"Delta\",\"Teste\",\"PC\",2020,2.0,,0,2,0\n"

static void write_text(const char *path, const char *text)
{
    FILE *f = fopen(path, "w");
    assert(f);
    fputs(text, f);
    assert(fclose(f) == 0);
}

static void assert_busca_em_todos(Catalogo *c, int id, int encontrado)
{
    const char *metodos[] = {"sequencial", "binaria", "salto", "hash"};
    for (size_t i = 0; i < 4; i++)
    {
        const Jogo *j = catalogo_buscar(c, id, metodos[i], NULL);
        assert((j != NULL) == encontrado);
        if (j) assert(j->id == id);
    }
}

int main(void)
{
    char erro[160];
    char path[] = "/tmp/played-test-XXXXXX";
    int fd = mkstemp(path);
    assert(fd >= 0);
    close(fd);
    write_text(path, CSV_THREE);

    Catalogo c;
    assert(catalogo_inicializar(&c));
    assert(!catalogo_buscar(&c, 99, "binaria", NULL));
    MetricasOrdenacao vazias;
    assert(ordenar_jogos(NULL, 0, POR_NOME, "merge", &vazias));
    assert(catalogo_carregar(&c, path, erro, sizeof erro));
    assert(c.tamanho == 3 && c.hash_colisoes > 0);

    const char *metodos[] = {"sequencial", "binaria", "salto", "hash"};
    for (size_t i = 0; i < 4; i++)
    {
        size_t comparacoes;
        const Jogo *j = catalogo_buscar(&c, 8, metodos[i], &comparacoes);
        assert(j && j->id == 8);
        assert(!catalogo_buscar(&c, 77, metodos[i], &comparacoes));
    }

    const Jogo *b = catalogo_buscar(&c, 8, "hash", NULL);
    assert(b);
    Jogo atualizado = *b;
    atualizado.avaliado = 1;
    atualizado.minha_nota = 0;
    assert(catalogo_atualizar(&c, 8, &atualizado, erro, sizeof erro));
    assert(catalogo_buscar(&c, 8, "hash", NULL)->minha_nota == 0);
    Jogo id_alterado = atualizado;
    id_alterado.id = 80;
    assert(!catalogo_atualizar(&c, 8, &id_alterado, erro, sizeof erro));

    assert(catalogo_salvar(&c, path, erro, sizeof erro));
    Catalogo copia;
    assert(catalogo_inicializar(&copia));
    assert(catalogo_carregar(&copia, path, erro, sizeof erro));
    assert(copia.tamanho == 3);
    assert(!strcmp(catalogo_buscar(&copia, 1, "hash", NULL)->nome, "Alfa, Base"));
    assert(catalogo_buscar(&copia, 8, "hash", NULL)->avaliado == 1);
    assert(catalogo_buscar(&copia, 8, "hash", NULL)->minha_nota == 0);
    write_text(path, CSV_HEADER "not-a-number\n");
    assert(!catalogo_carregar(&copia, path, erro, sizeof erro));
    assert(copia.tamanho == 3 && catalogo_buscar(&copia, 8, "hash", NULL));
    catalogo_liberar(&copia);

    const Jogo *a = catalogo_buscar(&c, 1, "sequencial", NULL);
    const Jogo *d = catalogo_buscar(&c, 31, "sequencial", NULL);
    assert(a && d);
    for (int alg = 0; alg < 3; alg++)
    {
        Jogo jogos[3] = {*a, atualizado, *d};
        MetricasOrdenacao metricas;
        const char *nome = alg == 0 ? "insertion" : alg == 1 ? "merge" : "heap";
        assert(ordenar_jogos(jogos, 3, POR_NOTA_GERAL, nome, &metricas));
        assert(jogos[0].id == 1 && jogos[1].id == 8 && jogos[2].id == 31);
        assert(!strcmp(jogos[0].nome, a->nome) && !strcmp(jogos[1].nome, atualizado.nome));
        assert(jogos[0].nota_geral == a->nota_geral && jogos[1].minha_nota == 0);
        assert(jogos[1].avaliado == 1 && jogos[2].status == d->status);
    }

    Catalogo vazio;
    assert(catalogo_inicializar(&vazio));
    assert_busca_em_todos(&vazio, 15, 0);
    assert(!catalogo_remover(&vazio, 15, erro, sizeof erro));
    catalogo_liberar(&vazio);

    Catalogo mutavel;
    assert(catalogo_inicializar(&mutavel));
    write_text(path, CSV_THREE);
    assert(catalogo_carregar(&mutavel, path, erro, sizeof erro));
    Jogo novo = {0};
    novo.id = 50;
    strcpy(novo.nome, "Novo, \"Jogo\"");
    strcpy(novo.genero, "Ação");
    strcpy(novo.plataforma, "PC");
    novo.ano_lancamento = 2025;
    novo.nota_geral = 4.25f;
    novo.horas_jogadas = 1.125f;
    novo.status = JOGANDO;
    assert(jogo_validar(&novo, erro, sizeof erro));
    size_t colisoes_antes = mutavel.hash_colisoes;
    assert(catalogo_inserir(&mutavel, &novo, erro, sizeof erro));
    assert(mutavel.tamanho == 4);
    assert(mutavel.hash_colisoes == colisoes_antes + 1);
    assert_busca_em_todos(&mutavel, 50, 1);
    assert(!catalogo_inserir(&mutavel, &novo, erro, sizeof erro));
    assert(strcmp(erro, "id duplicado") == 0 && mutavel.tamanho == 4);
    Jogo negativo = novo;
    negativo.id = -1;
    assert(!catalogo_inserir(&mutavel, &negativo, erro, sizeof erro));
    assert(mutavel.tamanho == 4);

    Jogo alterado = *catalogo_buscar(&mutavel, 50, "hash", NULL);
    strcpy(alterado.nome, "Nome atualizado");
    alterado.horas_jogadas = 2.375f;
    assert(catalogo_atualizar(&mutavel, 50, &alterado, erro, sizeof erro));
    assert(strcmp(catalogo_buscar(&mutavel, 50, "hash", NULL)->nome, "Nome atualizado") == 0);
    assert(!catalogo_atualizar(&mutavel, 999, &alterado, erro, sizeof erro));
    Jogo troca_id = alterado;
    troca_id.id = 51;
    assert(!catalogo_atualizar(&mutavel, 50, &troca_id, erro, sizeof erro));
    assert_busca_em_todos(&mutavel, 50, 1);

    assert(!catalogo_remover(&mutavel, 999, erro, sizeof erro));
    assert(catalogo_remover(&mutavel, 50, erro, sizeof erro));
    assert(mutavel.tamanho == 3);
    assert(mutavel.hash_colisoes == 1);
    assert_busca_em_todos(&mutavel, 50, 0);
    assert(catalogo_salvar(&mutavel, path, erro, sizeof erro));
    Catalogo exportado;
    assert(catalogo_inicializar(&exportado));
    assert(catalogo_carregar(&exportado, path, erro, sizeof erro));
    assert(exportado.tamanho == mutavel.tamanho);
    assert(!strcmp(catalogo_buscar(&exportado, 8, "hash", NULL)->nome, "Beta"));
    catalogo_liberar(&exportado);
    assert(catalogo_remover(&mutavel, 1, erro, sizeof erro));
    assert(mutavel.hash_colisoes == 0);
    assert_busca_em_todos(&mutavel, 1, 0);
    assert_busca_em_todos(&mutavel, 8, 1);
    assert(catalogo_remover(&mutavel, 8, erro, sizeof erro));
    assert(catalogo_remover(&mutavel, 31, erro, sizeof erro));
    assert(mutavel.tamanho == 0);
    assert_busca_em_todos(&mutavel, 8, 0);
    catalogo_liberar(&mutavel);

    Catalogo um;
    assert(catalogo_inicializar(&um));
    write_text(path, CSV_HEADER "31,\"Delta\",\"Teste\",\"PC\",2020,2.0,,0,2,0\n");
    assert(catalogo_carregar(&um, path, erro, sizeof erro));
    assert(um.tamanho == 1);
    for (size_t i = 0; i < 4; i++) assert(catalogo_buscar(&um, 31, metodos[i], NULL));
    assert(catalogo_remover(&um, 31, erro, sizeof erro));
    assert(um.tamanho == 0);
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
    assert(!jogo_validar(&invalido, erro, sizeof erro));

    unlink(path);
    catalogo_liberar(&c);
    puts("core C: ok");
    return 0;
}
