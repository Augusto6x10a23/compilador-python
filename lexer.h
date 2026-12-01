/*
 * lexer.h
 * Analisador lexico: tipos de token e a tabela de tokens.
 */
#ifndef LEXER_H
#define LEXER_H

#include "comum.h"

typedef enum {
    T_RESERVADA, T_IDENT, T_INTEIRO, T_REAL, T_STRING,
    T_OP_ARIT, T_OP_REL, T_ATRIB, T_DELIM,
    T_NEWLINE, T_INDENT, T_DEDENT, T_EOF
} TipoToken;

typedef struct {
    TipoToken tipo;
    char      lexema[MAX_LEXEMA];
    int       linha;
    int       coluna;
} Token;

extern const char *nome_token[];
extern Token       tokens[];
extern int         num_tokens;

/* Le o arquivo, preenche a tabela de tokens, a tabela de erros e a
 * tabela de simbolos inicial. Devolve 0 = ok, 1 = nao leu o arquivo. */
int  analisar_lexico(const char *caminho);
void imprimir_tokens(void);

#endif
