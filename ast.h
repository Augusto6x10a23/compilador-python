/*
 * ast.h
 * Arvore sintatica abstrata (AST).
 * Cada no aponta para o primeiro filho e para o proximo irmao.
 */
#ifndef AST_H
#define AST_H

#include "comum.h"

typedef enum {
    N_PROGRAMA, N_BLOCO,
    N_IF, N_ELIF, N_ELSE, N_WHILE, N_DEF, N_PARAMETROS,
    N_RETURN, N_PASS, N_BREAK, N_CONTINUE,
    N_ATRIBUICAO, N_EXPRESSAO,
    N_OP_BINARIA, N_OP_UNARIA, N_CHAMADA, N_ARGUMENTOS,
    N_NOME, N_INTEIRO, N_REAL, N_STRING, N_CONSTANTE,
    N_DECLARACAO, N_TIPO, N_FOR
} TipoNo;

typedef struct No {
    TipoNo     tipo;
    char       texto[MAX_LEXEMA];     /* nome, valor ou operador      */
    int        linha;
    int        coluna;
    struct No *filho;                 /* primeiro filho               */
    struct No *irmao;                 /* proximo irmao                */
} No;

No  *novo_no(TipoNo tipo, const char *texto, int linha, int coluna);
void adicionar_filho(No *pai, No *filho);
void imprimir_ast(No *no, int nivel);
void liberar_ast(No *no);

#endif
