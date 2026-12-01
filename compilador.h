/*
 * compilador.h
 * Definicoes compartilhadas pelo compilador:
 * limites, tipos de token, estruturas das tabelas
 * e os prototipos das funcoes publicas de cada arquivo .c.
 */
#ifndef COMPILADOR_H
#define COMPILADOR_H

/* ------------------------------------------------------------------ */
/* Limites                                                             */
/* ------------------------------------------------------------------ */
#define MAX_TEXTO     100000   /* tamanho maximo do arquivo de entrada */
#define MAX_PILHA     100      /* niveis de indentacao                 */
#define MAX_TOKENS    10000    /* capacidade da tabela de tokens       */
#define MAX_ERROS     500      /* capacidade da tabela de erros        */
#define MAX_LEXEMA    128      /* maior texto guardado (com o '\0')    */

/* ------------------------------------------------------------------ */
/* Tokens                                                              */
/* ------------------------------------------------------------------ */
typedef enum {
    T_RESERVADA, T_IDENT, T_INTEIRO, T_REAL, T_STRING,
    T_OP_ARIT, T_OP_REL, T_ATRIB, T_DELIM,
    T_NEWLINE, T_INDENT, T_DEDENT
} TipoToken;

typedef struct {
    TipoToken tipo;
    char      lexema[MAX_LEXEMA];
    int       linha;
    int       coluna;
} Token;

/* ------------------------------------------------------------------ */
/* Erros                                                               */
/* ------------------------------------------------------------------ */
typedef struct {
    const char *fase;                 /* "LEXICO"                    */
    int         linha;
    int         coluna;
    char        lexema[MAX_LEXEMA];   /* trecho que causou o erro    */
    const char *mensagem;
} Erro;

/* ------------------------------------------------------------------ */
/* Tabelas globais (definidas em tabelas.c)                            */
/* ------------------------------------------------------------------ */
extern const char *nome_token[];

extern Token tokens[];
extern int   num_tokens;

extern Erro  erros[];
extern int   num_erros;

/* ------------------------------------------------------------------ */
/* tabelas.c                                                           */
/* ------------------------------------------------------------------ */
int  copiar_lexema(char destino[], const char *origem, int tam);
void registrar_erro(const char *fase, int linha, int coluna,
                    const char *lexema, int tam, const char *mensagem);
void imprimir_tokens(void);
void imprimir_erros(void);

/* ------------------------------------------------------------------ */
/* lexer.c                                                             */
/* ------------------------------------------------------------------ */
int analisar_lexico(const char *caminho);   /* 0 = ok, 1 = nao leu o arquivo */

#endif
