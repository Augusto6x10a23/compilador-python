/*
 * semantic.h
 * Analisador semantico: percorre a AST e confere o significado.
 */
#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"

/* Percorre a AST, completa a tabela de simbolos e registra os erros
 * semanticos na tabela de erros. */
void analisar_semantico(No *raiz);

#endif
