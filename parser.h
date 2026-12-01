/*
 * parser.h
 * Analisador sintatico por descida recursiva.
 */
#ifndef PARSER_H
#define PARSER_H

#include "ast.h"

/* Le a tabela de tokens, monta a AST e declara os nomes na tabela de
 * simbolos. Os erros sintaticos vao para a tabela de erros. */
No *analisar_sintatico(void);

#endif
