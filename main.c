/*
 * Compilador para um subconjunto de Python
 * Disciplina: Compiladores - Prof. Amanda Danielle Lima de Oliveira
 *
 * Integrantes:
 *   - Augusto Mol
 *   - Italo Eduardo Soares Silva
 *   - Lucas Fernandes
 *
 * main.c
 * Executa as fases em ordem e imprime os resultados.
 *
 * Compilar: gcc -Wall -Wextra -o compilador main.c tabelas.c lexer.c ast.c parser.c
 * Executar: ./compilador programa.py
 */
#include <stdio.h>
#include "compilador.h"

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("uso: %s arquivo.py\n", argv[0]);
        return 1;
    }

    /* Fase 1: analise lexica -> tabela de tokens */
    if (analisar_lexico(argv[1]) != 0)
        return 1;
    int erros_lexicos = num_erros;

    /* Fase 2: analise sintatica -> arvore + tabela de simbolos */
    No *arvore = analisar_sintatico();
    int erros_sintaticos = num_erros - erros_lexicos;

    imprimir_tokens();

    printf("\n=== ANALISE SINTATICA ===\n");
    if (num_erros == 0) {
        printf("O programa pertence a gramatica.\n\n");
        printf("ARVORE SINTATICA ABSTRATA\n");
        imprimir_ast(arvore, 0);
    } else {
        printf("Programa rejeitado: %d erro(s) lexico(s) e %d erro(s) sintatico(s).\n",
               erros_lexicos, erros_sintaticos);
        printf("A arvore nao e' exibida porque estaria incompleta.\n");
    }

    imprimir_simbolos();
    imprimir_erros();

    liberar_ast(arvore);
    return num_erros > 0 ? 1 : 0;
}
