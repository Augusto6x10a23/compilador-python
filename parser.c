/*
 * parser.c
 * Analisador sintatico por descida recursiva.
 * Cada regra da gramatica vira uma funcao com o mesmo nome.
 *
 * GRAMATICA ({ } = zero ou mais vezes, [ ] = opcional)
 *
 *   programa   -> { comando } EOF
 *   comando    -> if | while | for | def | simples NEWLINE
 *   simples    -> 'return' [expr] | 'pass' | 'break' | 'continue'
 *               | IDENT ':' tipo [ '=' expr ]          (declaracao de variavel)
 *               | expr [ ATRIB expr ]                  (atribuicao ou expressao)
 *   if         -> 'if' expr ':' bloco { 'elif' expr ':' bloco } [ 'else' ':' bloco ]
 *   while      -> 'while' expr ':' bloco
 *   for        -> 'for' IDENT 'in' expr ':' bloco
 *   def        -> 'def' IDENT '(' [ param { ',' param } ] ')' [ '->' tipo ] ':' bloco
 *   param      -> IDENT [ ':' tipo ]
 *   tipo       -> IDENT | 'None'                       (int, float, str, bool, None)
 *   bloco      -> NEWLINE INDENT comando { comando } DEDENT
 *
 *   expr       -> e { 'or' e }
 *   e          -> nao { 'and' nao }
 *   nao        -> 'not' nao | comparacao
 *   comparacao -> soma [ OP_REL soma ]
 *   soma       -> termo { ('+'|'-') termo }
 *   termo      -> fator { ('*'|'/'|'//'|'%') fator }
 *   fator      -> ('+'|'-') fator | potencia
 *   potencia   -> primario [ '**' fator ]
 *   primario   -> atomo { '(' [ expr { ',' expr } ] ')' }
 *   atomo      -> IDENT | INTEIRO | REAL | STRING | 'True' | 'False' | 'None'
 *               | '(' expr ')'
 */
#include <stdio.h>
#include <string.h>
#include "parser.h"
#include "lexer.h"
#include "erros.h"
#include "simbolos.h"

/* Estado do analisador sintatico */
static int  p = 0;                          /* indice do token atual na tabela */
static int  em_erro = 0;                    /* ja houve erro neste comando?    */
/* Escopo atual como caminho: "global", "f", "f.g" (g dentro de f).
 * Assim duas funcoes internas com o mesmo nome em funcoes diferentes
 * ganham escopos diferentes na tabela de simbolos. */
static char escopo_atual[MAX_LEXEMA] = "global";

/* ================================================================== */
/* Funcoes auxiliares para andar na tabela de tokens                  */
/* ================================================================== */

/* O token atual e' do tipo t? Se lex nao for NULL, o texto tambem
 * precisa ser exatamente lex (ex.: tipo RESERVADA e texto "while"). */
static int eh(TipoToken t, const char *lex) {
    if (tokens[p].tipo != t)
        return 0;
    if (lex != NULL && strcmp(tokens[p].lexema, lex) != 0)
        return 0;
    return 1;
}

static void avancar(void) {
    if (tokens[p].tipo != T_EOF)        /* o EOF nunca e' ultrapassado */
        p++;
}

/* Se o token atual for o esperado, consome e devolve 1; senao devolve 0 */
static int aceitar(TipoToken t, const char *lex) {
    if (eh(t, lex)) {
        avancar();
        return 1;
    }
    return 0;
}

/* Registra so o PRIMEIRO erro de cada comando, para nao gerar cascata */
static void erro_sintatico(const char *mensagem) {
    if (em_erro)
        return;
    em_erro = 1;
    const char *trecho = tokens[p].lexema;
    if (trecho[0] == '\0')                          /* INDENT e DEDENT nao tem texto */
        trecho = nome_token[tokens[p].tipo];
    registrar_erro("SINTATICO", tokens[p].linha, tokens[p].coluna,
                   trecho, (int)strlen(trecho), mensagem);
}

/* O token atual TEM que ser este. Se nao for, e' erro.
 * Depois de um erro, nao consome mais nada: quem decide ate onde
 * pular e' a funcao sincronizar. Senao, um NEWLINE poderia ser
 * consumido aqui e a recuperacao descartaria a linha seguinte. */
static int esperar(TipoToken t, const char *lex, const char *mensagem) {
    if (em_erro)
        return 0;
    if (aceitar(t, lex))
        return 1;
    erro_sintatico(mensagem);
    return 0;
}

/* Cria um no com o texto e a linha do token atual */
static No *no_do_token(TipoNo tipo) {
    return novo_no(tipo, tokens[p].lexema, tokens[p].linha, tokens[p].coluna);
}

