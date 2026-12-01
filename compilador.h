/*
 * compilador.h
 * Definicoes compartilhadas por todas as fases do compilador:
 * limites, tipos de token, estruturas das tabelas e da arvore,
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
#define MAX_SIMBOLOS  500      /* capacidade da tabela de simbolos     */
#define MAX_LEXEMA    128      /* maior texto guardado (com o '\0')    */
#define MAX_MENSAGEM  256      /* maior mensagem de erro               */

/* ------------------------------------------------------------------ */
/* Tokens                                                              */
/* ------------------------------------------------------------------ */
typedef enum {
    T_RESERVADA, T_IDENT, T_INTEIRO, T_REAL, T_STRING,
    T_OP_ARIT, T_OP_REL, T_ATRIB, T_DELIM,
    T_NEWLINE, T_INDENT, T_DEDENT, T_EOF
} TipoToken;

typedef struct {
    TipoToken tipo;
    char      lexema[MAX_LEXEMA];
    int       linha;
    int       coluna;
} Token;

/* ------------------------------------------------------------------ */
/* Erros (de todas as fases)                                           */
/* ------------------------------------------------------------------ */
typedef struct {
    const char *fase;                   /* "LEXICO", "SINTATICO", "SEMANTICO" */
    int         linha;
    int         coluna;
    char        lexema[MAX_LEXEMA];     /* trecho que causou o erro          */
    char        mensagem[MAX_MENSAGEM]; /* copiada: o semantico monta textos */
} Erro;

/* ------------------------------------------------------------------ */
/* Tabela de simbolos                                                  */
/* ------------------------------------------------------------------ */
typedef enum { S_VARIAVEL, S_FUNCAO, S_PARAMETRO } Categoria;

/* Tipos de dado que o semantico consegue inferir.
 * D_DESCONHECIDO = nao da para saber sem executar (Python e' dinamico).
 * D_NAO_ANALISADO = o semantico ainda nao passou por este simbolo. */
typedef enum {
    D_NAO_ANALISADO, D_DESCONHECIDO,
    D_INTEIRO, D_REAL, D_STRING, D_BOOL, D_NONE, D_FUNCAO
} TipoDado;

typedef struct {
    char      nome[MAX_LEXEMA];
    Categoria categoria;
    char      escopo[MAX_LEXEMA];     /* "global" ou o nome da funcao  */
    int       linha;                  /* onde apareceu pela 1a vez     */
    TipoDado  tipo;                   /* inferido pelo semantico       */
    int       definido;               /* o semantico ja passou pela definicao? */
    int       num_parametros;         /* so para funcoes               */
} Simbolo;

/* ------------------------------------------------------------------ */
/* Arvore sintatica abstrata (AST)                                     */
/* Cada no aponta para o primeiro filho e para o proximo irmao.        */
/* ------------------------------------------------------------------ */
typedef enum {
    N_PROGRAMA, N_BLOCO,
    N_IF, N_ELIF, N_ELSE, N_WHILE, N_DEF, N_PARAMETROS,
    N_RETURN, N_PASS, N_BREAK, N_CONTINUE,
    N_ATRIBUICAO, N_EXPRESSAO,
    N_OP_BINARIA, N_OP_UNARIA, N_CHAMADA, N_ARGUMENTOS,
    N_NOME, N_INTEIRO, N_REAL, N_STRING, N_CONSTANTE
} TipoNo;

typedef struct No {
    TipoNo     tipo;
    char       texto[MAX_LEXEMA];     /* nome, valor ou operador      */
    int        linha;
    int        coluna;
    struct No *filho;                 /* primeiro filho               */
    struct No *irmao;                 /* proximo irmao                */
} No;

/* ------------------------------------------------------------------ */
/* Tabelas globais (definidas em tabelas.c)                            */
/* ------------------------------------------------------------------ */
extern const char *nome_token[];
extern const char *nome_tipo[];

extern Token   tokens[];
extern int     num_tokens;

extern Erro    erros[];
extern int     num_erros;

extern Simbolo simbolos[];
extern int     num_simbolos;

/* ------------------------------------------------------------------ */
/* tabelas.c                                                           */
/* ------------------------------------------------------------------ */
int  copiar_lexema(char destino[], const char *origem, int tam);
void registrar_erro(const char *fase, int linha, int coluna,
                    const char *lexema, int tam, const char *mensagem);
int  buscar_simbolo(const char *nome, const char *escopo);
void inserir_simbolo(const char *nome, Categoria categoria,
                     const char *escopo, int linha);
void imprimir_tokens(void);
void imprimir_erros(void);
void imprimir_simbolos(void);

/* ------------------------------------------------------------------ */
/* lexer.c                                                             */
/* ------------------------------------------------------------------ */
int analisar_lexico(const char *caminho);   /* 0 = ok, 1 = nao leu o arquivo */

/* ------------------------------------------------------------------ */
/* ast.c                                                               */
/* ------------------------------------------------------------------ */
No  *novo_no(TipoNo tipo, const char *texto, int linha, int coluna);
void adicionar_filho(No *pai, No *filho);
void imprimir_ast(No *no, int nivel);
void liberar_ast(No *no);

/* ------------------------------------------------------------------ */
/* parser.c                                                            */
/* ------------------------------------------------------------------ */
No *analisar_sintatico(void);

/* ------------------------------------------------------------------ */
/* semantico.c                                                         */
/* ------------------------------------------------------------------ */
void analisar_semantico(No *raiz);

#endif
