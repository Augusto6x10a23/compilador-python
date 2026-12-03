/*
 * semantic.c
 * Analise semantica: percorre a AST e confere se o programa faz
 * sentido. Usa a tabela de simbolos preenchida pelo parser.
 *
 * Verificacoes:
 *   1. nome usado sem ter sido definido (ou antes de ser definido)
 *   2. numero errado de argumentos numa chamada de funcao
 *   3. chamar algo que nao e' funcao
 *   4. 'return' fora de funcao
 *   5. 'break' / 'continue' fora de laco
 *   6. tipos incompativeis numa operacao ("abc" - 5)
 *   7. divisao por zero com o literal 0
 *   (+ parametro repetido na mesma funcao)
 *
 * Python tem tipagem dinamica: o tipo de uma variavel pode mudar
 * durante a execucao. Por isso a regra deste analisador e' so acusar
 * erro quando ha CERTEZA. Na duvida, o tipo e' D_DESCONHECIDO e
 * nenhuma operacao com ele e' acusada.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "semantic.h"
#include "erros.h"
#include "simbolos.h"

/* Contexto do percurso */
static char funcao_atual[MAX_LEXEMA] = "";  /* "" = nivel global      */
static int  profundidade_laco = 0;          /* quantos while abertos  */

/* Funcoes embutidas do Python que o programa pode usar sem definir */
typedef struct {
    const char *nome;
    TipoDado    retorno;
} Embutida;

static const Embutida embutidas[] = {
    { "print", D_NONE    }, { "input", D_STRING }, { "len",   D_INTEIRO },
    { "int",   D_INTEIRO }, { "float", D_REAL   }, { "str",   D_STRING  },
    { "bool",  D_BOOL    }, { "abs",   D_DESCONHECIDO }, { "max",  D_DESCONHECIDO },
    { "min",   D_DESCONHECIDO }, { "sum",   D_DESCONHECIDO }, { "round", D_DESCONHECIDO },
    { "range", D_DESCONHECIDO }, { "type",  D_DESCONHECIDO }, { "list",  D_DESCONHECIDO }
};
#define NUM_EMBUTIDAS ((int)(sizeof(embutidas) / sizeof(embutidas[0])))

static void     visitar_comando(No *no);
static TipoDado tipo_expr(No *no);

/* ================================================================== */
/* Auxiliares                                                         */
/* ================================================================== */

static void erro_semantico(No *no, const char *trecho, const char *mensagem) {
    registrar_erro("SEMANTICO", no->linha, no->coluna,
                   trecho, (int)strlen(trecho), mensagem);
}

static const char *escopo_atual(void) {
    return funcao_atual[0] != '\0' ? funcao_atual : "global";
}

static int buscar_embutida(const char *nome) {
    for (int i = 0; i < NUM_EMBUTIDAS; i++)
        if (strcmp(embutidas[i].nome, nome) == 0)
            return i;
    return -1;
}

/* Procura uma FUNCAO visivel daqui: primeiro no escopo atual, depois no global */
static Simbolo *buscar_funcao(const char *nome) {
    Simbolo *sim = simbolos_buscar(nome, escopo_atual());
    if (sim != NULL && sim->categoria == S_FUNCAO)
        return sim;
    sim = simbolos_buscar(nome, "global");
    if (sim != NULL && sim->categoria == S_FUNCAO)
        return sim;
    return NULL;
}

static int eh_numero(TipoDado t) {
    return t == D_INTEIRO || t == D_REAL || t == D_BOOL;   /* True + 1 vale 2 */
}

/* int com int da int; se um dos lados for float, da float */
static TipoDado resultado_numerico(TipoDado a, TipoDado b) {
    return (a == D_REAL || b == D_REAL) ? D_REAL : D_INTEIRO;
}

static int eh_zero_literal(No *n) {
    return n != NULL && (n->tipo == N_INTEIRO || n->tipo == N_REAL)
           && atof(n->texto) == 0.0;
}

/* ================================================================== */
/* Nomes: definicao e uso                                             */
/* ================================================================== */

