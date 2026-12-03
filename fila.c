#include <stdio.h>
#include <stdlib.h>

typedef struct NoFila {
    int dado;
    struct NoFila *proximo;
} NoFila;

typedef struct {
    NoFila *inicio;   // desenfileirar SAI daqui
    NoFila *fim;      // enfileirar ENTRA aqui
    int tamanho;
} Fila;

void fila_inicializar(Fila *f) {
    f->inicio = f->fim = NULL;
    f->tamanho = 0;
}

/* O(1) */
void fila_enfileirar(Fila *f, int dado) {
    NoFila *no = malloc(sizeof(NoFila));
    if (no == NULL) {
        fprintf(stderr, "Erro: sem memória\n");
        exit(EXIT_FAILURE);
    }
    no->dado    = dado;
    no->proximo = NULL;

    if (f->fim != NULL)
        f->fim->proximo = no;   // liga atrás do fim atual
    else
        f->inicio = no;         // fila estava vazia

    f->fim = no;
    f->tamanho++;
}

/* O(1) — retorna 0 se a fila estiver vazia */
int fila_desenfileirar(Fila *f, int *saida) {
    if (f->inicio == NULL)
        return 0;

    NoFila *no = f->inicio;
    *saida = no->dado;
    f->inicio = no->proximo;

    if (f->inicio == NULL)      // a fila esvaziou
        f->fim = NULL;          // senão o 'fim' ficaria apontando para nó liberado!

    free(no);
    f->tamanho--;
    return 1;
}

/* O(1) — olha o primeiro sem remover */
int fila_frente(const Fila *f, int *saida) {
    if (f->inicio == NULL)
        return 0;
    *saida = f->inicio->dado;
    return 1;
}

void fila_destruir(Fila *f) {
    int descarte;
    while (fila_desenfileirar(f, &descarte)) { /* só para liberar os nós */ }
}

int main(void) {
    Fila f;
    fila_inicializar(&f);

    fila_enfileirar(&f, 10);
    fila_enfileirar(&f, 20);
    fila_enfileirar(&f, 30);

    int valor;
    fila_frente(&f, &valor);
    printf("Frente: %d\n", valor);           // 10

    fila_desenfileirar(&f, &valor);
    printf("Desenfileirou: %d\n", valor);    // 10 — FIFO!

    fila_desenfileirar(&f, &valor);
    printf("Desenfileirou: %d\n", valor);    // 20

    fila_enfileirar(&f, 40);
    printf("Tamanho agora: %d\n", f.tamanho); // 2 (30 e 40)

    fila_destruir(&f);
    return 0;
}