/* ================================================================== */
/* Expressoes: um nivel por precedencia, do mais fraco ao mais forte  */
/* ================================================================== */
static No *expr(void);
static No *fator(void);

/* atomo -> IDENT | INTEIRO | REAL | STRING | True | False | None | '(' expr ')' */
static No *atomo(void) {
    No *n = NULL;
    if      (eh(T_IDENT, NULL))   n = no_do_token(N_NOME);
    else if (eh(T_INTEIRO, NULL)) n = no_do_token(N_INTEIRO);
    else if (eh(T_REAL, NULL))    n = no_do_token(N_REAL);
    else if (eh(T_STRING, NULL))  n = no_do_token(N_STRING);
    else if (eh(T_RESERVADA, "True") || eh(T_RESERVADA, "False") || eh(T_RESERVADA, "None"))
        n = no_do_token(N_CONSTANTE);

    if (n != NULL) {               /* o no ja copiou o texto, agora pode avancar */
        avancar();
        return n;
    }
    if (aceitar(T_DELIM, "(")) {   /* o parentese so agrupa: nao vira no */
        n = expr();
        esperar(T_DELIM, ")", "esperado ')' para fechar o parentese");
        return n;
    }
    erro_sintatico("esperada uma expressao (nome, numero, string ou '(')");
    return NULL;
}

/* primario -> atomo { '(' [ expr { ',' expr } ] ')' }    (chamada de funcao) */
static No *primario(void) {
    No *n = atomo();
    while (eh(T_DELIM, "(")) {
        No *chamada = novo_no(N_CHAMADA, "", tokens[p].linha, tokens[p].coluna);
        No *args    = novo_no(N_ARGUMENTOS, "", tokens[p].linha, tokens[p].coluna);
        avancar();
        adicionar_filho(chamada, n);           /* quem e' chamado */
        if (!eh(T_DELIM, ")")) {
            do {
                adicionar_filho(args, expr());
            } while (aceitar(T_DELIM, ","));
        }
        adicionar_filho(chamada, args);
        esperar(T_DELIM, ")", "esperado ')' no fim dos argumentos");
        n = chamada;                           /* permite f(1)(2) */
    }
    return n;
}

/* potencia -> primario [ '**' fator ]
 * Recursao A DIREITA: 2 ** 3 ** 2 vira 2 ** (3 ** 2), como no Python. */
static No *potencia(void) {
    No *base = primario();
    if (eh(T_OP_ARIT, "**")) {
        No *op = no_do_token(N_OP_BINARIA);
        avancar();
        adicionar_filho(op, base);
        adicionar_filho(op, fator());
        return op;
    }
    return base;
}

/* fator -> ('+'|'-') fator | potencia      (sinal: -x, +3) */
static No *fator(void) {
    if (eh(T_OP_ARIT, "+") || eh(T_OP_ARIT, "-")) {
        No *op = no_do_token(N_OP_UNARIA);
        avancar();
        adicionar_filho(op, fator());
        return op;
    }
    return potencia();
}

/* termo -> fator { ('*'|'/'|'//'|'%') fator }
 * Laco em vez de recursao a esquerda: associa a esquerda e nao entra
 * em recursao infinita. 8 / 4 / 2 vira (8 / 4) / 2. */
static No *termo(void) {
    No *esq = fator();
    while (eh(T_OP_ARIT, "*") || eh(T_OP_ARIT, "/") ||
           eh(T_OP_ARIT, "//") || eh(T_OP_ARIT, "%")) {
        No *op = no_do_token(N_OP_BINARIA);
        avancar();
        adicionar_filho(op, esq);
        adicionar_filho(op, fator());
        esq = op;                     /* o resultado vira o lado esquerdo do proximo */
    }
    return esq;
}

/* soma -> termo { ('+'|'-') termo } */
static No *soma(void) {
    No *esq = termo();
    while (eh(T_OP_ARIT, "+") || eh(T_OP_ARIT, "-")) {
        No *op = no_do_token(N_OP_BINARIA);
        avancar();
        adicionar_filho(op, esq);
        adicionar_filho(op, termo());
        esq = op;
    }
    return esq;
}

/* comparacao -> soma [ OP_REL soma ] */
static No *comparacao(void) {
    No *esq = soma();
    if (eh(T_OP_REL, NULL)) {
        No *op = no_do_token(N_OP_BINARIA);
        avancar();
        adicionar_filho(op, esq);
        adicionar_filho(op, soma());
        return op;
    }
    return esq;
}