/* Resolve um nome usado numa expressao e devolve o tipo dele.
 * Ordem de busca (a mesma do Python): local -> global -> embutidas. */
static TipoDado tipo_do_nome(No *no) {
    char msg[MAX_MENSAGEM];
    Simbolo *sim;

    if (funcao_atual[0] != '\0') {
        /* 1. Local. Se o nome recebe valor em algum lugar da funcao,
         *    ele e' local na funcao INTEIRA (regra do Python). */
        sim = simbolos_buscar(no->texto, funcao_atual);
        if (sim != NULL) {
            if (!sim->definido) {
                snprintf(msg, sizeof msg,
                         "variavel local '%s' usada antes de receber um valor", no->texto);
                erro_semantico(no, no->texto, msg);
                return D_DESCONHECIDO;
            }
            return sim->tipo;
        }
        /* 2. Global. O corpo da funcao so roda quando ela e' chamada,
         *    entao basta o nome existir em algum lugar do programa.
         *    O tipo e' desconhecido: pode mudar ate a chamada. */
        sim = simbolos_buscar(no->texto, "global");
        if (sim != NULL)
            return sim->categoria == S_FUNCAO ? D_FUNCAO : D_DESCONHECIDO;
    } else {
        /* No nivel global o codigo roda na ordem: precisa ter sido definido ANTES. */
        sim = simbolos_buscar(no->texto, "global");
        if (sim != NULL) {
            if (!sim->definido) {
                snprintf(msg, sizeof msg,
                         "'%s' usado antes de ser definido", no->texto);
                erro_semantico(no, no->texto, msg);
                return D_DESCONHECIDO;
            }
            return sim->tipo;
        }
    }

    /* 3. Embutidas (print, len, ...) */
    if (buscar_embutida(no->texto) != -1)
        return D_FUNCAO;

    snprintf(msg, sizeof msg, "nome '%s' nao foi definido", no->texto);
    erro_semantico(no, no->texto, msg);
    return D_DESCONHECIDO;
}

/* Marca um nome como definido e registra o tipo na tabela.
 * Se o nome ja tinha outro tipo, vira desconhecido (Python e' dinamico). */
static void definir_nome(No *alvo, TipoDado tipo) {
    Simbolo *sim = simbolos_buscar(alvo->texto, escopo_atual());
    if (sim == NULL)
        return;
    if (!sim->definido) {
        sim->definido = 1;
        sim->tipo     = tipo;
    } else if (sim->tipo != tipo) {
        sim->tipo = D_DESCONHECIDO;
    }
}

/* ================================================================== */
/* Expressoes: calcula o tipo e confere as operacoes                  */
/* ================================================================== */

/* Confere um operador binario entre os tipos a e b e devolve o tipo do resultado.
 * 'direita' e' o no do operando direito (para detectar divisao por zero). */
