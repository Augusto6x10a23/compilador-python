/*
 * tabelas.c
 * As tres tabelas do compilador (tokens, erros e simbolos),
 * as funcoes que as preenchem e as que as imprimem.
 */
#include <stdio.h>
#include <string.h>
#include "compilador.h"

/* Nomes dos tipos de token, na mesma ordem do enum TipoToken */
const char *nome_token[] = {
    "PALAVRA_RESERVADA", "IDENTIFICADOR", "INTEIRO", "REAL", "STRING",
    "OP_ARITMETICO", "OP_RELACIONAL", "ATRIBUICAO", "DELIMITADOR",
    "NEWLINE", "INDENT", "DEDENT", "EOF"
};

/* Nomes dos tipos de dado, na mesma ordem do enum TipoDado */
const char *nome_tipo[] = {
    "-", "desconhecido", "int", "float", "str", "bool", "None", "funcao"
};

static const char *nome_categoria[] = { "variavel", "funcao", "parametro" };

Token   tokens[MAX_TOKENS];
int     num_tokens = 0;

Erro    erros[MAX_ERROS];
int     num_erros = 0;

Simbolo simbolos[MAX_SIMBOLOS];
int     num_simbolos = 0;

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
    /* snprintf copia com limite e sempre fecha com '\0' */
    snprintf(erros[num_erros].mensagem, MAX_MENSAGEM, "%s", mensagem);
    copiar_lexema(erros[num_erros].lexema, lexema, tam);
    num_erros++;
}

/* Devolve a posicao do simbolo na tabela, ou -1 se nao existe */
int buscar_simbolo(const char *nome, const char *escopo) {
    for (int i = 0; i < num_simbolos; i++)
        if (strcmp(simbolos[i].nome, nome) == 0 &&
            strcmp(simbolos[i].escopo, escopo) == 0)
            return i;
    return -1;
}

/* Insere so se ainda nao existir no mesmo escopo
 * (x = 1 e depois x = 2 geram um unico simbolo x). */
void inserir_simbolo(const char *nome, Categoria categoria,
                     const char *escopo, int linha) {
    static int avisou_limite = 0;
    if (buscar_simbolo(nome, escopo) != -1)
        return;
    if (num_simbolos >= MAX_SIMBOLOS) {
        if (!avisou_limite) {
            registrar_erro("SINTATICO", linha, 0, nome, (int)strlen(nome),
                           "tabela de simbolos cheia; o resto foi ignorado");
            avisou_limite = 1;
        }
        return;
    }
    copiar_lexema(simbolos[num_simbolos].nome, nome, (int)strlen(nome));
    copiar_lexema(simbolos[num_simbolos].escopo, escopo, (int)strlen(escopo));
    simbolos[num_simbolos].categoria      = categoria;
    simbolos[num_simbolos].linha          = linha;
    simbolos[num_simbolos].tipo           = (categoria == S_FUNCAO) ? D_FUNCAO : D_NAO_ANALISADO;
    simbolos[num_simbolos].definido       = 0;
    simbolos[num_simbolos].num_parametros = 0;
    num_simbolos++;
}

void imprimir_tokens(void) {
    printf("=== TABELA DE TOKENS (%d) ===\n", num_tokens);
    printf("%-20s %-20s %-6s %s\n", "LEXEMA", "TOKEN", "LINHA", "COLUNA");
    for (int i = 0; i < num_tokens; i++)
        printf("%-20s %-20s %-6d %d\n",
               tokens[i].lexema, nome_token[tokens[i].tipo],
               tokens[i].linha, tokens[i].coluna);
}

void imprimir_simbolos(void) {
    printf("\n=== TABELA DE SIMBOLOS (%d) ===\n", num_simbolos);
    if (num_simbolos == 0) {
        printf("nenhum simbolo declarado\n");
        return;
    }
    printf("%-20s %-10s %-13s %-20s %s\n", "NOME", "CATEGORIA", "TIPO", "ESCOPO", "LINHA");
    for (int i = 0; i < num_simbolos; i++)
        printf("%-20s %-10s %-13s %-20s %d\n",
               simbolos[i].nome, nome_categoria[simbolos[i].categoria],
               nome_tipo[simbolos[i].tipo], simbolos[i].escopo, simbolos[i].linha);
}

void imprimir_erros(void) {
    printf("\n=== TABELA DE ERROS (%d) ===\n", num_erros);
    if (num_erros == 0) {
        printf("nenhum erro encontrado\n");
        return;
    }
    printf("%-10s %-6s %-7s %-15s %s\n", "FASE", "LINHA", "COLUNA", "TRECHO", "MENSAGEM");
    /* (os erros aparecem na ordem das fases: lexico, sintatico, semantico) */
    for (int i = 0; i < num_erros; i++)
        printf("%-10s %-6d %-7d %-15s %s\n",
               erros[i].fase, erros[i].linha, erros[i].coluna,
               erros[i].lexema, erros[i].mensagem);
}
