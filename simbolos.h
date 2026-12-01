/*
 * simbolos.h
 * Tabela de simbolos implementada como TABELA HASH com encadeamento.
 *
 * Ciclo de vida de um simbolo:
 *   1. o lexico registra cada identificador novo (tabela inicial),
 *      ainda sem escopo nem categoria ("pendente");
 *   2. o sintatico, ao encontrar a declaracao, define escopo e categoria;
 *   3. o semantico completa o tipo e marca as funcoes embutidas.
 */
#ifndef SIMBOLOS_H
#define SIMBOLOS_H

#include "comum.h"

typedef enum {
    S_PENDENTE,      /* visto pelo lexico, ainda sem declaracao */
    S_VARIAVEL, S_FUNCAO, S_PARAMETRO,
    S_EMBUTIDA       /* funcao do proprio Python (print, len...) */
} Categoria;

/* Tipos de dado que o semantico consegue inferir.
 * D_DESCONHECIDO = nao da para saber sem executar (Python e' dinamico).
 * D_NAO_ANALISADO = o semantico ainda nao passou por este simbolo. */
typedef enum {
    D_NAO_ANALISADO, D_DESCONHECIDO,
    D_INTEIRO, D_REAL, D_STRING, D_BOOL, D_NONE, D_FUNCAO
} TipoDado;

typedef struct Simbolo {
    char      nome[MAX_LEXEMA];
    char      escopo[MAX_LEXEMA];     /* "global", "f", "f.g"...; "" = pendente */
    Categoria categoria;
    TipoDado  tipo;
    int       linha;                  /* 1a ocorrencia ou declaracao           */
    int       balde;                  /* posicao na tabela hash                */
    int       definido;               /* o semantico ja passou pela definicao? */
    int       num_parametros;         /* so para funcoes                       */
    struct Simbolo *proximo;          /* proximo no mesmo balde (colisao)      */
    struct Simbolo *proximo_ordem;    /* ordem de insercao (para imprimir)     */
} Simbolo;

extern const char *nome_tipo[];

/* Lexico: registra o identificador se o nome ainda nao existe na tabela */
void     simbolos_registrar_identificador(const char *nome, int tam, int linha);

/* Sintatico: declara o nome num escopo (reaproveita a entrada pendente) */
Simbolo *simbolos_declarar(const char *nome, Categoria categoria,
                           const char *escopo, int linha);

/* Busca exata por nome + escopo. Devolve NULL se nao existe. */
Simbolo *simbolos_buscar(const char *nome, const char *escopo);

/* Primeiro simbolo na ordem de insercao (siga com ->proximo_ordem) */
Simbolo *simbolos_primeiro(void);
int      simbolos_quantidade(void);

void imprimir_simbolos(void);
void liberar_simbolos(void);

#endif
