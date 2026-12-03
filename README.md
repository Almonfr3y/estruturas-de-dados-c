# Estruturas de dados em C

Implementações de estruturas de dados clássicas em C, feitas na disciplina de Estruturas de Dados (Engenharia de Software, UVV).

| Arquivo | Estrutura |
| --- | --- |
| `fila.c` | Fila encadeada (lista ligada com ponteiros de início e fim) |
| `fila_circular.c` | Fila circular sobre vetor alocado dinamicamente |
| `hash_aberto.c` | Tabela hash com endereçamento aberto (função djb2) |
| `hash_fechado.c` | Tabela hash com encadeamento separado (função djb2) |

Cada arquivo é independente e tem um `main` que demonstra as operações.

## Como compilar e rodar

```bash
gcc -Wall -o fila fila.c
./fila
```
