#define _POSIX_C_SOURCE 200809L
#include "jogo.h"
#include "ordenacao.h"
#include "hash.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <errno.h>
#include <math.h>
#include "line_reader.h"

static void uso(const char *p) { fprintf(stderr, "Uso: %s catalogo.csv list | get ID [sequencial|binaria|salto|hash] | report CRITERIO ALGORITMO | bench-search METODO CONSULTAS.csv [CAPACIDADE_HASH] | stats | add ... | set ID CAMPO VALOR | remove ID\n", p); }
static int contem_sem_case(const char *texto,const char *busca){size_t n=strlen(busca);if(!n)return 1;for(;*texto;texto++)if(!strncasecmp(texto,busca,n))return 1;return 0;}
static int ler_int(const char *s,int *v){char *fim;errno=0;long x=strtol(s,&fim,10);if(errno||fim==s||*fim||x<0||x>2147483647L)return 0;*v=(int)x;return 1;}
static int ler_float(const char *s,float *v){char *fim;errno=0;float x=strtof(s,&fim);if(errno||fim==s||*fim||!isfinite(x))return 0;*v=x;return 1;}
int main(int argc, char **argv)
{
    if (argc < 3)
    {
        uso(argv[0]);
        return 2;
    }
    Catalogo c;
    char erro[200];
    if (!catalogo_inicializar(&c))
    {
        fputs("falha de memoria\n", stderr);
        return 1;
    }
    if (!catalogo_carregar(&c, argv[1], erro, sizeof erro))
    {
        fprintf(stderr, "Erro: %s\n", erro);
        catalogo_liberar(&c);
        return 1;
    }
    int rc = 0;
    if (!strcmp(argv[2], "list"))
    {
        putchar('[');
        for (size_t i = 0; i < c.tamanho; i++)
        {
            if (i)
                putchar(',');
            jogo_imprimir_json(&c.itens[i]);
        }
        puts("]");
    }
    else if (!strcmp(argv[2], "get") && argc >= 4)
    {
        int id = 0;
        if(!ler_int(argv[3],&id)){fprintf(stderr,"id invalido\n");rc=2;goto fim_comando;}
        const char *met = argc > 4 ? argv[4] : "sequencial";
        size_t cmp = 0;
        const Jogo *j = catalogo_buscar(&c, id, met, &cmp);
        jogo_imprimir_json(j);
        printf("\n");
        if (!j)
            rc = 1;
    }
    else if (!strcmp(argv[2], "find-name") && argc == 4)
    {
        int primeiro = 1; putchar('[');
        for (size_t i = 0; i < c.tamanho; i++) if (contem_sem_case(c.itens[i].nome,argv[3])) { if(!primeiro)putchar(',');jogo_imprimir_json(&c.itens[i]);primeiro=0; }
        puts("]");
    }
    else if (!strcmp(argv[2], "filter") && argc == 5)
    {
        int primeiro=1;putchar('[');
        for(size_t i=0;i<c.tamanho;i++){Jogo *j=&c.itens[i];int combina=(!strcmp(argv[3],"genero")&&!strcasecmp(j->genero,argv[4]))||(!strcmp(argv[3],"plataforma")&&!strcasecmp(j->plataforma,argv[4]))||(!strcmp(argv[3],"status")&&(int)j->status==atoi(argv[4]));if(combina){if(!primeiro)putchar(',');jogo_imprimir_json(j);primeiro=0;}}
        puts("]");
    }
    else if (!strcmp(argv[2], "bench-search") && (argc == 5 || argc == 6))
    {
        const char *method=argv[3];
        if(strcmp(method,"sequencial")&&strcmp(method,"binaria")&&strcmp(method,"salto")&&strcmp(method,"hash")){fprintf(stderr,"metodo de busca invalido\n");rc=2;}
        FILE *qf=rc?NULL:fopen(argv[4],"r");char *linha=NULL;size_t linha_cap=0,nq=0,cap_ids=0;int *ids=NULL;ssize_t lido;int valido=rc?0:qf!=NULL;
        while(valido&&(lido=getline(&linha,&linha_cap,qf))!=-1){char *fim;errno=0;long valor=strtol(linha,&fim,10);if(errno||fim==linha||valor<0||valor>2147483647L){valido=0;break;}while(*fim==' '||*fim=='\t'||*fim=='\r'||*fim=='\n')fim++;if(*fim){valido=0;break;}if(nq==cap_ids){size_t novo=cap_ids?cap_ids*2:128;int *p=realloc(ids,novo*sizeof *p);if(!p){valido=0;break;}ids=p;cap_ids=novo;}ids[nq++]=(int)valor;}
        if(qf)fclose(qf);
        free(linha);
        if(!rc&&!valido){fprintf(stderr,"arquivo de consultas invalido\n");rc=2;}
        long long prep_ns=0;
        if(!rc&&(!strcmp(method,"binaria")||!strcmp(method,"salto"))){struct timespec a,b;clock_gettime(CLOCK_MONOTONIC,&a);int ok=catalogo_reindexar(&c);clock_gettime(CLOCK_MONOTONIC,&b);prep_ns=(long long)(b.tv_sec-a.tv_sec)*1000000000LL+(b.tv_nsec-a.tv_nsec);if(!ok){fprintf(stderr,"falha ao criar indice\n");rc=1;}}
        if(!rc&&!strcmp(method,"hash")){char *fim=argv[5];unsigned long long cap=c.hash_capacidade;if(argc==6){cap=strtoull(argv[5],&fim,10);if(*fim||!cap){fprintf(stderr,"capacidade hash invalida\n");rc=2;}}if(!rc){struct timespec a,b;clock_gettime(CLOCK_MONOTONIC,&a);int ok=hash_construir_capacidade(&c,(size_t)cap);clock_gettime(CLOCK_MONOTONIC,&b);prep_ns=(long long)(b.tv_sec-a.tv_sec)*1000000000LL+(b.tv_nsec-a.tv_nsec);if(!ok){fprintf(stderr,"falha ao construir hash\n");rc=1;}}}
        if(!rc){size_t comparacoes=0,hits=0;struct timespec ini,fim;clock_gettime(CLOCK_MONOTONIC,&ini);for(size_t i=0;i<nq;i++){size_t cmp=0;if(catalogo_buscar(&c,ids[i],method,&cmp))hits++;comparacoes+=cmp;}clock_gettime(CLOCK_MONOTONIC,&fim);long long ns=(long long)(fim.tv_sec-ini.tv_sec)*1000000000LL+(fim.tv_nsec-ini.tv_nsec);printf("{\"consultas\":%zu,\"encontradas\":%zu,\"comparacoes\":%zu,\"preparacao_ns\":%lld,\"tempo_ns\":%lld,\"capacidade\":%zu,\"colisoes\":%zu}\n",nq,hits,comparacoes,prep_ns,ns,c.hash_capacidade,c.hash_colisoes);}
        free(ids);
    }
    else if (!strcmp(argv[2], "report") && argc >= 5)
    {
        Criterio crit;
        MetricasOrdenacao m;
        struct timespec inicio, fim;
        if (!criterio_parse(argv[3], &crit) || !strcmp(argv[4], "invalid"))
        {
            fprintf(stderr, "criterio ou algoritmo invalido/falha de memoria\n");
            rc = 2;
        }
        else
        {
            if (crit == POR_MINHA_NOTA) {
                size_t destino = 0;
                for (size_t i = 0; i < c.tamanho; i++) if (c.itens[i].avaliado) c.itens[destino++] = c.itens[i];
                c.tamanho = destino;
            }
            clock_gettime(CLOCK_MONOTONIC, &inicio);
            int ordenou = ordenar_jogos(c.itens, c.tamanho, crit, argv[4], &m);
            clock_gettime(CLOCK_MONOTONIC, &fim);
            if (!ordenou) { fprintf(stderr,"falha de memoria ou algoritmo invalido\n"); rc=2; }
            else {
            long long tempo_ns=(long long)(fim.tv_sec-inicio.tv_sec)*1000000000LL+(fim.tv_nsec-inicio.tv_nsec);
            printf("{\"jogos\":[");
            for (size_t i = 0; i < c.tamanho; i++)
            {
                if (i)
                    putchar(',');
                jogo_imprimir_json(&c.itens[i]);
            }
            printf("],\"comparacoes\":%llu,\"movimentacoes\":%llu,\"tempo_ns\":%lld}\n", m.comparacoes, m.movimentacoes, tempo_ns);
            }
        }
    }
    else if (!strcmp(argv[2], "stats"))
    {
        size_t aval = 0, status[3] = {0};
        double horas = 0, soma = 0;
        for (size_t i = 0; i < c.tamanho; i++)
        {
            const Jogo *j = &c.itens[i];
            horas += j->horas_jogadas;
            status[j->status]++;
            if (j->avaliado)
            {
                aval++;
                soma += j->minha_nota;
            }
        }
        printf("{\"total\":%zu,\"avaliados\":%zu,\"media_pessoal\":", c.tamanho, aval);
        if (aval)
            printf("%.2f", soma / aval);
        else
            printf("null");
        printf(",\"horas\":%.2f,\"status\":[%zu,%zu,%zu]}\n", horas, status[0], status[1], status[2]);
    }
    else if (!strcmp(argv[2], "add") && argc == 12)
    {
        Jogo j = {0};
        int st=0;int ok=ler_int(argv[3],&j.id)&&ler_int(argv[7],&j.ano_lancamento)&&ler_float(argv[8],&j.nota_geral)&&ler_float(argv[10],&j.horas_jogadas)&&ler_int(argv[11],&st);
        if(strcmp(argv[9],"vazio"))ok=ok&&ler_float(argv[9],&j.minha_nota),j.avaliado=1;
        if(strlen(argv[4])>=sizeof j.nome||strlen(argv[5])>=sizeof j.genero||strlen(argv[6])>=sizeof j.plataforma)ok=0;
        if(!ok){fprintf(stderr,"campo numerico invalido\n");rc=2;goto fim_comando;}
        snprintf(j.nome, sizeof j.nome, "%s", argv[4]);
        snprintf(j.genero, sizeof j.genero, "%s", argv[5]);
        snprintf(j.plataforma, sizeof j.plataforma, "%s", argv[6]);
        j.status = (StatusJogo)st;
        if (!catalogo_inserir(&c, &j, erro, sizeof erro) || !catalogo_salvar(&c, argv[1], erro, sizeof erro))
        { fprintf(stderr, "Erro: %s\n", erro); rc = 1; }
        else puts("{\"ok\":true}");
    }
    else if (!strcmp(argv[2], "set") && argc == 6)
    {
        int id = 0; if(!ler_int(argv[3],&id)){fprintf(stderr,"id invalido\n");rc=2;goto fim_comando;} Jogo *atual = NULL;
        for (size_t i = 0; i < c.tamanho; i++) if (c.itens[i].id == id) atual = &c.itens[i];
        if (!atual) { fprintf(stderr, "id nao encontrado\n"); rc = 1; }
        else {
            Jogo j = *atual; const char *campo = argv[4], *valor = argv[5];
            if (!strcmp(campo,"nome")) {if(strlen(valor)>=sizeof j.nome)rc=2;else snprintf(j.nome,sizeof j.nome,"%s",valor);}
            else if (!strcmp(campo,"genero")) {if(strlen(valor)>=sizeof j.genero)rc=2;else snprintf(j.genero,sizeof j.genero,"%s",valor);}
            else if (!strcmp(campo,"plataforma")) {if(strlen(valor)>=sizeof j.plataforma)rc=2;else snprintf(j.plataforma,sizeof j.plataforma,"%s",valor);}
            else if (!strcmp(campo,"ano")) {if(!ler_int(valor,&j.ano_lancamento))rc=2;}
            else if (!strcmp(campo,"nota_geral")) {if(!ler_float(valor,&j.nota_geral))rc=2;}
            else if (!strcmp(campo,"minha_nota")) { if(!strcmp(valor,"vazio")){j.avaliado=0;j.minha_nota=0;}else if(ler_float(valor,&j.minha_nota))j.avaliado=1;else rc=2; }
            else if (!strcmp(campo,"horas")) {if(!ler_float(valor,&j.horas_jogadas))rc=2;}
            else if (!strcmp(campo,"status")) {int st;if(!ler_int(valor,&st))rc=2;else j.status=(StatusJogo)st;}
            else { fprintf(stderr,"campo invalido\n"); rc=2; }
            if (rc==2) fprintf(stderr,"valor invalido\n");
            else if (!catalogo_atualizar(&c,id,&j,erro,sizeof erro)||!catalogo_salvar(&c,argv[1],erro,sizeof erro)) { fprintf(stderr,"Erro: %s\n",erro); rc=1; }
            else if (!rc) puts("{\"ok\":true}");
        }
    }
    else if (!strcmp(argv[2], "remove") && argc == 4)
    {
        int id;if(!ler_int(argv[3],&id)){fprintf(stderr,"id invalido\n");rc=2;}
        else if (!catalogo_remover(&c,id,erro,sizeof erro)||!catalogo_salvar(&c,argv[1],erro,sizeof erro)) { fprintf(stderr,"Erro: %s\n",erro); rc=1; }
        else puts("{\"ok\":true}");
    }
    else
    {
        uso(argv[0]);
        rc = 2;
    }
fim_comando:
    catalogo_liberar(&c);
    return rc;
}
