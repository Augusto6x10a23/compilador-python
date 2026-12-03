/*
 * ast.c
 * Arvore sintatica abstrata. Cada no guarda um ponteiro para o
 * primeiro filho e outro para o proximo irmao. Assim um no pode ter
 * quantos filhos precisar (um bloco com 1 ou 50 comandos) usando
 * sempre so dois ponteiros.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

/* Nomes dos tipos de no, na mesma ordem do enum TipoNo */
static const char *nome_no[] = {
    "PROGRAMA", "BLOCO",
    "IF", "ELIF", "ELSE", "WHILE", "DEF", "PARAMETROS",
    "RETURN", "PASS", "BREAK", "CONTINUE",
    "ATRIBUICAO", "EXPRESSAO",
    "OP_BINARIA", "OP_UNARIA", "CHAMADA", "ARGUMENTOS",
    "NOME", "INTEIRO", "REAL", "STRING", "CONSTANTE",
    "DECLARACAO", "TIPO", "FOR"
};

/* Cria um no na memoria dinamica (heap). Ele continua existindo depois
 * que a funcao termina, ate ser liberado com free em liberar_ast. */
No *novo_no(TipoNo tipo, const char *texto, int linha, int coluna) {
    No *no = malloc(sizeof(No));
    if (no == NULL) {
        printf("erro: memoria insuficiente\n");
        exit(1);
    }
    no->tipo   = tipo;
    no->linha  = linha;
    no->coluna = coluna;
    no->filho = NULL;
    no->irmao = NULL;
    copiar_lexema(no->texto, texto, (int)strlen(texto));
    return no;
}

/* Coloca 'filho' no fim da lista de filhos de 'pai'.
 * Ignora NULL: quando ha erro, uma funcao pode devolver NULL. */
void adicionar_filho(No *pai, No *filho) {
    if (pai == NULL || filho == NULL)
        return;
    if (pai->filho == NULL) {
        pai->filho = filho;
        return;
    }
    No *ultimo = pai->filho;
    while (ultimo->irmao != NULL)
        ultimo = ultimo->irmao;
    ultimo->irmao = filho;
}

/* Imprime a arvore recursivamente: o nivel vira recuo na tela */
void imprimir_ast(No *no, int nivel) {
    if (no == NULL)
        return;
    for (int i = 0; i < nivel - 1; i++)
        printf("|  ");
    if (nivel > 0)
        printf("+- ");
    printf("%s", nome_no[no->tipo]);
    if (no->texto[0] != '\0')
        printf(" %s", no->texto);
    printf("   (linha %d)\n", no->linha);

    for (No *f = no->filho; f != NULL; f = f->irmao)
        imprimir_ast(f, nivel + 1);
}

/* Devolve a memoria de todos os nos (filhos antes do pai) */
void liberar_ast(No *no) {
    if (no == NULL)
        return;
    No *f = no->filho;
    while (f != NULL) {
        No *proximo = f->irmao;    /* guarda antes de liberar f */
        liberar_ast(f);
        f = proximo;
    }
    free(no);
}
