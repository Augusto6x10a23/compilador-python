/*
 * erros.c
 * Tabela de erros: um vetor de struct Erro preenchido por todas as fases.
 */
#include <stdio.h>
#include "erros.h"

Erro erros[MAX_ERROS];
int  num_erros = 0;

void registrar_erro(const char *fase, int linha, int coluna,
                    const char *lexema, int tam, const char *mensagem) {
    if (num_erros >= MAX_ERROS)
        return;                                   /* tabela cheia: descarta */
    erros[num_erros].fase   = fase;
    erros[num_erros].linha  = linha;
    erros[num_erros].coluna = coluna;
    /* snprintf copia com limite e sempre fecha com '\0' */
    snprintf(erros[num_erros].mensagem, MAX_MENSAGEM, "%s", mensagem);
    copiar_lexema(erros[num_erros].lexema, lexema, tam);
    num_erros++;
}

void imprimir_erros(void) {
    printf("\n=== TABELA DE ERROS (%d) ===\n", num_erros);
    if (num_erros == 0) {
        printf("nenhum erro encontrado\n");
        return;
    }
    printf("%-10s %-6s %-7s %-15s %s\n", "FASE", "LINHA", "COLUNA", "TRECHO", "MENSAGEM");
    for (int i = 0; i < num_erros; i++)
        printf("%-10s %-6d %-7d %-15s %s\n",
               erros[i].fase, erros[i].linha, erros[i].coluna,
               erros[i].lexema, erros[i].mensagem);
}
