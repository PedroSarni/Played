#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAX 20000
#define M 1009

typedef struct {
    int id, ano;
    char nome[80], genero[40], plataforma[40];
    double nota, horas;
} Jogo;

typedef struct No {
    int id, pos;
    struct No *prox;
} No;

Jogo v[MAX];
int n = 0;
No *h[M];

int cmpid(const void *a, const void *b) {
    const Jogo *x = a, *y = b;
    return (x->id > y->id) - (x->id < y->id);
}

int cmpnota(const void *a, const void *b) {
    const Jogo *x = a, *y = b;
    if (x->nota < y->nota)
        return -1;
    if (x->nota > y->nota)
        return 1;
    return (x->id > y->id) - (x->id < y->id);
}

int seq(int id) {
    for (int i = 0; i < n; i++)
        if (v[i].id == id)
            return i;
    return -1;
}

int bin(Jogo *a, int id) {
    int l = 0, r = n - 1;
    while (l <= r)
    {
        int m = l + (r - l) / 2;
        if (a[m].id == id)
            return m;
        if (a[m].id < id)
            l = m + 1;
        else
            r = m - 1;
    }
    return -1;
}

int salto(Jogo *a, int id) {
    int p = 1;
    while (p * p < n)
        p++;
    int i = 0;
    while (i < n)
    {
        int f = i + p < n ? i + p : n;
        if (a[f - 1].id >= id)
        {
            while (i < f && a[i].id <= id)
            {
                if (a[i].id == id)
                    return i;
                i++;
            }
            return -1;
        }
        i = f;
    }
    return -1;
}

int hb(int id) {
    for (No *p = h[(unsigned)id % M]; p; p = p->prox)
        if (p->id == id)
            return p->pos;
    return -1;
}

int hbuild(void) {
    for (int i = 0; i < M; i++)
    {
        No *p = h[i];
        while (p)
        {
            No *q = p->prox;
            free(p);
            p = q;
        }
        h[i] = NULL;
    }
    for (int i = 0; i < n; i++)
    {
        No *p = malloc(sizeof *p);
        if (!p)
            return 0;
        p->id = v[i].id;
        p->pos = i;
        unsigned k = (unsigned)p->id % M;
        p->prox = h[k];
        h[k] = p;
    }
    return 1;
}

void sift(Jogo *a, int r, int z) {
    for (;;)
    {
        int f = 2 * r + 1;
        if (f >= z)
            return;
        if (f + 1 < z && cmpnota(&a[f], &a[f + 1]) < 0)
            f++;
        if (cmpnota(&a[r], &a[f]) >= 0)
            return;
        Jogo t = a[r];
        a[r] = a[f];
        a[f] = t;
        r = f;
    }
}

void heapsort(Jogo *a, int z) {
    for (int i = z / 2 - 1; i >= 0; i--)
        sift(a, i, z);
    for (int f = z - 1; f > 0; f--)
    {
        Jogo t = a[0];
        a[0] = a[f];
        a[f] = t;
        sift(a, 0, f);
    }
}

void merge(Jogo *a, Jogo *t, int l, int r) {
    if (r - l < 2)
        return;
    int m = l + (r - l) / 2;
    merge(a, t, l, m);
    merge(a, t, m, r);
    int i = l, j = m, k = l;
    while (i < m && j < r)
        t[k++] = cmpnota(&a[i], &a[j]) <= 0 ? a[i++] : a[j++];
    while (i < m)
        t[k++] = a[i++];
    while (j < r)
        t[k++] = a[j++];
    for (i = l; i < r; i++)
        a[i] = t[i];
}

void insertion(Jogo *a, int z) {
    for (int i = 1; i < z; i++)
    {
        Jogo x = a[i];
        int j = i;
        while (j && cmpnota(&x, &a[j - 1]) < 0)
        {
            a[j] = a[j - 1];
            j--;
        }
        a[j] = x;
    }
}

int load(char *path) {
    FILE *f = fopen(path, "r");
    if (!f)
        return 0;
    char s[512];
    fgets(s, sizeof s, f);
    while (fgets(s, sizeof s, f) && n < MAX)
    {
        Jogo x = {0};
        if (sscanf(s, "%d,%79[^,],%39[^,],%39[^,],%d,%lf,%lf", &x.id, x.nome, x.genero, x.plataforma, &x.ano, &x.nota, &x.horas) == 7 && seq(x.id) < 0)
            v[n++] = x;
    }
    fclose(f);
    return hbuild();
}