static TipoDado tipo_operacao(No *no, const char *op, TipoDado a, TipoDado b, No *direita) {
    char msg[MAX_MENSAGEM];
    int  divisao = strcmp(op, "/") == 0 || strcmp(op, "//") == 0;
    int  resto   = strcmp(op, "%") == 0;

    /* 7. Divisao por zero literal. Com '%', so se a esquerda for numero,
     *    porque "%d" % 0 e' formatacao de texto, nao divisao. */
    if (eh_zero_literal(direita) &&
        ((divisao && a != D_STRING) || (resto && eh_numero(a)))) {
        erro_semantico(no, op, "divisao por zero");
        return D_DESCONHECIDO;
    }

    /* Operadores que aceitam qualquer tipo */
    if (strcmp(op, "==") == 0 || strcmp(op, "!=") == 0)
        return D_BOOL;
    if (strcmp(op, "and") == 0 || strcmp(op, "or") == 0)
        return a == b ? a : D_DESCONHECIDO;   /* devolvem um dos operandos */

    int relacional = strcmp(op, "<") == 0 || strcmp(op, ">") == 0 ||
                     strcmp(op, "<=") == 0 || strcmp(op, ">=") == 0;

    /* Sem certeza do tipo de um dos lados: nao acusa nada */
    if (a == D_DESCONHECIDO || b == D_DESCONHECIDO)
        return relacional ? D_BOOL : D_DESCONHECIDO;

    int ok = 0;
    TipoDado resultado = D_DESCONHECIDO;

    if (relacional) {                                  /* 1 < 2, "a" < "b" */
        ok = (eh_numero(a) && eh_numero(b)) || (a == D_STRING && b == D_STRING);
        resultado = D_BOOL;
    } else if (strcmp(op, "+") == 0) {                 /* soma ou concatenacao */
        if (eh_numero(a) && eh_numero(b))      { ok = 1; resultado = resultado_numerico(a, b); }
        else if (a == D_STRING && b == D_STRING) { ok = 1; resultado = D_STRING; }
    } else if (strcmp(op, "*") == 0) {                 /* multiplicacao ou repeticao */
        if (eh_numero(a) && eh_numero(b))      { ok = 1; resultado = resultado_numerico(a, b); }
        else if ((a == D_STRING && (b == D_INTEIRO || b == D_BOOL)) ||
                 (b == D_STRING && (a == D_INTEIRO || a == D_BOOL)))
                                                 { ok = 1; resultado = D_STRING; }
    } else if (resto) {                                /* resto ou formatacao */
        if (eh_numero(a) && eh_numero(b))      { ok = 1; resultado = resultado_numerico(a, b); }
        else if (a == D_STRING)                { ok = 1; resultado = D_STRING; }
    } else if (strcmp(op, "/") == 0) {                 /* divisao sempre da float */
        if (eh_numero(a) && eh_numero(b))      { ok = 1; resultado = D_REAL; }
    } else {                                           /* -  //  ** : so numeros */
        if (eh_numero(a) && eh_numero(b))      { ok = 1; resultado = resultado_numerico(a, b); }
    }

    if (!ok) {                                         /* 6. Tipos incompativeis */
        snprintf(msg, sizeof msg, "operador '%s' nao pode ser usado entre %s e %s",
                 op, nome_tipo[a], nome_tipo[b]);
        erro_semantico(no, op, msg);
        return D_DESCONHECIDO;
    }
    return resultado;
}

static TipoDado tipo_chamada(No *no) {
    char msg[MAX_MENSAGEM];
    No *alvo = no->filho;                    /* quem e' chamado   */
    No *args = alvo ? alvo->irmao : NULL;    /* no ARGUMENTOS     */

    TipoDado tipo_alvo = D_DESCONHECIDO;
    if (alvo != NULL && alvo->tipo == N_NOME)
        tipo_alvo = tipo_do_nome(alvo);
    else
        tipo_expr(alvo);                     /* ex.: f(1)(2) */

    int num_args = 0;
    for (No *a = args ? args->filho : NULL; a != NULL; a = a->irmao) {
        tipo_expr(a);                        /* confere cada argumento */
        num_args++;
    }

    if (alvo == NULL || alvo->tipo != N_NOME)
        return D_DESCONHECIDO;

    if (tipo_alvo == D_FUNCAO) {
        /* 2. Funcao do proprio programa: confere a quantidade de argumentos */
        Simbolo *sim = buscar_funcao(alvo->texto);
        if (sim != NULL) {
            if (num_args != sim->num_parametros) {
                snprintf(msg, sizeof msg,
                         "funcao '%s' espera %d argumento(s), mas recebeu %d",
                         alvo->texto, sim->num_parametros, num_args);
                erro_semantico(alvo, alvo->texto, msg);
            }
            return D_DESCONHECIDO;           /* o retorno pode ser qualquer coisa */
        }
        int e = buscar_embutida(alvo->texto);
        if (e != -1)
            return embutidas[e].retorno;     /* len -> int, input -> str, ... */
        return D_DESCONHECIDO;
    }

    /* 3. Chamar algo que, com certeza, nao e' funcao (ex.: x = 5; x()) */
    if (tipo_alvo != D_DESCONHECIDO && tipo_alvo != D_NAO_ANALISADO) {
        snprintf(msg, sizeof msg, "'%s' nao e' uma funcao (e' do tipo %s)",
                 alvo->texto, nome_tipo[tipo_alvo]);
        erro_semantico(alvo, alvo->texto, msg);
    }
    return D_DESCONHECIDO;
}

