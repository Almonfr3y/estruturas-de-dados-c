#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned long hash_djb2(const char *str) {
    unsigned long h = 5381;
    int c;
    while ((c = (unsigned char)*str++))
        h = ((h << 5) + h) + c;
    return h;
}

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
/* Tabela hash com endereçamento aberto + sondagem linear             */
/* (hashing fechado)                                                  */
/* ------------------------------------------------------------------ */

typedef enum {
    VAZIO,      // slot nunca ocupado — INTERROMPE a busca
    OCUPADO,
    REMOVIDO    // tombstone — a busca ATRAVESSA ele
} EstadoSlot;

typedef struct {
    char *chave;
    int valor;
    EstadoSlot estado;
} Slot;

typedef struct {
    Slot *slots;
    int capacidade;
    int tamanho;
} TabelaHash;

#define FATOR_CARGA_MAX 0.7

void tabela_inicializar(TabelaHash *t, int capacidade) {
    t->capacidade = capacidade;
    t->tamanho = 0;
    // calloc zera tudo: chave = NULL, estado = 0 = VAZIO
    t->slots = calloc(capacidade, sizeof(Slot));
    if (t->slots == NULL) {
        fprintf(stderr, "Erro: sem memória\n");
        exit(EXIT_FAILURE);
    }
}

static int sondar(const TabelaHash *t, const char *chave, int tentativa) {
    // Sondagem linear: (hash + tentativa) % capacidade
    return (int)((hash_djb2(chave) + (unsigned long)tentativa)
                 % (unsigned long)t->capacidade);
}

int tabela_buscar(const TabelaHash *t, const char *chave, int *saida) {
    for (int tentativa = 0; tentativa < t->capacidade; tentativa++) {
        Slot *slot = &t->slots[sondar(t, chave, tentativa)];

        if (slot->estado == VAZIO)
            return 0;   // slot nunca usado → cadeia acabou → não existe

        if (slot->estado == OCUPADO && strcmp(slot->chave, chave) == 0) {
            *saida = slot->valor;
            return 1;
        }
        // REMOVIDO → continua sondando (é para isso que o tombstone existe)
    }
    return 0;
}

static void redimensionar(TabelaHash *t) {
    int nova_cap = t->capacidade * 2;
    Slot *novos = calloc(nova_cap, sizeof(Slot));  // tudo VAZIO
    if (novos == NULL) {
        fprintf(stderr, "Erro: sem memória\n");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < t->capacidade; i++) {
        Slot *slot = &t->slots[i];

        if (slot->estado == REMOVIDO) {
            free(slot->chave);       // tombstones morrem no redimensionamento
            continue;
        }
        if (slot->estado != OCUPADO)
            continue;

        // Reinsere no novo array — sondagem simples, pois não há REMOVIDOS
        for (int tentativa = 0; ; tentativa++) {
            int j = (int)((hash_djb2(slot->chave) + (unsigned long)tentativa)
                          % (unsigned long)nova_cap);
            if (novos[j].estado == VAZIO) {
                novos[j] = *slot;    // transfere o slot (herda a chave)
                break;
            }
        }
    }
    free(t->slots);      // libera só o array; as chaves agora vivem em novos
    t->slots = novos;
    t->capacidade = nova_cap;
}

int tabela_inserir(TabelaHash *t, const char *chave, int valor) {
    if ((double)(t->tamanho + 1) / t->capacidade > FATOR_CARGA_MAX)
        redimensionar(t);

    int primeiro_removido = -1;

    for (int tentativa = 0; tentativa < t->capacidade; tentativa++) {
        int i = sondar(t, chave, tentativa);
        Slot *slot = &t->slots[i];

        if (slot->estado == VAZIO) {
            /* A cadeia terminou: a chave com certeza não existe.
               Insere no primeiro REMOVIDO visto (reaproveita o tombstone),
               ou aqui mesmo se não houve nenhum. */
            Slot *alvo = (primeiro_removido != -1)
                             ? &t->slots[primeiro_removido]
                             : slot;
            free(alvo->chave);       // free(NULL) é seguro
            alvo->chave  = copiar_string(chave);
            alvo->valor  = valor;
            alvo->estado = OCUPADO;
            t->tamanho++;
            return 1;
        }

        if (slot->estado == REMOVIDO) {
            /* Guarda a posição, mas NÃO insere ainda: a chave pode
               existir mais adiante na cadeia. Inserir aqui cegamente
               criaria um duplicado! */
            if (primeiro_removido == -1)
                primeiro_removido = i;
            continue;
        }

        // OCUPADO
        if (strcmp(slot->chave, chave) == 0) {   // já existe → atualiza
            slot->valor = valor;
            return 1;
        }
    }
    return 0;   // tabela cheia (não deve ocorrer com o redimensionamento)
}

int tabela_remover(TabelaHash *t, const char *chave) {
    for (int tentativa = 0; tentativa < t->capacidade; tentativa++) {
        int i = sondar(t, chave, tentativa);
        Slot *slot = &t->slots[i];

        if (slot->estado == VAZIO)
            return 0;

        if (slot->estado == OCUPADO && strcmp(slot->chave, chave) == 0) {
            free(slot->chave);
            slot->chave  = NULL;
            slot->estado = REMOVIDO;   // tombstone!
            t->tamanho--;
            return 1;
        }
    }
    return 0;
}

void tabela_destruir(TabelaHash *t) {
    for (int i = 0; i < t->capacidade; i++)
        free(t->slots[i].chave);   // free(NULL) é seguro
    free(t->slots);
}

void tabela_mostrar(const TabelaHash *t) {
    for (int i = 0; i < t->capacidade; i++) {
        Slot *s = &t->slots[i];
        printf("slot %d: ", i);
        if (s->estado == VAZIO)
            printf("(vazio)\n");
        else if (s->estado == REMOVIDO)
            printf("(tombstone)\n");
        else
            printf("%s=%d\n", s->chave, s->valor);
    }
}

/* ------------------------------------------------------------------ */
/* Demonstração                                                       */
/* ------------------------------------------------------------------ */

int main(void) {
    TabelaHash t;
    tabela_inicializar(&t, 4);

    tabela_inserir(&t, "A", 1);
    tabela_inserir(&t, "B", 2);   // pode colidir com "A" → cai no próximo slot
    tabela_inserir(&t, "C", 3);

    printf("Tabela inicial:\n");
    tabela_mostrar(&t);

    printf("\nRemovendo 'A' (vira tombstone):\n");
    tabela_remover(&t, "A");
    tabela_mostrar(&t);

    int valor;
    // A busca por 'B' precisa ATRAVESSAR o tombstone:
    if (tabela_buscar(&t, "B", &valor))
        printf("\nBusca: B -> %d (encontrado através do tombstone)\n", valor);
    else
        printf("\nERRO: B não encontrado!\n");

    // Reinserir 'A' reaproveita o slot do tombstone
    tabela_inserir(&t, "A", 111);
    printf("\nApós reinserir 'A':\n");
    tabela_mostrar(&t);

    tabela_destruir(&t);
    return 0;
}