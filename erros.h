/*
 * erros.h
 * Tabela de erros, compartilhada pelas tres fases.
 */
#ifndef ERROS_H
#define ERROS_H

#include "comum.h"

typedef struct {
    const char *fase;                   /* "LEXICO", "SINTATICO", "SEMANTICO" */
    int         linha;
    int         coluna;
    char        lexema[MAX_LEXEMA];     /* trecho que causou o erro          */
    char        mensagem[MAX_MENSAGEM]; /* copiada: o semantico monta textos */
} Erro;

extern Erro erros[];
extern int  num_erros;

void registrar_erro(const char *fase, int linha, int coluna,
                    const char *lexema, int tam, const char *mensagem);
void imprimir_erros(void);

#endif
