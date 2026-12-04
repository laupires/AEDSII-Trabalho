// Implementação Arvore B+
#include <stdio.h>
#include <stdlib.h>
#include "funcionarios.h"
#include "arvoreb_mais.h"

#define ORDEM 4
#define MAX_CHAVES (ORDEM - 1)

typedef struct {
    int folha, n;
    int chave[ORDEM], rrn[ORDEM];
    int filho[ORDEM + 1];
    int prox;
} NoBMais;

static void erro_indice(void) {
    fprintf(stderr, "Erro de leitura ou escrita do indice B+.\n");
    exit(EXIT_FAILURE);
}

static NoBMais novo_no(int folha) {
    NoBMais no = {0};
    no.folha = folha;
    no.prox = -1;
    return no;
}

static NoBMais ler_no(FILE *f, int id) {
    NoBMais no;
    if (fseek(f, sizeof(int) + (long)id * sizeof(no), SEEK_SET) ||
        fread(&no, sizeof(no), 1, f) != 1) erro_indice();
    return no;
}

static void gravar_no(FILE *f, int id, NoBMais no) {
    if (fseek(f, sizeof(int) + (long)id * sizeof(no), SEEK_SET) ||
        fwrite(&no, sizeof(no), 1, f) != 1) erro_indice();
}

static int adicionar_no(FILE *f, NoBMais no) {
    if (fseek(f, 0, SEEK_END)) erro_indice();
    long pos = ftell(f);
    if (pos < (long)sizeof(int)) erro_indice();
    int id = (int)((pos - sizeof(int)) / sizeof(no));
    if (fwrite(&no, sizeof(no), 1, f) != 1) erro_indice();
    return id;
}

static void salvar_raiz(FILE *f, int raiz) {
    if (fseek(f, 0, SEEK_SET) || fwrite(&raiz, sizeof(raiz), 1, f) != 1)
        erro_indice();
}

static int pos_filho(NoBMais no, int chave) {
    int i = 0;
    while (i < no.n && chave >= no.chave[i]) i++;
    return i;
}

static int inserir_rec(FILE *f, int id, int chave, int rrn, int *sep) {
    NoBMais no = ler_no(f, id);
    int i;
    if (no.folha) {
        i = 0;
        while (i < no.n && no.chave[i] < chave) i++;
        if (i < no.n && no.chave[i] == chave) return -1;
        for (int j = no.n; j > i; j--) {
            no.chave[j] = no.chave[j-1];
            no.rrn[j] = no.rrn[j-1];
        }
        no.chave[i] = chave;
        no.rrn[i] = rrn;
    } else {
        i = pos_filho(no, chave);
        int nova_chave;
        int novo = inserir_rec(f, no.filho[i], chave, rrn, &nova_chave);
        if (novo == -1) return -1;
        for (int j = no.n; j > i; j--) {
            no.chave[j] = no.chave[j-1];
            no.filho[j+1] = no.filho[j];
        }
        no.chave[i] = nova_chave;
        no.filho[i+1] = novo;
    }
    no.n++;
    if (no.n <= MAX_CHAVES) {
        gravar_no(f, id, no);
        return -1;
    }
    int meio = no.n / 2;
    NoBMais direita = novo_no(no.folha);
    *sep = no.chave[meio];
    if (no.folha) {
        direita.n = no.n - meio;
        for (int j = 0; j < direita.n; j++) {
            direita.chave[j] = no.chave[meio+j];
            direita.rrn[j] = no.rrn[meio+j];
        }
        direita.prox = no.prox;
    } else {
        direita.n = no.n - meio - 1;
        for (int j = 0; j < direita.n; j++)
            direita.chave[j] = no.chave[meio+1+j];
        for (int j = 0; j <= direita.n; j++)
            direita.filho[j] = no.filho[meio+1+j];
    }
    no.n = meio;
    int novo = adicionar_no(f, direita);
    if (no.folha) no.prox = novo;
    gravar_no(f, id, no);
    return novo;
}

static void inserir(FILE *f, int *raiz, int chave, int rrn) {
    int sep;
    int novo = inserir_rec(f, *raiz, chave, rrn, &sep);
    if (novo != -1) {
        NoBMais r = novo_no(0);
        r.n = 1;
        r.chave[0] = sep;
        r.filho[0] = *raiz;
        r.filho[1] = novo;
        *raiz = adicionar_no(f, r);
        salvar_raiz(f, *raiz);
    }
}

static int buscar(FILE *f, int raiz, int chave) {
    NoBMais no = ler_no(f, raiz);
    while (!no.folha)
        no = ler_no(f, no.filho[pos_filho(no, chave)]);
    for (int i = 0; i < no.n; i++)
        if (no.chave[i] == chave) return no.rrn[i];
    return -1;
}

static void imprimir(FILE *f, int id, int nivel) {
    NoBMais no = ler_no(f, id);
    printf("%*s%s [", nivel*4, "", no.folha ? "Folha" : "Interno");
    for (int i = 0; i < no.n; i++)
        printf("%s%d", i ? " " : "", no.chave[i]);
    printf("]\n");
    if (!no.folha)
        for (int i = 0; i <= no.n; i++)
            imprimir(f, no.filho[i], nivel+1);
}

static void listar(FILE *f, int raiz) {
    NoBMais no = ler_no(f, raiz);
    while (!no.folha) no = ler_no(f, no.filho[0]);
    while (1) {
        printf("[");
        for (int i = 0; i < no.n; i++)
            printf("%s%d", i ? " " : "", no.chave[i]);
        printf("]");
        if (no.prox == -1) break;
        printf(" -> ");
        no = ler_no(f, no.prox);
    }
    printf("\n");
}
