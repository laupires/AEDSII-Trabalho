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
