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
 * Executa a analise lexica e imprime as tabelas.
 *
 * Compilar: gcc -Wall -Wextra -o compilador main.c tabelas.c lexer.c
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

    imprimir_tokens();
    imprimir_erros();
    return num_erros > 0 ? 1 : 0;
}