static TipoDado tipo_expr(No *no) {
    char msg[MAX_MENSAGEM];
    if (no == NULL)
        return D_DESCONHECIDO;

    switch (no->tipo) {
    case N_INTEIRO:  return D_INTEIRO;
    case N_REAL:     return D_REAL;
    case N_STRING:   return D_STRING;
    case N_CONSTANTE:
        return strcmp(no->texto, "None") == 0 ? D_NONE : D_BOOL;
    case N_NOME:
        return tipo_do_nome(no);
    case N_CHAMADA:
        return tipo_chamada(no);

    case N_OP_UNARIA: {
        TipoDado t = tipo_expr(no->filho);
        if (strcmp(no->texto, "not") == 0)
            return D_BOOL;
        if (t == D_DESCONHECIDO)
            return D_DESCONHECIDO;
        if (!eh_numero(t)) {                 /* ex.: -"texto" */
            snprintf(msg, sizeof msg, "operador unario '%s' nao pode ser usado com %s",
                     no->texto, nome_tipo[t]);
            erro_semantico(no, no->texto, msg);
            return D_DESCONHECIDO;
        }
        return t == D_BOOL ? D_INTEIRO : t;
    }

    case N_OP_BINARIA: {
        No *esq = no->filho;
        No *dir = esq ? esq->irmao : NULL;
        TipoDado a = tipo_expr(esq);
        TipoDado b = tipo_expr(dir);
        return tipo_operacao(no, no->texto, a, b, dir);
    }

    default:
        return D_DESCONHECIDO;
    }
}

/* ================================================================== */
/* Comandos                                                           */
/* ================================================================== */

static void visitar_bloco(No *bloco) {
    for (No *c = bloco ? bloco->filho : NULL; c != NULL; c = c->irmao)
        visitar_comando(c);
}

static void visitar_atribuicao(No *no) {
    No *alvo  = no->filho;
    No *valor = alvo ? alvo->irmao : NULL;
    TipoDado tipo;

    if (strcmp(no->texto, "=") == 0) {
        /* O valor e' avaliado ANTES de definir o nome:
         * em "x = x + 1" o x da direita precisa ja existir. */
        tipo = tipo_expr(valor);
    } else {
        /* x += 1 equivale a x = x + 1: o x precisa existir antes */
        char op[2] = { no->texto[0], '\0' };          /* "+=" -> "+" */
        TipoDado atual = tipo_do_nome(alvo);
        TipoDado novo  = tipo_expr(valor);
        tipo = tipo_operacao(no, op, atual, novo, valor);
    }
    definir_nome(alvo, tipo);
}

static void visitar_def(No *no) {
    char msg[MAX_MENSAGEM];

    /* A funcao passa a existir aqui, antes do corpo: permite recursao */
    Simbolo *sim = simbolos_buscar(no->texto, escopo_atual());
    if (sim != NULL)
        sim->definido = 1;

    /* Entra no escopo da funcao. Guarda o contexto anterior para restaurar.
     * O laco e' zerado: 'break' dentro de uma funcao que esta dentro
     * de um while continua invalido. */
    char funcao_anterior[MAX_LEXEMA];
    strcpy(funcao_anterior, funcao_atual);
    int laco_anterior = profundidade_laco;
    simbolos_montar_escopo(funcao_atual, escopo_atual(), no->texto);   /* "f" ou "f.g" */
    profundidade_laco = 0;

    /* Filhos do DEF: PARAMETROS, [TIPO de retorno], BLOCO */
    No *params = no->filho;
    No *corpo  = NULL;
    for (No *f = no->filho; f != NULL; f = f->irmao)
        if (f->tipo == N_BLOCO)
            corpo = f;
    for (No *p = params ? params->filho : NULL; p != NULL; p = p->irmao) {
        for (No *q = params->filho; q != p; q = q->irmao)     /* def f(a, a) */
            if (strcmp(q->texto, p->texto) == 0) {
                snprintf(msg, sizeof msg, "parametro '%s' repetido", p->texto);
                erro_semantico(p, p->texto, msg);
            }
        Simbolo *sp = simbolos_buscar(p->texto, funcao_atual);
        if (sp != NULL) {
            sp->definido = 1;               /* parametro ja tem valor */
            sp->tipo     = D_DESCONHECIDO;  /* vem de quem chamar     */
        }
    }
    visitar_bloco(corpo);

    strcpy(funcao_atual, funcao_anterior);
    profundidade_laco = laco_anterior;
}