/* nao -> 'not' nao | comparacao */
static No *nao(void) {
    if (eh(T_RESERVADA, "not")) {
        No *op = no_do_token(N_OP_UNARIA);
        avancar();
        adicionar_filho(op, nao());
        return op;
    }
    return comparacao();
}

/* e -> nao { 'and' nao } */
static No *e(void) {
    No *esq = nao();
    while (eh(T_RESERVADA, "and")) {
        No *op = no_do_token(N_OP_BINARIA);
        avancar();
        adicionar_filho(op, esq);
        adicionar_filho(op, nao());
        esq = op;
    }
    return esq;
}

/* expr -> e { 'or' e } */
static No *expr(void) {
    No *esq = e();
    while (eh(T_RESERVADA, "or")) {
        No *op = no_do_token(N_OP_BINARIA);
        avancar();
        adicionar_filho(op, esq);
        adicionar_filho(op, e());
        esq = op;
    }
    return esq;
}

/* ================================================================== */
/* Anotacao de tipo                                                   */
/* ================================================================== */

/* tipo -> IDENT | 'None'
 * O sintatico so confere a FORMA (um nome). Se o nome e' um tipo
 * valido (int, float, str, bool, None) e' decidido no semantico. */
static No *tipo_anotado(void) {
    if (eh(T_IDENT, NULL) || eh(T_RESERVADA, "None")) {
        No *n = no_do_token(N_TIPO);
        avancar();
        return n;
    }
    erro_sintatico("esperado um tipo depois de ':' (int, float, str, bool ou None)");
    return NULL;
}

/* ================================================================== */
/* Comandos                                                           */
/* ================================================================== */
static No *bloco(void);
static void comando_com_recuperacao(No *pai);

/* simples -> 'return' [expr] | 'pass' | 'break' | 'continue' | expr [ ATRIB expr ] */
static No *cmd_simples(void) {
    int linha  = tokens[p].linha;
    int coluna = tokens[p].coluna;
    if (aceitar(T_RESERVADA, "pass"))     return novo_no(N_PASS, "", linha, coluna);
    if (aceitar(T_RESERVADA, "break"))    return novo_no(N_BREAK, "", linha, coluna);
    if (aceitar(T_RESERVADA, "continue")) return novo_no(N_CONTINUE, "", linha, coluna);
    if (aceitar(T_RESERVADA, "return")) {
        No *n = novo_no(N_RETURN, "", linha, coluna);
        if (!eh(T_NEWLINE, NULL))
            adicionar_filho(n, expr());
        return n;
    }

    /* Ainda nao da para saber se e' "x = 5" ou "print(x)".
     * Le uma expressao; se vier um '=' depois, era atribuicao. */
    No *esq = expr();

    /* Declaracao com tipo: x: int = 5  (ou so  x: int) */
    if (eh(T_DELIM, ":")) {
        if (esq == NULL || esq->tipo != N_NOME) {
            erro_sintatico("so um nome pode ser declarado com tipo (ex.: x: int = 5)");
            return esq;
        }
        No *n = novo_no(N_DECLARACAO, esq->texto, esq->linha, esq->coluna);
        avancar();                                   /* ':' */
        No *tipo = tipo_anotado();
        adicionar_filho(n, esq);
        adicionar_filho(n, tipo);
        if (!em_erro && eh(T_ATRIB, "=")) {
            avancar();
            adicionar_filho(n, expr());
        } else if (!em_erro && eh(T_ATRIB, NULL)) {
            erro_sintatico("numa declaracao so se usa '=' (ex.: x: int = 5)");
        }
        if (!em_erro && tipo != NULL) {
            Simbolo *s = simbolos_declarar(esq->texto, S_VARIAVEL, escopo_atual, esq->linha);
            if (!s->anotado) {               /* a 1a anotacao vale; repetir e' erro semantico */
                s->anotado        = 1;
                s->tipo_declarado = tipo_de_anotacao(tipo->texto);
            }
        }
        return n;
    }

    if (eh(T_ATRIB, NULL)) {
        No *n = no_do_token(N_ATRIBUICAO);           /* texto: "=", "+=", ... */
        if (esq != NULL && esq->tipo != N_NOME)
            erro_sintatico("o lado esquerdo de uma atribuicao deve ser um nome");
        avancar();
        adicionar_filho(n, esq);
        adicionar_filho(n, expr());
        if (!em_erro && esq != NULL)
            simbolos_declarar(esq->texto, S_VARIAVEL, escopo_atual, esq->linha);
        return n;
    }
    No *n = novo_no(N_EXPRESSAO, "", linha, coluna);        /* ex.: print(x) sozinho */
    adicionar_filho(n, esq);
    return n;
}

