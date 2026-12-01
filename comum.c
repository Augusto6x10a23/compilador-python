/*
 * comum.c
 * Utilitarios usados por todos os modulos.
 */
#include "comum.h"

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
