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
#include <stdint.h>
#include "line_reader.h"

static void uso(const char *p) { fprintf(stderr, "Uso: %s catalogo.csv list | get ID [sequencial|binaria|salto|hash] | find-name TEXTO | filter CAMPO VALOR | report CRITERIO ALGORITMO | stats | add ID NOME GENERO PLATAFORMA ANO NOTA_GERAL HORAS STATUS | update ID NOME GENERO PLATAFORMA ANO NOTA_GERAL MINHA_NOTA|- HORAS STATUS AVALIADO | remove ID | export SAIDA.csv | rate ID NOTA [STATUS_1_OU_2] | unrate ID\n", p); }
static int contem_sem_case(const char *texto,const char *busca){size_t n=strlen(busca);if(!n)return 1;for(;*texto;texto++)if(!strncasecmp(texto,busca,n))return 1;return 0;}
static int ler_int(const char *s,int *v){char *fim;errno=0;long x=strtol(s,&fim,10);if(errno||fim==s||*fim||x<0||x>2147483647L)return 0;*v=(int)x;return 1;}
static int ler_float(const char *s,float *v){char *fim;errno=0;float x=strtof(s,&fim);if(errno||fim==s||*fim||!isfinite(x))return 0;*v=x;return 1;}
static int copiar_texto(char *destino, size_t capacidade, const char *origem) { size_t tam=strlen(origem); if(tam>=capacidade)return 0; memcpy(destino,origem,tam+1); return 1; }
static int ler_status(const char *s, StatusJogo *status) { int v; if(!ler_int(s,&v)||v>FINALIZADO)return 0; *status=(StatusJogo)v; return 1; }
static int ler_campos_novos(int argc, char **argv, int pos, Jogo *j)
{
    if(argc!=11)return 0;
    j->minha_nota=0; j->avaliado=0;
    return copiar_texto(j->nome,sizeof j->nome,argv[pos]) &&
           copiar_texto(j->genero,sizeof j->genero,argv[pos+1]) &&
           copiar_texto(j->plataforma,sizeof j->plataforma,argv[pos+2]) &&
           ler_int(argv[pos+3],&j->ano_lancamento) &&
           ler_float(argv[pos+4],&j->nota_geral) &&
           ler_float(argv[pos+5],&j->horas_jogadas) &&
           ler_status(argv[pos+6],&j->status);
}
static int ler_campos_edicao(int argc, char **argv, int pos, Jogo *j)
{
    int avaliado;
    if(argc!=13 ||
       !copiar_texto(j->nome,sizeof j->nome,argv[pos]) ||
       !copiar_texto(j->genero,sizeof j->genero,argv[pos+1]) ||
       !copiar_texto(j->plataforma,sizeof j->plataforma,argv[pos+2]) ||
       !ler_int(argv[pos+3],&j->ano_lancamento) ||
       !ler_float(argv[pos+4],&j->nota_geral) ||
       !ler_float(argv[pos+6],&j->horas_jogadas) ||
       !ler_status(argv[pos+7],&j->status) ||
       !ler_int(argv[pos+8],&avaliado) || avaliado>1)
        return 0;
    if(!strcmp(argv[pos+5],"-"))j->minha_nota=0;
    else if(!ler_float(argv[pos+5],&j->minha_nota))return 0;
    j->avaliado=avaliado;
    return 1;
}
int main(int argc, char **argv)
{
    if (argc < 3)
    {
        uso(argv[0]);
        return 2;
    }
    Catalogo c;
    char erro[200];
    erro[0] = '\0';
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
    if (!strcmp(argv[2], "add") && argc == 11)
    {
        Jogo novo = {0};
        if (!ler_int(argv[3], &novo.id) || !ler_campos_novos(argc, argv, 4, &novo) || !jogo_validar(&novo, erro, sizeof erro))
        {
            if (!erro[0]) snprintf(erro, sizeof erro, "campos invalidos para cadastro");
            fprintf(stderr, "Erro: %s\n", erro);
            rc = 2;
        }
        else if (!catalogo_inserir(&c, &novo, erro, sizeof erro))
        {
            fprintf(stderr, "Erro: %s%s\n", !strcmp(erro, "id duplicado") ? "ID ja cadastrado: " : "", !strcmp(erro, "id duplicado") ? argv[3] : erro);
            rc = 1;
        }
        else if (!catalogo_salvar(&c, argv[1], erro, sizeof erro))
        {
            fprintf(stderr, "Erro: %s\n", erro);
            rc = 1;
        }
        else puts("{\"ok\":true}");
    }
    else if (!strcmp(argv[2], "update") && argc == 13)
    {
        int id;
        Jogo *existente = NULL;
        if (!ler_int(argv[3], &id)) { fprintf(stderr, "Erro: ID invalido\n"); rc = 2; }
        else
        {
            for (size_t i = 0; i < c.tamanho; i++) if (c.itens[i].id == id) { existente = &c.itens[i]; break; }
            if (!existente) { fprintf(stderr, "Erro: id nao encontrado\n"); rc = 1; }
            else
            {
                Jogo atualizado = *existente;
                if (!ler_campos_edicao(argc, argv, 4, &atualizado) || !jogo_validar(&atualizado, erro, sizeof erro))
                {
                    if (!erro[0]) snprintf(erro, sizeof erro, "campos invalidos para alteracao");
                    fprintf(stderr, "Erro: %s\n", erro); rc = 2;
                }
                else if (!catalogo_atualizar(&c, id, &atualizado, erro, sizeof erro) || !catalogo_salvar(&c, argv[1], erro, sizeof erro))
                { fprintf(stderr, "Erro: %s\n", erro); rc = 1; }
                else puts("{\"ok\":true}");
            }
        }
    }
    else if (!strcmp(argv[2], "remove") && argc == 4)
    {
        int id;
        if (!ler_int(argv[3], &id)) { fprintf(stderr, "Erro: ID invalido\n"); rc = 2; }
        else if (!catalogo_remover(&c, id, erro, sizeof erro)) { fprintf(stderr, "Erro: %s\n", erro); rc = 1; }
        else if (!catalogo_salvar(&c, argv[1], erro, sizeof erro)) { fprintf(stderr, "Erro: %s\n", erro); rc = 1; }
        else puts("{\"ok\":true}");
    }
    else if (!strcmp(argv[2], "export") && argc == 4)
    {
        if (!catalogo_salvar(&c, argv[3], erro, sizeof erro)) { fprintf(stderr, "Erro: %s\n", erro); rc = 1; }
        else puts("{\"ok\":true}");
    }
    else if (!strcmp(argv[2], "list"))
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
        int campo_status = !strcmp(argv[3], "status");
        int status = 0;
        if ((strcmp(argv[3], "genero") && strcmp(argv[3], "plataforma") && !campo_status) ||
            (campo_status && (!ler_int(argv[4], &status) || status > FINALIZADO)))
        {
            fprintf(stderr, "campo ou valor de filtro invalido\n");
            rc = 2;
        }
        else
        {
            int primeiro = 1;
            putchar('[');
            for (size_t i = 0; i < c.tamanho; i++)
            {
                Jogo *j = &c.itens[i];
                int combina = (!strcmp(argv[3], "genero") && !strcasecmp(j->genero, argv[4])) ||
                              (!strcmp(argv[3], "plataforma") && !strcasecmp(j->plataforma, argv[4])) ||
                              (campo_status && (int)j->status == status);
                if (combina)
                {
                    if (!primeiro) putchar(',');
                    jogo_imprimir_json(j);
                    primeiro = 0;
                }
            }
            puts("]");
        }
    }
    else if (!strcmp(argv[2], "bench-search") && (argc == 5 || argc == 6))
    {
        const char *method=argv[3];
        if(strcmp(method,"sequencial")&&strcmp(method,"binaria")&&strcmp(method,"salto")&&strcmp(method,"hash")){fprintf(stderr,"metodo de busca invalido\n");rc=2;}
        FILE *qf=rc?NULL:fopen(argv[4],"r");char *linha=NULL;size_t linha_cap=0,nq=0,cap_ids=0;int *ids=NULL;ssize_t lido;int valido=rc?0:qf!=NULL;
        while(valido){errno=0;lido=getline(&linha,&linha_cap,qf);if(lido==-1){if(errno||ferror(qf))valido=0;break;}char *fim;errno=0;long valor=strtol(linha,&fim,10);if(errno||fim==linha||valor<0||valor>2147483647L){valido=0;break;}while(*fim==' '||*fim=='\t'||*fim=='\r'||*fim=='\n')fim++;if(*fim){valido=0;break;}if(nq==cap_ids){if(cap_ids>SIZE_MAX/2){valido=0;break;}size_t novo=cap_ids?cap_ids*2:128;if(novo>SIZE_MAX/sizeof *ids){valido=0;break;}int *p=realloc(ids,novo*sizeof *p);if(!p){valido=0;break;}ids=p;cap_ids=novo;}ids[nq++]=(int)valor;}
        if(qf)fclose(qf);
        free(linha);
        if(!rc&&!valido){fprintf(stderr,"arquivo de consultas invalido\n");rc=2;}
        long long prep_ns=0;
        if(!rc&&(!strcmp(method,"binaria")||!strcmp(method,"salto"))){struct timespec a,b;clock_gettime(CLOCK_MONOTONIC,&a);int ok=catalogo_reindexar(&c);clock_gettime(CLOCK_MONOTONIC,&b);prep_ns=(long long)(b.tv_sec-a.tv_sec)*1000000000LL+(b.tv_nsec-a.tv_nsec);if(!ok){fprintf(stderr,"falha ao criar indice\n");rc=1;}}
        if(!rc&&!strcmp(method,"hash")){char *fim=NULL;unsigned long long cap=c.hash_capacidade;if(argc==6){errno=0;cap=strtoull(argv[5],&fim,10);if(errno||fim==argv[5]||*fim||!cap||cap>SIZE_MAX){fprintf(stderr,"capacidade hash invalida\n");rc=2;}}if(!rc){struct timespec a,b;clock_gettime(CLOCK_MONOTONIC,&a);int ok=hash_construir_capacidade(&c,(size_t)cap);clock_gettime(CLOCK_MONOTONIC,&b);prep_ns=(long long)(b.tv_sec-a.tv_sec)*1000000000LL+(b.tv_nsec-a.tv_nsec);if(!ok){fprintf(stderr,"falha ao construir hash\n");rc=1;}}}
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
        size_t jogados=status[1]+status[2];
        printf("{\"total\":%zu,\"jogados\":%zu,\"percentual_jogados\":%.4f,\"avaliados\":%zu,\"media_pessoal\":", c.tamanho, jogados, c.tamanho?100.0*jogados/c.tamanho:0.0, aval);
        if (aval)
            printf("%.2f", soma / aval);
        else
            printf("null");
        printf(",\"horas\":%.2f,\"status\":[%zu,%zu,%zu]}\n", horas, status[0], status[1], status[2]);
    }
    else if (!strcmp(argv[2], "rate") && (argc == 5 || argc == 6))
    {
        int id, novo_status = -1; float nota;
        if (!ler_int(argv[3], &id) || !ler_float(argv[4], &nota) || nota < 0 || nota > 5 || (argc == 6 && (!ler_int(argv[5], &novo_status) || (novo_status != JOGANDO && novo_status != FINALIZADO)))) { fprintf(stderr, "ID, nota ou status invalido\n"); rc = 2; }
        else {
            Jogo *alvo = NULL;
            for (size_t i = 0; i < c.tamanho; i++) if (c.itens[i].id == id) { alvo = &c.itens[i]; break; }
            if (!alvo) { fprintf(stderr, "id nao encontrado\n"); rc = 1; }
            else if (alvo->status == NAO_INICIADO && novo_status == -1) { fprintf(stderr, "informe se esta jogando (1) ou se finalizou (2)\n"); rc = 1; }
            else if (alvo->status != NAO_INICIADO && novo_status != -1) { fprintf(stderr, "status so pode ser definido para jogo nao iniciado\n"); rc = 2; }
            else { Jogo atualizado = *alvo; atualizado.minha_nota = nota; atualizado.avaliado = 1; if (novo_status != -1) atualizado.status = (StatusJogo)novo_status;
                if (!catalogo_atualizar(&c, id, &atualizado, erro, sizeof erro) || !catalogo_salvar(&c, argv[1], erro, sizeof erro)) { fprintf(stderr, "Erro: %s\n", erro); rc = 1; }
                else puts("{\"ok\":true}");
            }
        }
    }
    else if (!strcmp(argv[2], "unrate") && argc == 4)
    {
        int id;
        if (!ler_int(argv[3], &id)) { fprintf(stderr, "id invalido\n"); rc = 2; }
        else {
            Jogo *alvo = NULL;
            for (size_t i = 0; i < c.tamanho; i++) if (c.itens[i].id == id) { alvo = &c.itens[i]; break; }
            if (!alvo) { fprintf(stderr, "id nao encontrado\n"); rc = 1; }
            else { Jogo atualizado = *alvo; atualizado.minha_nota = 0; atualizado.avaliado = 0;
                if (!catalogo_atualizar(&c, id, &atualizado, erro, sizeof erro) || !catalogo_salvar(&c, argv[1], erro, sizeof erro)) { fprintf(stderr, "Erro: %s\n", erro); rc = 1; }
                else puts("{\"ok\":true}");
            }
        }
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