/* if -> 'if' expr ':' bloco { 'elif' expr ':' bloco } [ 'else' ':' bloco ] */
static No *cmd_if(void) {
    No *n = novo_no(N_IF, "", tokens[p].linha, tokens[p].coluna);
    avancar();                                       /* 'if' */
    adicionar_filho(n, expr());
    esperar(T_DELIM, ":", "esperado ':' depois da condicao do if");
    adicionar_filho(n, bloco());

    while (!em_erro && eh(T_RESERVADA, "elif")) {
        No *ramo = novo_no(N_ELIF, "", tokens[p].linha, tokens[p].coluna);
        avancar();
        adicionar_filho(ramo, expr());
        esperar(T_DELIM, ":", "esperado ':' depois da condicao do elif");
        adicionar_filho(ramo, bloco());
        adicionar_filho(n, ramo);
    }
    if (!em_erro && eh(T_RESERVADA, "else")) {
        No *ramo = novo_no(N_ELSE, "", tokens[p].linha, tokens[p].coluna);
        avancar();
        esperar(T_DELIM, ":", "esperado ':' depois do else");
        adicionar_filho(ramo, bloco());
        adicionar_filho(n, ramo);
    }
    return n;
}

/* while -> 'while' expr ':' bloco */
static No *cmd_while(void) {
    No *n = novo_no(N_WHILE, "", tokens[p].linha, tokens[p].coluna);
    avancar();                                       /* 'while' */
    adicionar_filho(n, expr());
    esperar(T_DELIM, ":", "esperado ':' depois da condicao do while");
    adicionar_filho(n, bloco());
    return n;
}

/* for -> 'for' IDENT 'in' expr ':' bloco */
static No *cmd_for(void) {
    No *n = novo_no(N_FOR, "", tokens[p].linha, tokens[p].coluna);
    avancar();                                       /* 'for' */
    if (!eh(T_IDENT, NULL)) {
        erro_sintatico("esperado o nome da variavel do laco depois de 'for'");
        return n;
    }
    No *variavel = no_do_token(N_NOME);
    simbolos_declarar(variavel->texto, S_VARIAVEL, escopo_atual, variavel->linha);
    avancar();
    adicionar_filho(n, variavel);
    esperar(T_RESERVADA, "in", "esperado 'in' depois da variavel do for");
    adicionar_filho(n, expr());                      /* o que e' percorrido */
    esperar(T_DELIM, ":", "esperado ':' depois do for");
    adicionar_filho(n, bloco());
    return n;
}

/* def -> 'def' IDENT '(' [ param { ',' param } ] ')' [ '->' tipo ] ':' bloco
 * param -> IDENT [ ':' tipo ] */
static No *cmd_def(void) {
    No *n = novo_no(N_DEF, "", tokens[p].linha, tokens[p].coluna);
    avancar();                                       /* 'def' */
    if (!eh(T_IDENT, NULL)) {
        erro_sintatico("esperado o nome da funcao depois de 'def'");
        return n;
    }
    copiar_lexema(n->texto, tokens[p].lexema, (int)strlen(tokens[p].lexema));
    Simbolo *funcao = simbolos_declarar(n->texto, S_FUNCAO, escopo_atual, tokens[p].linha);
    avancar();

    /* Daqui ate o fim do corpo, os nomes pertencem ao escopo da funcao.
     * Guarda o escopo anterior para restaurar no final (funcao dentro de funcao). */
    char escopo_anterior[MAX_LEXEMA];
    strcpy(escopo_anterior, escopo_atual);
    simbolos_montar_escopo(escopo_atual, escopo_anterior, n->texto);

    esperar(T_DELIM, "(", "esperado '(' depois do nome da funcao");
    No *params = novo_no(N_PARAMETROS, "", n->linha, n->coluna);
    int quantidade = 0;
    if (!em_erro && !eh(T_DELIM, ")")) {
        do {
            if (!eh(T_IDENT, NULL)) {
                erro_sintatico("esperado o nome de um parametro");
                break;
            }
            No *param = no_do_token(N_NOME);
            Simbolo *s = simbolos_declarar(param->texto, S_PARAMETRO, escopo_atual, param->linha);
            avancar();
            TipoDado tipo = D_NAO_ANALISADO;
            if (aceitar(T_DELIM, ":")) {             /* param: tipo */
                No *t = tipo_anotado();
                adicionar_filho(param, t);
                if (t != NULL) {
                    tipo = tipo_de_anotacao(t->texto);
                    s->anotado        = 1;
                    s->tipo_declarado = tipo;
                }
            }
            if (quantidade < MAX_PARAMETROS)
                funcao->tipos_parametros[quantidade] = tipo;
            quantidade++;
            adicionar_filho(params, param);
        } while (!em_erro && aceitar(T_DELIM, ","));
    }
    adicionar_filho(n, params);
    /* Guarda na tabela quantos parametros a funcao tem:
     * o semantico usa isso para conferir as chamadas. */
    funcao->num_parametros = quantidade;
    esperar(T_DELIM, ")", "esperado ')' no fim dos parametros");

    funcao->tipo_retorno = D_NAO_ANALISADO;
    if (!em_erro && aceitar(T_DELIM, "->")) {        /* -> tipo */
        No *t = tipo_anotado();
        adicionar_filho(n, t);
        if (t != NULL)
            funcao->tipo_retorno = tipo_de_anotacao(t->texto);
    }
    esperar(T_DELIM, ":", "esperado ':' depois da lista de parametros");
    adicionar_filho(n, bloco());

    strcpy(escopo_atual, escopo_anterior);
    return n;
}

