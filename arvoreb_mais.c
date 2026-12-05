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

static int menor_chave(FILE *f, int id) {
    NoBMais no = ler_no(f, id);
    while (!no.folha) no = ler_no(f, no.filho[0]);
    return no.chave[0];
}

static void atualizar_separadores(FILE *f, NoBMais *no) {
    if (!no->folha)
        for (int i = 0; i < no->n; i++)
            no->chave[i] = menor_chave(f, no->filho[i+1]);
}

static void equilibrar(FILE *f, NoBMais *pai, int pos) {
    int e = pos > 0 ? pos-1 : pos;
    int d = e+1;
    int idE = pai->filho[e], idD = pai->filho[d];
    NoBMais a = ler_no(f, idE), b = ler_no(f, idD);
    int total = a.n + b.n + (a.folha ? 0 : 1);
    int juntar = total <= MAX_CHAVES;
    if (a.folha) {
        int ch[2*ORDEM], rr[2*ORDEM];
        for (int i = 0; i < a.n; i++) {
            ch[i] = a.chave[i]; rr[i] = a.rrn[i];
        }
        for (int i = 0; i < b.n; i++) {
            ch[a.n+i] = b.chave[i]; rr[a.n+i] = b.rrn[i];
        }
        a.n = juntar ? total : total/2;
        for (int i = 0; i < a.n; i++) {
            a.chave[i] = ch[i]; a.rrn[i] = rr[i];
        }
        if (juntar) a.prox = b.prox;
        else {
            b.n = total-a.n;
            for (int i = 0; i < b.n; i++) {
                b.chave[i] = ch[a.n+i]; b.rrn[i] = rr[a.n+i];
            }
        }
    } else {
        int filhos[2*(ORDEM+1)];
        for (int i = 0; i <= a.n; i++) filhos[i] = a.filho[i];
        for (int i = 0; i <= b.n; i++) filhos[a.n+1+i] = b.filho[i];
        a.n = juntar ? total : (total+1)/2-1;
        for (int i = 0; i <= a.n; i++) a.filho[i] = filhos[i];
        atualizar_separadores(f, &a);
        if (!juntar) {
            b.n = total-a.n-1;
            for (int i = 0; i <= b.n; i++) b.filho[i] = filhos[a.n+1+i];
            atualizar_separadores(f, &b);
        }
    }
    gravar_no(f, idE, a);
    if (juntar) {
        for (int i = d; i < pai->n; i++) pai->filho[i] = pai->filho[i+1];
        pai->n--;
    } else gravar_no(f, idD, b);
}
/* =====================================================
    REMOÇÃO DE CHAVES E ATUALIZAÇÃO DA RAIZ
   ===================================================== */
static int remover_rec(FILE *f, int id, int chave, int *removida) {
    NoBMais no = ler_no(f, id);
    int i;

    if (no.folha) {
        for (i = 0; i < no.n && no.chave[i] != chave; i++);
        if (i == no.n) return 0;

        for (; i < no.n - 1; i++) {
            no.chave[i] = no.chave[i+1];
            no.rrn[i] = no.rrn[i+1];
        }
        no.n--;
        *removida = 1;
        gravar_no(f, id, no);
        return no.n < 2;
    }

    i = pos_filho(no, chave);
    int subfluxo = remover_rec(f, no.filho[i], chave, removida);

    if (!*removida) return 0;

    if (subfluxo) equilibrar(f, &no, i);

    atualizar_separadores(f, &no);
    gravar_no(f, id, no);

    return no.n < 1;
}

static int remover(FILE *f, int *raiz, int chave) {
    int removida = 0;

    remover_rec(f, *raiz, chave, &removida);

    if (!removida) return 0;

    NoBMais no = ler_no(f, *raiz);

    if (!no.folha && no.n == 0) {
        *raiz = no.filho[0];
        salvar_raiz(f, *raiz);
    }

    return 1;
}

void executar_arvoreb_mais(FILE *arq, int nFunc) {
    FILE *f;
    int raiz, op, cod;

    if (arq == NULL || nFunc <= 0) {
        printf("\nBase de funcionarios indisponivel.\n");
        return;
    }

    f = fopen("IndiceArvoreBMais.dat", "wb+");

    if (f == NULL) {
        printf("Erro ao criar o indice B+.\n");
        return;
    }

    salvar_raiz(f, -1);

    raiz = adicionar_no(f, novo_no(1));

    salvar_raiz(f, raiz);

    for (int rrn = 0; rrn < nFunc; rrn++) {

        if (fseek(arq, (long)rrn * tamanho_registro(), SEEK_SET) != 0) {
            printf("Erro ao acessar a base.\n");
            fclose(f);
            return;
        }

        TFunc *func = le_funcionario(arq);

        if (func == NULL) {
            printf("Erro ao ler funcionario.\n");
            fclose(f);
            return;
        }

        inserir(f, &raiz, func->cod, rrn);

        free(func);
    }

    printf("\nArvore B+ criada!\n");

    imprimir(f, raiz, 0);
    listar(f, raiz);

    while (1) {

        printf("\n1 - Buscar funcionario\n");
        printf("2 - Imprimir arvore\n");
        printf("3 - Listar folhas\n");
        printf("4 - Remover chave do indice\n");
        printf("0 - Voltar\n");
        printf("Opcao: ");

        if (scanf("%d", &op) != 1 || op == 0)
            break;

        if (op == 2) {

            imprimir(f, raiz, 0);

        } else if (op == 3) {

            listar(f, raiz);

        } else if (op == 1 || op == 4) {

            printf("Codigo: ");

            if (scanf("%d", &cod) != 1)
                break;

            if (op == 4) {

                if (remover(f, &raiz, cod))
                    printf("Chave removida do indice.\n");
                else
                    printf("Chave nao encontrada.\n");

            } else {

                int rrn = buscar(f, raiz, cod);

                if (rrn == -1) {

                    printf("Funcionario nao encontrado.\n");

                } else if (fseek(arq, (long)rrn * tamanho_registro(), SEEK_SET) == 0) {

                    TFunc *func = le_funcionario(arq);

                    if (func != NULL) {
                        imprime_funcionario(func);
                        free(func);
                    } else {
                        printf("Erro ao ler funcionario.\n");
                    }

                } else {

                    printf("Erro ao acessar a base.\n");

                }
            }

        } else {

            printf("Opcao invalida.\n");

        }
    }

    fclose(f);
}