static void visitar_comando(No *no) {
    if (no == NULL)
        return;

    switch (no->tipo) {
    case N_ATRIBUICAO:
        visitar_atribuicao(no);
        break;

    case N_EXPRESSAO:
        tipo_expr(no->filho);
        break;

    case N_DECLARACAO: {                              /* x: int = 5 */
        No *alvo  = no->filho;
        No *tipo  = alvo ? alvo->irmao : NULL;
        No *valor = tipo ? tipo->irmao : NULL;
        if (valor != NULL)                            /* sem valor: declarado, mas sem valor ainda */
            definir_nome(alvo, tipo_expr(valor));
        break;
    }

    case N_FOR: {                                     /* for x in iteravel: */
        No *variavel = no->filho;
        No *iteravel = variavel ? variavel->irmao : NULL;
        No *corpo    = iteravel ? iteravel->irmao : NULL;
        tipo_expr(iteravel);
        definir_nome(variavel, D_DESCONHECIDO);       /* recebe um valor a cada volta */
        profundidade_laco++;
        visitar_bloco(corpo);
        profundidade_laco--;
        break;
    }

    case N_IF: {
        No *condicao = no->filho;
        tipo_expr(condicao);
        for (No *r = condicao ? condicao->irmao : NULL; r != NULL; r = r->irmao) {
            if (r->tipo == N_BLOCO) visitar_bloco(r);       /* corpo do if   */
            else                    visitar_comando(r);     /* ELIF ou ELSE  */
        }
        break;
    }
    case N_ELIF:
        tipo_expr(no->filho);
        visitar_bloco(no->filho ? no->filho->irmao : NULL);
        break;
    case N_ELSE:
        visitar_bloco(no->filho);
        break;

    case N_WHILE:
        tipo_expr(no->filho);
        profundidade_laco++;
        visitar_bloco(no->filho ? no->filho->irmao : NULL);
        profundidade_laco--;
        break;

    case N_DEF:
        visitar_def(no);
        break;

    case N_RETURN:                                    /* 4. */
        if (funcao_atual[0] == '\0')
            erro_semantico(no, "return", "'return' fora de uma funcao");
        tipo_expr(no->filho);
        break;

    case N_BREAK:                                     /* 5. */
        if (profundidade_laco == 0)
            erro_semantico(no, "break", "'break' fora de um laco");
        break;
    case N_CONTINUE:
        if (profundidade_laco == 0)
            erro_semantico(no, "continue", "'continue' fora de um laco");
        break;

    case N_BLOCO:
        visitar_bloco(no);
        break;

    default:                                          /* pass */
        break;
    }
}

/* ================================================================== */
/* Ponto de entrada                                                   */
/* ================================================================== */
void analisar_semantico(No *raiz) {
    funcao_atual[0]   = '\0';
    profundidade_laco = 0;
    visitar_bloco(raiz);           /* os filhos de PROGRAMA sao os comandos */

    /* Nomes que o lexico registrou mas ninguem declarou: se forem funcoes
     * embutidas do Python, completa a entrada na tabela de simbolos. */
    for (Simbolo *s = simbolos_primeiro(); s != NULL; s = s->proximo_ordem)
        if (s->categoria == S_PENDENTE && buscar_embutida(s->nome) != -1) {
            s->categoria = S_EMBUTIDA;
            s->tipo      = D_FUNCAO;
            copiar_lexema(s->escopo, "builtins", 8);
        }
}