/* bloco -> NEWLINE INDENT comando { comando } DEDENT
 * INDENT e DEDENT fazem o papel de '{' e '}'. */
static No *bloco(void) {
    if (em_erro)                       /* o cabecalho ja falhou: nao tenta o corpo */
        return NULL;
    No *n = novo_no(N_BLOCO, "", tokens[p].linha, tokens[p].coluna);
    if (!esperar(T_NEWLINE, NULL, "esperado fim de linha depois de ':' (o bloco comeca na linha seguinte)"))
        return n;
    if (!esperar(T_INDENT, NULL, "esperado um bloco indentado"))
        return n;
    while (!eh(T_DEDENT, NULL) && !eh(T_EOF, NULL))
        comando_com_recuperacao(n);
    esperar(T_DEDENT, NULL, "esperado o fim do bloco");
    return n;
}

/* comando -> if | while | for | def | simples NEWLINE
 * O token atual decide qual regra usar (LL(1)). */
static No *comando(void) {
    if (eh(T_RESERVADA, "if"))    return cmd_if();
    if (eh(T_RESERVADA, "while")) return cmd_while();
    if (eh(T_RESERVADA, "for"))   return cmd_for();
    if (eh(T_RESERVADA, "def"))   return cmd_def();
    if (eh(T_INDENT, NULL)) {
        erro_sintatico("indentacao inesperada");
        return NULL;
    }
    No *n = cmd_simples();
    esperar(T_NEWLINE, NULL, "esperado fim de linha depois do comando");
    return n;
}

/* ================================================================== */
/* Recuperacao de erro (modo panico)                                  */
/* ================================================================== */

/* Pula um bloco inteiro: do INDENT ate o DEDENT correspondente */
static void pular_bloco(void) {
    int nivel = 0;
    do {
        if      (eh(T_INDENT, NULL)) nivel++;
        else if (eh(T_DEDENT, NULL)) nivel--;
        avancar();
    } while (nivel > 0 && !eh(T_EOF, NULL));
}

/* Descarta tokens ate o fim do comando com erro e retoma no proximo */
static void sincronizar(void) {
    if (eh(T_INDENT, NULL)) {
        pular_bloco();
    } else {
        while (!eh(T_NEWLINE, NULL) && !eh(T_DEDENT, NULL) && !eh(T_EOF, NULL))
            avancar();
        aceitar(T_NEWLINE, NULL);
        if (eh(T_INDENT, NULL))      /* o corpo de um if/while/def com erro */
            pular_bloco();
    }
    em_erro = 0;
}

static void comando_com_recuperacao(No *pai) {
    int inicio = p;
    adicionar_filho(pai, comando());
    if (em_erro)
        sincronizar();
    if (p == inicio && !eh(T_EOF, NULL))   /* garantia: sempre anda pelo menos 1 token */
        avancar();
}

/* ================================================================== */
/* Ponto de entrada                                                   */
/* ================================================================== */

/* programa -> { comando } EOF */
No *analisar_sintatico(void) {
    p = 0;
    em_erro = 0;
    strcpy(escopo_atual, "global");

    No *raiz = novo_no(N_PROGRAMA, "", 1, 1);
    while (!eh(T_EOF, NULL)) {
        if (eh(T_DEDENT, NULL)) {          /* DEDENT solto (sobra de erro): ignora */
            avancar();
            continue;
        }
        comando_com_recuperacao(raiz);
    }
    return raiz;
}
