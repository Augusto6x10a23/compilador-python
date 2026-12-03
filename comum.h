/*
 * comum.h
 * Limites e utilitarios usados por todos os modulos.
 */
#ifndef COMUM_H
#define COMUM_H

#define MAX_TEXTO       100000   /* tamanho maximo do arquivo de entrada */
#define MAX_PILHA       100      /* niveis de indentacao                 */
#define MAX_TOKENS      10000    /* capacidade da tabela de tokens       */
#define MAX_ERROS       500      /* capacidade da tabela de erros        */
#define MAX_LEXEMA      128      /* maior texto guardado (com o '\0')    */
#define MAX_MENSAGEM    256      /* maior mensagem de erro               */
#define TAM_TABELA_HASH 101      /* baldes da tabela de simbolos (primo) */
#define MAX_PARAMETROS  16       /* parametros por funcao                */

/* Copia ate MAX_LEXEMA-1 caracteres e fecha com '\0'.
 * Devolve 1 se precisou cortar, 0 caso contrario. */
int copiar_lexema(char destino[], const char *origem, int tam);

#endif
