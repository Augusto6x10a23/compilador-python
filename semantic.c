/*
 * semantic.c
 * Analise semantica: percorre a AST e confere se o programa faz
 * sentido. Usa e completa a tabela de simbolos.
 *
 * Verificacoes:
 *   1. declaracao antes do uso (nome nao definido, ou usado antes)
 *   2. escopos aninhados: local -> funcoes externas -> global -> embutidas
 *   3. redeclaracao de identificadores no mesmo escopo
 *   4. compatibilidade de tipos em atribuicoes e declaracoes (x: int = "a")
 *   5. compatibilidade de tipos em expressoes ("abc" - 5)
 *   6. aridade e tipos dos argumentos nas chamadas de funcao
 *   7. tipo do valor retornado (def f() -> int: return "a")
 *   8. chamar algo que nao e' funcao, 'return' fora de funcao,
 *      'break'/'continue' fora de laco, divisao por zero literal,
 *      parametro repetido, tipo de anotacao desconhecido
 *
 * Python tem tipagem dinamica: sem anotacao, o tipo de uma variavel pode
 * mudar durante a execucao. Por isso a regra e' so acusar erro quando ha
 * CERTEZA: o tipo vem de uma anotacao (x: int) ou de um valor conhecido.
 * Na duvida, o tipo e' D_DESCONHECIDO e nada e' acusado.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "semantic.h"
#include "erros.h"
#include "simbolos.h"

/* Contexto do percurso */
static char     funcao_atual[MAX_LEXEMA] = "";  /* "" = global; senao "f" ou "f.g" */
static Simbolo *funcao_simbolo = NULL;          /* funcao atual (tipo de retorno)  */
static int      profundidade_laco = 0;          /* quantos while/for abertos       */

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

/* Escopo que envolve 'escopo': "f.g" -> "f"; "f" -> "global" */
static void escopo_pai(char destino[], const char *escopo) {
    const char *ponto = strrchr(escopo, '.');
    if (ponto == NULL)
        strcpy(destino, "global");
    else
        copiar_lexema(destino, escopo, (int)(ponto - escopo));
}