int save(char *path) {
    FILE *f = fopen(path, "w");
    if (!f)
        return 0;
    fprintf(f, "id,nome,genero,plataforma,ano,nota,horas\n");
    for (int i = 0; i < n; i++)
        fprintf(f, "%d,%s,%s,%s,%d,%.2f,%.2f\n", v[i].id, v[i].nome, v[i].genero, v[i].plataforma, v[i].ano, v[i].nota, v[i].horas);
    fclose(f);
    return 1;
}

int main(int c, char **a) {
    if (c < 3 || !load(a[1]))
    {
        puts("Uso: played dados.csv comando");
        return 1;
    }
    char *cmd = a[2];
    if (!strcmp(cmd, "buscar") && c == 5)
    {
        int id = atoi(a[3]), p = -1;
        Jogo o[MAX];
        memcpy(o, v, n * sizeof(Jogo));
        qsort(o, n, sizeof(Jogo), cmpid);
        if (!strcmp(a[4], "sequencial"))
            p = seq(id);
        else if (!strcmp(a[4], "binaria"))
            p = bin(o, id);
        else if (!strcmp(a[4], "salto"))
            p = salto(o, id);
        else if (!strcmp(a[4], "hash"))
            p = hb(id);
        if (p < 0)
            puts("ID nao encontrado");
        else
            printf("%d | %s | nota %.1f\n", v[p].id, v[p].nome, v[p].nota);
    }
    else if (!strcmp(cmd, "listar"))
    {
        for (int i = 0; i < n; i++)
            printf("%d | %s | %s | %s | %d | %.1f | %.1f\n", v[i].id, v[i].nome, v[i].genero, v[i].plataforma, v[i].ano, v[i].nota, v[i].horas);
    }
    else if (!strcmp(cmd, "editar") && c == 6)
    {
        int p = seq(atoi(a[3]));
        if (p < 0)
            puts("ID nao encontrado");
        else
        {
            v[p].nota = atof(a[4]);
            v[p].horas = atof(a[5]);
            save(a[1]);
            puts("Alterado");
        }
    }
    else if (!strcmp(cmd, "remover") && c == 4)
    {
        int p = seq(atoi(a[3]));
        if (p < 0)
            puts("ID nao encontrado");
        else
        {
            for (int i = p; i < n - 1; i++)
                v[i] = v[i + 1];
            n--;
            hbuild();
            save(a[1]);
            puts("Removido");
        }
    }
    else if (!strcmp(cmd, "relatorio") && c == 4)
    {
        Jogo o[MAX], t[MAX];
        memcpy(o, v, n * sizeof(Jogo));
        if (!strcmp(a[3], "insertion"))
            insertion(o, n);
        else if (!strcmp(a[3], "merge"))
            merge(o, t, 0, n);
        else if (!strcmp(a[3], "heap"))
            heapsort(o, n);
        else
            return 1;
        for (int i = 0; i < n; i++)
            printf("%.1f | %d | %s\n", o[i].nota, o[i].id, o[i].nome);
    }
    else if (!strcmp(cmd, "exportar") && c == 4)
        puts(save(a[3]) ? "CSV exportado" : "Erro ao exportar");
    else if (!strcmp(cmd, "adicionar") && c == 10)
    {
        Jogo x = {0};
        x.id = atoi(a[3]);
        snprintf(x.nome, 80, "%s", a[4]);
        snprintf(x.genero, 40, "%s", a[5]);
        snprintf(x.plataforma, 40, "%s", a[6]);
        x.ano = atoi(a[7]);
        x.nota = atof(a[8]);
        x.horas = atof(a[9]);
        if (seq(x.id) >= 0)
            puts("ID duplicado");
        else if (n == MAX)
            puts("Catalogo cheio");
        else
        {
            v[n++] = x;
            hbuild();
            save(a[1]);
            puts("Adicionado");
        }
    }
    else
        puts("Comando invalido");
    return 0;
}
