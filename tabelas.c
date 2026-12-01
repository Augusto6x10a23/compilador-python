/*
 * tabelas.c
 * As tabelas do compilador (tokens e erros),
 * as funcoes que as preenchem e as que as imprimem.
 */
#include <stdio.h>
#include <string.h>
#include "compilador.h"

/* Nomes dos tipos de token, na mesma ordem do enum TipoToken */
const char *nome_token[] = {
    "PALAVRA_RESERVADA", "IDENTIFICADOR", "INTEIRO", "REAL", "STRING",
    "OP_ARITMETICO", "OP_RELACIONAL", "ATRIBUICAO", "DELIMITADOR",
    "NEWLINE", "INDENT", "DEDENT"
};

Token tokens[MAX_TOKENS];
int   num_tokens = 0;

Erro  erros[MAX_ERROS];
int   num_erros = 0;

/* Copia ate MAX_LEXEMA-1 caracteres e fecha com '\0'.
 * Devolve 1 se precisou cortar, 0 caso contrario. */
int copiar_lexema(char destino[], const char *origem, int tam) {
    int cortou = 0;
    if (tam > MAX_LEXEMA - 1) {
        tam = MAX_LEXEMA - 1;
        cortou = 1;
    }
    for (int i = 0; i < tam; i++)
        destino[i] = origem[i];
    destino[tam] = '\0';
    return cortou;
}

void registrar_erro(const char *fase, int linha, int coluna,
                    const char *lexema, int tam, const char *mensagem) {
    if (num_erros >= MAX_ERROS)
        return;                                   /* tabela cheia: descarta */
    erros[num_erros].fase     = fase;
    erros[num_erros].linha    = linha;
    erros[num_erros].coluna   = coluna;
    erros[num_erros].mensagem = mensagem;
    copiar_lexema(erros[num_erros].lexema, lexema, tam);
    num_erros++;
}

void imprimir_tokens(void) {
    printf("=== TABELA DE TOKENS (%d) ===\n", num_tokens);
    printf("%-20s %-20s %-6s %s\n", "LEXEMA", "TOKEN", "LINHA", "COLUNA");
    for (int i = 0; i < num_tokens; i++)
        printf("%-20s %-20s %-6d %d\n",
               tokens[i].lexema, nome_token[tokens[i].tipo],
               tokens[i].linha, tokens[i].coluna);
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