static int buscar_embutida(const char *nome) {
    for (int i = 0; i < NUM_EMBUTIDAS; i++)
        if (strcmp(embutidas[i].nome, nome) == 0)
            return i;
    return -1;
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

/* Um tipo que veio de uma anotacao valida (e nao "sem anotacao") */
static int tipo_conhecido(TipoDado t) {
    return t != D_NAO_ANALISADO && t != D_DESCONHECIDO;
}

/* Um valor do tipo 'recebido' pode ir onde se espera 'esperado'?
 * Segue o Python: int serve onde se espera float, bool serve como int. */
static int compativel(TipoDado esperado, TipoDado recebido) {
    if (!tipo_conhecido(esperado) || !tipo_conhecido(recebido))
        return 1;                                   /* sem certeza: aceita */
    if (esperado == recebido)
        return 1;
    if (esperado == D_REAL && (recebido == D_INTEIRO || recebido == D_BOOL))
        return 1;
    if (esperado == D_INTEIRO && recebido == D_BOOL)
        return 1;
    return 0;
}

/* Tipo de um simbolo: a anotacao manda; sem ela, o tipo inferido */
static TipoDado tipo_do_simbolo(Simbolo *s) {
    if (s->categoria == S_FUNCAO)
        return D_FUNCAO;
    if (s->anotado && tipo_conhecido(s->tipo_declarado))
        return s->tipo_declarado;
    return s->tipo;
}

/* Confere se o nome de uma anotacao e' um tipo valido */
static void conferir_anotacao(No *tipo) {
    char msg[MAX_MENSAGEM];
    if (tipo != NULL && tipo->tipo == N_TIPO && tipo_de_anotacao(tipo->texto) == D_DESCONHECIDO) {
        snprintf(msg, sizeof msg,
                 "tipo '%s' desconhecido (use int, float, str, bool ou None)", tipo->texto);
        erro_semantico(tipo, tipo->texto, msg);
    }
}

/* ================================================================== */
/* Nomes: escopos, definicao e uso                                    */
/* ================================================================== */

/* Procura uma FUNCAO visivel daqui, subindo pela cadeia de escopos */
static Simbolo *buscar_funcao_visivel(const char *nome) {
    char escopo[MAX_LEXEMA];
    strcpy(escopo, escopo_atual());
    while (1) {
        Simbolo *s = simbolos_buscar(nome, escopo);
        if (s != NULL && s->categoria == S_FUNCAO)
            return s;
        if (strcmp(escopo, "global") == 0)
            return NULL;
        char pai[MAX_LEXEMA];
        escopo_pai(pai, escopo);
        strcpy(escopo, pai);
    }
}

/* O nome existe em algum escopo que NAO e' visivel daqui? (para a mensagem) */
static const char *escopo_invisivel(const char *nome) {
    for (Simbolo *s = simbolos_primeiro(); s != NULL; s = s->proximo_ordem)
        if (strcmp(s->nome, nome) == 0 && s->escopo[0] != '\0'
            && strcmp(s->escopo, "builtins") != 0)
            return s->escopo;
    return NULL;
}

/* Resolve um nome usado numa expressao e devolve o tipo dele.
 * Sobe a cadeia de escopos como o Python: local -> funcoes que envolvem
 * -> global -> embutidas. */
static TipoDado tipo_do_nome(No *no) {
    char msg[MAX_MENSAGEM];
    char escopo[MAX_LEXEMA];
    strcpy(escopo, escopo_atual());
    int mesmo_escopo = 1;

    while (1) {
        Simbolo *s = simbolos_buscar(no->texto, escopo);
        if (s != NULL) {
            if (mesmo_escopo) {
                /* No escopo do proprio codigo a ordem importa: precisa ter
                 * recebido valor ANTES. Se o nome recebe valor em algum lugar
                 * da funcao, ele e' local na funcao inteira (regra do Python). */
                /* No nivel global, um nome ainda sem valor que tambem e' embutido
                 * (print = 5 mais adiante) ainda vale como a funcao embutida. */
                if (!s->definido && funcao_atual[0] == '\0' && buscar_embutida(no->texto) != -1)
                    return D_FUNCAO;
                if (!s->definido) {
                    if (funcao_atual[0] != '\0')
                        snprintf(msg, sizeof msg,
                                 "variavel local '%s' usada antes de receber um valor", no->texto);
                    else
                        snprintf(msg, sizeof msg,
                                 "'%s' usado antes de ser definido", no->texto);
                    erro_semantico(no, no->texto, msg);
                    return D_DESCONHECIDO;
                }
                return tipo_do_simbolo(s);
            }
            /* Escopo externo: o corpo da funcao so roda quando ela e' chamada,
             * entao basta o nome existir. Sem anotacao o tipo e' desconhecido,
             * porque o valor pode mudar ate a chamada. */
            if (s->categoria == S_FUNCAO)
                return D_FUNCAO;
            if (s->anotado && tipo_conhecido(s->tipo_declarado))
                return s->tipo_declarado;
            return D_DESCONHECIDO;
        }
        if (strcmp(escopo, "global") == 0)
            break;
        char pai[MAX_LEXEMA];
        escopo_pai(pai, escopo);
        strcpy(escopo, pai);
        mesmo_escopo = 0;
    }

    if (buscar_embutida(no->texto) != -1)              /* print, len, ... */
        return D_FUNCAO;

    const char *outro = escopo_invisivel(no->texto);
    if (outro != NULL)
        snprintf(msg, sizeof msg,
                 "'%s' so existe no escopo '%s' e nao e' visivel aqui", no->texto, outro);
    else
        snprintf(msg, sizeof msg, "nome '%s' nao foi definido", no->texto);
    erro_semantico(no, no->texto, msg);
    return D_DESCONHECIDO;
}

/* Um nome recebe um valor (atribuicao, for). Confere a anotacao, se
 * houver, e registra o tipo na tabela. */
static void definir_nome(No *alvo, TipoDado tipo) {
    char msg[MAX_MENSAGEM];
    Simbolo *s = simbolos_buscar(alvo->texto, escopo_atual());
    if (s == NULL)
        return;

    /* Redeclaracao: atribuir a um nome que ja e' funcao neste escopo */
    if (s->categoria == S_FUNCAO && s->definido) {
        snprintf(msg, sizeof msg,
                 "redeclaracao: '%s' ja e' uma funcao neste escopo (linha %d)",
                 alvo->texto, s->linha_definicao);
        erro_semantico(alvo, alvo->texto, msg);
        return;
    }

    if (s->anotado && tipo_conhecido(s->tipo_declarado)) {
        /* Variavel com tipo declarado: o valor precisa ser compativel */
        if (!compativel(s->tipo_declarado, tipo)) {
            snprintf(msg, sizeof msg,
                     "atribuicao incompativel: '%s' e' %s, mas recebeu %s",
                     alvo->texto, nome_tipo[s->tipo_declarado], nome_tipo[tipo]);
            erro_semantico(alvo, alvo->texto, msg);
        }
        s->tipo = s->tipo_declarado;
    } else if (!s->definido) {
        s->tipo = tipo;
    } else if (s->tipo != tipo) {
        s->tipo = D_DESCONHECIDO;      /* recebeu tipos diferentes: Python e' dinamico */
    }
    if (!s->definido) {
        s->definido        = 1;
        s->linha_definicao = alvo->linha;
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

    /* Divisao por zero literal. Com '%', so se a esquerda for numero,
     * porque "%d" % 0 e' formatacao de texto, nao divisao. */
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
    if (!tipo_conhecido(a) || !tipo_conhecido(b))
        return relacional ? D_BOOL : D_DESCONHECIDO;

    int ok = 0;
    TipoDado resultado = D_DESCONHECIDO;

    if (relacional) {                                  /* 1 < 2, "a" < "b" */
        ok = (eh_numero(a) && eh_numero(b)) || (a == D_STRING && b == D_STRING);
        resultado = D_BOOL;
    } else if (strcmp(op, "+") == 0) {                 /* soma ou concatenacao */
        if (eh_numero(a) && eh_numero(b))        { ok = 1; resultado = resultado_numerico(a, b); }
        else if (a == D_STRING && b == D_STRING) { ok = 1; resultado = D_STRING; }
    } else if (strcmp(op, "*") == 0) {                 /* multiplicacao ou repeticao */
        if (eh_numero(a) && eh_numero(b))        { ok = 1; resultado = resultado_numerico(a, b); }
        else if ((a == D_STRING && (b == D_INTEIRO || b == D_BOOL)) ||
                 (b == D_STRING && (a == D_INTEIRO || a == D_BOOL)))
                                                   { ok = 1; resultado = D_STRING; }
    } else if (resto) {                                /* resto ou formatacao */
        if (eh_numero(a) && eh_numero(b))        { ok = 1; resultado = resultado_numerico(a, b); }
        else if (a == D_STRING)                  { ok = 1; resultado = D_STRING; }
    } else if (strcmp(op, "/") == 0) {                 /* divisao sempre da float */
        if (eh_numero(a) && eh_numero(b))        { ok = 1; resultado = D_REAL; }
    } else {                                           /* -  //  ** : so numeros */
        if (eh_numero(a) && eh_numero(b))        { ok = 1; resultado = resultado_numerico(a, b); }
    }

    if (!ok) {                                         /* tipos incompativeis */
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

    /* Calcula o tipo de cada argumento (e confere as operacoes dentro dele) */
    TipoDado tipos_args[MAX_PARAMETROS];
    No      *nos_args[MAX_PARAMETROS];
    int num_args = 0;
    for (No *a = args ? args->filho : NULL; a != NULL; a = a->irmao) {
        TipoDado t = tipo_expr(a);
        if (num_args < MAX_PARAMETROS) {
            tipos_args[num_args] = t;
            nos_args[num_args]   = a;
        }
        num_args++;
    }

    if (alvo == NULL || alvo->tipo != N_NOME)
        return D_DESCONHECIDO;

    if (tipo_alvo == D_FUNCAO) {
        Simbolo *f = buscar_funcao_visivel(alvo->texto);
        if (f != NULL) {
            /* Aridade */
            if (num_args != f->num_parametros) {
                snprintf(msg, sizeof msg,
                         "funcao '%s' espera %d argumento(s), mas recebeu %d",
                         alvo->texto, f->num_parametros, num_args);
                erro_semantico(alvo, alvo->texto, msg);
            } else {
                /* Tipo de cada argumento contra o tipo anotado do parametro */
                for (int i = 0; i < num_args && i < MAX_PARAMETROS; i++)
                    if (!compativel(f->tipos_parametros[i], tipos_args[i])) {
                        snprintf(msg, sizeof msg,
                                 "argumento %d de '%s' deve ser %s, mas recebeu %s",
                                 i + 1, alvo->texto,
                                 nome_tipo[f->tipos_parametros[i]], nome_tipo[tipos_args[i]]);
                        erro_semantico(nos_args[i], alvo->texto, msg);
                    }
            }
            /* Com "-> tipo", o resultado da chamada tem tipo conhecido */
            return tipo_conhecido(f->tipo_retorno) ? f->tipo_retorno : D_DESCONHECIDO;
        }
        int e = buscar_embutida(alvo->texto);
        if (e != -1)
            return embutidas[e].retorno;     /* len -> int, input -> str, ... */
        return D_DESCONHECIDO;
    }

    /* Chamar algo que, com certeza, nao e' funcao (ex.: x = 5; x()) */
    if (tipo_conhecido(tipo_alvo)) {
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
        if (!tipo_conhecido(t))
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

/* x: tipo [= valor] */
static void visitar_declaracao(No *no) {
    char msg[MAX_MENSAGEM];
    No *alvo  = no->filho;
    No *tipo  = alvo ? alvo->irmao : NULL;
    No *valor = tipo ? tipo->irmao : NULL;

    conferir_anotacao(tipo);
    TipoDado declarado = tipo ? tipo_de_anotacao(tipo->texto) : D_DESCONHECIDO;

    Simbolo *s = simbolos_buscar(alvo->texto, escopo_atual());
    if (s == NULL)
        return;

    /* Redeclaracao no mesmo escopo: declarar de novo, ou declarar um nome
     * que ja tinha valor (variavel, parametro ou funcao) */
    if (s->declarado || s->definido) {
        snprintf(msg, sizeof msg,
                 "redeclaracao de '%s' no mesmo escopo (ja definido na linha %d)",
                 alvo->texto, s->declarado || s->linha_definicao == 0 ? s->linha : s->linha_definicao);
        erro_semantico(alvo, alvo->texto, msg);
    } else {
        s->declarado       = 1;
        s->linha_definicao = alvo->linha;
    }

    if (valor != NULL) {
        TipoDado t = tipo_expr(valor);
        if (!compativel(declarado, t)) {
            snprintf(msg, sizeof msg,
                     "valor incompativel com a declaracao: '%s' e' %s, mas recebeu %s",
                     alvo->texto, nome_tipo[declarado], nome_tipo[t]);
            erro_semantico(alvo, alvo->texto, msg);
        }
        s->definido = 1;
    }
    if (s->categoria == S_VARIAVEL)
        s->tipo = tipo_do_simbolo(s);
}

static void visitar_def(No *no) {
    char msg[MAX_MENSAGEM];

    /* A funcao passa a existir aqui, antes do corpo: permite recursao.
     * Se o nome ja tinha valor neste escopo, e' redeclaracao. */
    Simbolo *f = simbolos_buscar(no->texto, escopo_atual());
    if (f != NULL) {
        if (f->definido || f->declarado) {
            snprintf(msg, sizeof msg,
                     "redeclaracao de '%s' no mesmo escopo (ja definido na linha %d)",
                     no->texto, f->linha_definicao);
            erro_semantico(no, no->texto, msg);
        } else {
            f->definido        = 1;
            f->linha_definicao = no->linha;
        }
    }

    /* Filhos do DEF: PARAMETROS, [TIPO de retorno], BLOCO */
    No *params = no->filho;
    No *corpo  = NULL;
    for (No *c = no->filho; c != NULL; c = c->irmao) {
        if (c->tipo == N_BLOCO) corpo = c;
        if (c->tipo == N_TIPO)  conferir_anotacao(c);
    }

    /* Entra no escopo da funcao. Guarda o contexto anterior para restaurar.
     * O laco e' zerado: 'break' dentro de uma funcao que esta dentro
     * de um while continua invalido. */
    char     funcao_anterior[MAX_LEXEMA];
    Simbolo *simbolo_anterior = funcao_simbolo;
    int      laco_anterior    = profundidade_laco;
    strcpy(funcao_anterior, funcao_atual);
    simbolos_montar_escopo(funcao_atual, escopo_atual(), no->texto);   /* "f" ou "f.g" */
    funcao_simbolo    = f;
    profundidade_laco = 0;

    for (No *p = params ? params->filho : NULL; p != NULL; p = p->irmao) {
        conferir_anotacao(p->filho);                               /* a: tipo */
        for (No *q = params->filho; q != p; q = q->irmao)          /* def f(a, a) */
            if (strcmp(q->texto, p->texto) == 0) {
                snprintf(msg, sizeof msg, "parametro '%s' repetido", p->texto);
                erro_semantico(p, p->texto, msg);
            }
        Simbolo *sp = simbolos_buscar(p->texto, funcao_atual);
        if (sp != NULL) {
            sp->definido        = 1;                 /* parametro ja tem valor */
            sp->linha_definicao = p->linha;
            sp->tipo = (sp->anotado && tipo_conhecido(sp->tipo_declarado))
                       ? sp->tipo_declarado : D_DESCONHECIDO;   /* vem de quem chamar */
        }
    }
    visitar_bloco(corpo);

    strcpy(funcao_atual, funcao_anterior);
    funcao_simbolo    = simbolo_anterior;
    profundidade_laco = laco_anterior;
}

static void visitar_comando(No *no) {
    char msg[MAX_MENSAGEM];
    if (no == NULL)
        return;

    switch (no->tipo) {
    case N_ATRIBUICAO:
        visitar_atribuicao(no);
        break;

    case N_DECLARACAO:
        visitar_declaracao(no);
        break;

    case N_EXPRESSAO:
        tipo_expr(no->filho);
        break;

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

    case N_DEF:
        visitar_def(no);
        break;

    case N_RETURN: {
        if (funcao_atual[0] == '\0') {
            erro_semantico(no, "return", "'return' fora de uma funcao");
            tipo_expr(no->filho);
            break;
        }
        TipoDado t = no->filho ? tipo_expr(no->filho) : D_NONE;   /* return sozinho = None */
        if (funcao_simbolo != NULL && !compativel(funcao_simbolo->tipo_retorno, t)) {
            snprintf(msg, sizeof msg, "funcao '%s' deve retornar %s, mas retorna %s",
                     funcao_simbolo->nome, nome_tipo[funcao_simbolo->tipo_retorno], nome_tipo[t]);
            erro_semantico(no, "return", msg);
        }
        break;
    }

    case N_BREAK:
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
    funcao_simbolo    = NULL;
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
