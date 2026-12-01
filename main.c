/*
 * Compilador para um subconjunto de Python
 * Disciplina: Compiladores - Prof. Amanda Danielle Lima de Oliveira
 *
 * Integrantes:
 *   - Augusto Mol Ferreira Pena
 *   - Italo Eduardo Soares Silva
 *   - Lucas Fernandes de Souza
 *
 * main.c
 * Executa as fases em ordem e imprime os resultados.
 *
 * Compilar: make
 * Executar: ./compilador programa.py
 */
#include <stdio.h>
#include "lexer.h"
#include "parser.h"
#include "semantic.h"
#include "erros.h"
#include "simbolos.h"

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("uso: %s arquivo.py\n", argv[0]);
        return 1;
    }

    /* Fase 1: analise lexica -> tabela de tokens + tabela de simbolos inicial */
    if (analisar_lexico(argv[1]) != 0)
        return 1;
    int erros_lexicos = num_erros;

    /* Fase 2: analise sintatica -> AST + declaracoes na tabela de simbolos */
    No *arvore = analisar_sintatico();
    int erros_sintaticos = num_erros - erros_lexicos;

    /* Fase 3: analise semantica. So roda com a arvore completa:
     * com erro lexico ou sintatico ela teria pedacos faltando,
     * e analisar o significado dela geraria erros falsos. */
    int rodou_semantico = 0;
    int erros_semanticos = 0;
    if (num_erros == 0) {
        analisar_semantico(arvore);
        rodou_semantico = 1;
        erros_semanticos = num_erros;
    }

    imprimir_tokens();

    printf("\n=== ANALISE SINTATICA ===\n");
    if (erros_lexicos + erros_sintaticos == 0) {
        printf("O programa pertence a gramatica.\n\n");
        printf("ARVORE SINTATICA ABSTRATA\n");
        imprimir_ast(arvore, 0);
    } else {
        printf("Programa rejeitado: %d erro(s) lexico(s) e %d erro(s) sintatico(s).\n",
               erros_lexicos, erros_sintaticos);
        printf("A arvore nao e' exibida porque estaria incompleta.\n");
    }

    printf("\n=== ANALISE SEMANTICA ===\n");
    if (!rodou_semantico)
        printf("Nao executada: corrija antes os erros lexicos e sintaticos.\n");
    else if (erros_semanticos == 0)
        printf("Nenhum erro semantico encontrado.\n");
    else
        printf("%d erro(s) semantico(s) encontrado(s).\n", erros_semanticos);

    imprimir_simbolos();
    imprimir_erros();

    liberar_ast(arvore);
    liberar_simbolos();
    return num_erros > 0 ? 1 : 0;
}
