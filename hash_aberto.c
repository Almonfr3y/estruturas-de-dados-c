#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Helpers                                                            */
/* ------------------------------------------------------------------ */

// djb2 — função hash clássica para strings
static unsigned long hash_djb2(const char *str) {
    unsigned long h = 5381;
    int c;
    while ((c = (unsigned char)*str++))
        h = ((h << 5) + h) + c;   // h * 33 + c
    return h;
}

// strdup não é padrão ISO C — escrevemos a nossa
static char *copiar_string(const char *s) {
    char *copia = malloc(strlen(s) + 1);
    if (copia == NULL) {
        fprintf(stderr, "Erro: sem memória\n");
        exit(EXIT_FAILURE);
    }
    strcpy(copia, s);
    return copia;
}

/* ------------------------------------------------------------------ */
/* Tabela hash com encadeamento separado (hashing aberto)             */
/* ------------------------------------------------------------------ */

typedef struct No {
    char *chave;           // a tabela é dona da chave (faz cópia própria)
    int valor;
    struct No *proximo;    // lista encadeada do balde
} No;

typedef struct {
    No **baldes;           // array de ponteiros para listas
    int capacidade;
    int tamanho;
} TabelaHash;

#define FATOR_CARGA_MAX 0.75

void tabela_inicializar(TabelaHash *t, int capacidade) {
    t->capacidade = capacidade;
    t->tamanho = 0;
    t->baldes = calloc(capacidade, sizeof(No *));  // calloc zera → tudo NULL
    if (t->baldes == NULL) {
        fprintf(stderr, "Erro: sem memória\n");
        exit(EXIT_FAILURE);
    }
}

static int indice_da(const TabelaHash *t, const char *chave) {
    return (int)(hash_djb2(chave) % (unsigned long)t->capacidade);
}

/* Retorna 1 se encontrou (valor em *saida), 0 caso contrário.
   Em C, o "KeyError" do Python vira código de retorno + ponteiro de saída. */
int tabela_buscar(const TabelaHash *t, const char *chave, int *saida) {
    int i = indice_da(t, chave);
    for (No *no = t->baldes[i]; no != NULL; no = no->proximo) {
        if (strcmp(no->chave, chave) == 0) {
            *saida = no->valor;
            return 1;
        }
    }
    return 0;
}

static void redimensionar(TabelaHash *t) {
    int nova_cap = t->capacidade * 2;
    No **novos = calloc(nova_cap, sizeof(No *));
    if (novos == NULL) {
        fprintf(stderr, "Erro: sem memória\n");
        exit(EXIT_FAILURE);
    }

    // Religa cada nó no novo array — sem malloc/free, só religa ponteiros
    for (int i = 0; i < t->capacidade; i++) {
        No *no = t->baldes[i];
        while (no != NULL) {
            No *proximo = no->proximo;   // guarda antes de religar
            int j = (int)(hash_djb2(no->chave) % (unsigned long)nova_cap);
            no->proximo = novos[j];
            novos[j] = no;
            no = proximo;
        }
    }
    free(t->baldes);
    t->baldes = novos;
    t->capacidade = nova_cap;
}

void tabela_inserir(TabelaHash *t, const char *chave, int valor) {
    // Antecipa o redimensionamento (como no Python: tamanho + 1)
    if ((double)(t->tamanho + 1) / t->capacidade > FATOR_CARGA_MAX)
        redimensionar(t);

    int i = indice_da(t, chave);

    // 1) A chave já existe? → atualiza
    for (No *no = t->baldes[i]; no != NULL; no = no->proximo) {
        if (strcmp(no->chave, chave) == 0) {
            no->valor = valor;
            return;
        }
    }

    // 2) Não existe → insere no INÍCIO da lista (O(1))
    No *novo = malloc(sizeof(No));
    if (novo == NULL) {
        fprintf(stderr, "Erro: sem memória\n");
        exit(EXIT_FAILURE);
    }
    novo->chave   = copiar_string(chave);
    novo->valor   = valor;
    novo->proximo = t->baldes[i];
    t->baldes[i]  = novo;
    t->tamanho++;
}

/* Retorna 1 se removeu, 0 se a chave não existia */
int tabela_remover(TabelaHash *t, const char *chave) {
    int i = indice_da(t, chave);
    No *anterior = NULL;
    No *atual    = t->baldes[i];

    while (atual != NULL) {
        if (strcmp(atual->chave, chave) == 0) {
            if (anterior == NULL)
                t->baldes[i] = atual->proximo;  // era o primeiro da lista
            else
                anterior->proximo = atual->proximo;
            free(atual->chave);   // libera a cópia da chave
            free(atual);
            t->tamanho--;
            return 1;
        }
        anterior = atual;
        atual    = atual->proximo;
    }
    return 0;
}

void tabela_destruir(TabelaHash *t) {
    for (int i = 0; i < t->capacidade; i++) {
        No *no = t->baldes[i];
        while (no != NULL) {
            No *proximo = no->proximo;
            free(no->chave);
            free(no);
            no = proximo;
        }
    }
    free(t->baldes);
}

void tabela_mostrar(const TabelaHash *t) {
    for (int i = 0; i < t->capacidade; i++) {
        printf("[%d] ", i);
        for (No *no = t->baldes[i]; no != NULL; no = no->proximo)
            printf("(%s=%d) -> ", no->chave, no->valor);
        printf("NULL\n");
    }
}

/* ------------------------------------------------------------------ */
/* Demonstração                                                       */
/* ------------------------------------------------------------------ */

int main(void) {
    TabelaHash t;
    tabela_inicializar(&t, 4);

    tabela_inserir(&t, "Ana", 20);
    tabela_inserir(&t, "Bob", 25);
    tabela_inserir(&t, "Eva", 30);
    tabela_inserir(&t, "Kai", 35);   // 4º elemento → dispara redimensionar()

    printf("Após inserir 4 (capacidade agora: %d):\n", t.capacidade);
    tabela_mostrar(&t);

    int valor;
    if (tabela_buscar(&t, "Bob", &valor))
        printf("\nBusca: Bob -> %d\n", valor);

    tabela_inserir(&t, "Bob", 26);            // existente → atualiza
    tabela_buscar(&t, "Bob", &valor);
    printf("Atualização: Bob -> %d\n", valor);

    tabela_remover(&t, "Ana");
    printf("Remoção: Ana %s\n",
           tabela_buscar(&t, "Ana", &valor) ? "ainda existe (erro!)" : "removida");

    printf("\nEstado final:\n");
    tabela_mostrar(&t);

    tabela_destruir(&t);
    return 0;
}