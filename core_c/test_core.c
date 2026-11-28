#define _POSIX_C_SOURCE 200809L
#include "busca.h"
#include "jogo.h"
#include "ordenacao.h"
#include "hash.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static Jogo make(int id, const char *nome, float nota)
{
    Jogo j = {0}; j.id=id; snprintf(j.nome,sizeof j.nome,"%s",nome); strcpy(j.genero,"Teste"); strcpy(j.plataforma,"PC"); j.ano_lancamento=2020; j.nota_geral=nota; j.status=NAO_INICIADO; return j;
}
int main(void)
{
    Catalogo c; char erro[160]; assert(catalogo_inicializar(&c));
    assert(!catalogo_buscar(&c,99,"binaria",NULL));
    MetricasOrdenacao vazias; assert(ordenar_jogos(NULL,0,POR_NOME,"merge",&vazias));
    Jogo a=make(1,"Alfa, Base",4),b=make(8,"Beta",4),d=make(31,"Delta",2);
    assert(catalogo_inserir(&c,&a,erro,sizeof erro)); assert(catalogo_inserir(&c,&b,erro,sizeof erro)); assert(catalogo_inserir(&c,&d,erro,sizeof erro));
    assert(c.hash_colisoes>0);
    assert(!catalogo_inserir(&c,&a,erro,sizeof erro));
    const char *metodos[]={"sequencial","binaria","salto","hash"};
    for(size_t i=0;i<4;i++){size_t cmp;const Jogo *j=catalogo_buscar(&c,8,metodos[i],&cmp);assert(j&&j->id==8);assert(!catalogo_buscar(&c,77,metodos[i],&cmp));}
    Jogo atualizado=b;atualizado.avaliado=1;atualizado.minha_nota=0;
    assert(catalogo_atualizar(&c,8,&atualizado,erro,sizeof erro));assert(catalogo_buscar(&c,8,"hash",NULL)->minha_nota==0);
    char path[]="/tmp/played-test-XXXXXX";int fd=mkstemp(path);assert(fd>=0);close(fd);assert(catalogo_salvar(&c,path,erro,sizeof erro));Catalogo copia;assert(catalogo_inicializar(&copia));assert(catalogo_carregar(&copia,path,erro,sizeof erro));assert(copia.tamanho==3);assert(!strcmp(catalogo_buscar(&copia,1,"hash",NULL)->nome,"Alfa, Base"));assert(catalogo_buscar(&copia,8,"hash",NULL)->avaliado==1&&catalogo_buscar(&copia,8,"hash",NULL)->minha_nota==0);FILE *bad=fopen(path,"w");assert(bad);fputs("id,nome,genero,plataforma,ano_lancamento,nota_geral,minha_nota,horas_jogadas,status,avaliado\nnot-a-number\n",bad);fclose(bad);assert(!catalogo_carregar(&copia,path,erro,sizeof erro));assert(copia.tamanho==3&&catalogo_buscar(&copia,8,"hash",NULL));unlink(path);catalogo_liberar(&copia);
    for(int alg=0;alg<3;alg++){Jogo v[3]={a,atualizado,d};MetricasOrdenacao m;const char *nome=alg==0?"insertion":alg==1?"merge":"heap";assert(ordenar_jogos(v,3,POR_NOTA_GERAL,nome,&m));assert(v[0].id==1&&v[1].id==8&&v[2].id==31);assert(!strcmp(v[0].nome,a.nome)&&!strcmp(v[1].nome,atualizado.nome)&&!strcmp(v[2].nome,d.nome));assert(v[0].nota_geral==a.nota_geral&&v[1].minha_nota==0&&v[1].avaliado==1&&v[2].status==d.status);}
    assert(catalogo_remover(&c,1,erro,sizeof erro));for(size_t i=0;i<4;i++)assert(!catalogo_buscar(&c,1,metodos[i],NULL));
    assert(!catalogo_remover(&c,999,erro,sizeof erro));catalogo_liberar(&c);
    Catalogo uma;assert(catalogo_inicializar(&uma));assert(catalogo_inserir(&uma,&d,erro,sizeof erro));for(size_t i=0;i<4;i++)assert(catalogo_buscar(&uma,31,metodos[i],NULL));assert(catalogo_remover(&uma,31,erro,sizeof erro));assert(uma.tamanho==0);catalogo_liberar(&uma);
    Jogo invalido=make(99,"Inválido",4);invalido.avaliado=1;invalido.minha_nota=6;assert(!jogo_validar(&invalido,erro,sizeof erro));puts("core C: ok");return 0;
}
