#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int *dados;
    int capacidade;
    int inicio;    // índice de onde sai
    int tamanho;   // o fim é calculado: (inicio + tamanho) % capacidade
} FilaCircular;

void fila_inicializar(FilaCircular *f, int capacidade) {
    f->dados = malloc(capacidade * sizeof(int));
    if (f->dados == NULL) {
        fprintf(stderr, "Erro: sem memória\n");
        exit(EXIT_FAILURE);
    }
    f->capacidade = capacidade;
    f->inicio = 0;
    f->tamanho = 0;
}

static int fila_cheia(const FilaCircular *f) { return f->tamanho == f->capacidade; }
static int fila_vazia(const FilaCircular *f) { return f->tamanho == 0; }

/* O(1) — retorna 0 se estiver cheia */
int fila_enfileirar(FilaCircular *f, int dado) {
    if (fila_cheia(f))
        return 0;

    int fim = (f->inicio + f->tamanho) % f->capacidade;  // dá a volta
    f->dados[fim] = dado;
    f->tamanho++;
    return 1;
}

/* O(1) — retorna 0 se estiver vazia */
int fila_desenfileirar(FilaCircular *f, int *saida) {
    if (fila_vazia(f))
        return 0;

    *saida = f->dados[f->inicio];
    f->dados[f->inicio] = 0;   // opcional: facilita debug
    f->inicio = (f->inicio + 1) % f->capacidade;         // dá a volta
    f->tamanho--;
    return 1;
}

void fila_destruir(FilaCircular *f) {
    free(f->dados);
    f->dados = NULL;
}

int main(void) {
    FilaCircular f;
    fila_inicializar(&f, 4);   // pequena de propósito, para ver a "volta"

    fila_enfileirar(&f, 10);
    fila_enfileirar(&f, 20);
    fila_enfileirar(&f, 30);
    fila_enfileirar(&f, 40);   // 4/4 → cheia

    printf("Fila cheia? %s\n", fila_cheia(&f) ? "sim" : "não");
    printf("Inserir 50 na fila cheia: %s\n",
           fila_enfileirar(&f, 50) ? "ok" : "falhou (correto)");

    int valor;
    fila_desenfileirar(&f, &valor);   // sai 10 → inicio vira 1
    fila_desenfileirar(&f, &valor);   // sai 20 → inicio vira 2
    printf("Saíram: 10 e 20\n");

    fila_enfileirar(&f, 50);   // fim = (2+2)%4 = 0 → VOLTOU AO COMEÇO do array!
    fila_enfileirar(&f, 60);   // fim = (2+3)%4 = 1

    printf("Conteúdo (frente -> fim): ");
    while (fila_desenfileirar(&f, &valor))
        printf("%d ", valor);           // 30 40 50 60 — ordem preservada!
    printf("\n");

    fila_destruir(&f);
    return 0;
}