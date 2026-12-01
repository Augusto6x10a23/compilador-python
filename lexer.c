/*
 * lexer.c
 * Analisador lexico. Cada funcao ler_* implementa um dos automatos
 * da especificacao. Produz tres coisas:
 *   - a tabela de tokens (definida aqui);
 *   - os erros lexicos, na tabela de erros;
 *   - a tabela de simbolos inicial: cada identificador novo e' registrado.
 */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "lexer.h"
#include "erros.h"
#include "simbolos.h"

/* Nomes dos tipos de token, na mesma ordem do enum TipoToken */
const char *nome_token[] = {
    "PALAVRA_RESERVADA", "IDENTIFICADOR", "INTEIRO", "REAL", "STRING",
    "OP_ARITMETICO", "OP_RELACIONAL", "ATRIBUICAO", "DELIMITADOR",
    "NEWLINE", "INDENT", "DEDENT", "EOF"
};

Token tokens[MAX_TOKENS];
int   num_tokens = 0;

static const char *reservadas[] = {
    "False", "None", "True", "and", "as", "assert", "async", "await",
    "break", "class", "continue", "def", "del", "elif", "else", "except",
    "finally", "for", "from", "global", "if", "import", "in", "is",
    "lambda", "nonlocal", "not", "or", "pass", "raise", "return", "try",
    "while", "with", "yield"
};
#define NUM_RESERVADAS ((int)(sizeof(reservadas) / sizeof(reservadas[0])))

/* Estado do analisador lexico (visivel so neste arquivo) */
static char texto[MAX_TEXTO];      /* arquivo inteiro, terminado em '\0' */
static int  pos = 0;               /* indice do caractere atual          */
static int  linha = 1;
static int  inicio_da_linha = 0;   /* indice do 1o caractere da linha    */
static int  pilha[MAX_PILHA];      /* niveis de indentacao; pilha[0] = 0 */
static int  topo = 0;
static int  linha_tem_token = 0;   /* a linha atual ja gerou algum token? */

static int eh_letra(char c)  { return isalpha((unsigned char)c) || c == '_'; }
static int eh_digito(char c) { return isdigit((unsigned char)c); }

/* Coluna (comecando em 1) de um indice do texto, na linha atual */
static int coluna_de(int indice) { return indice - inicio_da_linha + 1; }

static void erro_lexico(const char *mensagem, const char *lexema, int tam, int coluna) {
    registrar_erro("LEXICO", linha, coluna, lexema, tam, mensagem);
}

static void adicionar_token(TipoToken tipo, const char *lexema, int tam, int coluna) {
    static int avisou_limite = 0;
    /* Uma posicao fica sempre reservada para o token EOF */
    if (tipo != T_EOF && num_tokens >= MAX_TOKENS - 1) {
        if (!avisou_limite) {
            erro_lexico("limite de tokens atingido; o resto foi ignorado", "", 0, coluna);
            avisou_limite = 1;
        }
        return;
    }
    tokens[num_tokens].tipo   = tipo;
    tokens[num_tokens].linha  = linha;
    tokens[num_tokens].coluna = coluna;
    if (copiar_lexema(tokens[num_tokens].lexema, lexema, tam))
        erro_lexico("lexema maior que o limite (foi cortado)", lexema, tam, coluna);
    num_tokens++;

    if (tipo != T_NEWLINE && tipo != T_INDENT && tipo != T_DEDENT && tipo != T_EOF)
        linha_tem_token = 1;
}

/* Compara tamanho E caracteres: assim "in" nao casa com "import" */
static int eh_reservada(int inicio, int tam) {
    for (int i = 0; i < NUM_RESERVADAS; i++)
        if ((int)strlen(reservadas[i]) == tam &&
            strncmp(&texto[inicio], reservadas[i], tam) == 0)
            return 1;
    return 0;
}

/* Figura 2: (l|_)(l|d|_)*  -> depois consulta a lista de reservadas */
static void ler_identificador(void) {
    int inicio = pos;
    while (eh_letra(texto[pos]) || eh_digito(texto[pos]))
        pos++;
    int tam = pos - inicio;
    if (eh_reservada(inicio, tam)) {
        adicionar_token(T_RESERVADA, &texto[inicio], tam, coluna_de(inicio));
    } else {
        adicionar_token(T_IDENT, &texto[inicio], tam, coluna_de(inicio));
        /* tabela de simbolos inicial: o nome entra na 1a vez que aparece */
        simbolos_registrar_identificador(&texto[inicio], tam, linha);
    }
}

/* Figura 3: q0 -d-> q1 (final, inteiro) -.-> q2 -d-> q3 (final, real)
 * Guarda o ultimo estado final para voltar a ele (caso "3.x"). */
static void ler_numero(void) {
    int inicio = pos;
    int estado = 0;
    int fim_valido = pos;
    TipoToken tipo_valido = T_INTEIRO;

    while (1) {
        char c = texto[pos];
        if      (estado == 0 && eh_digito(c)) estado = 1;
        else if (estado == 1 && eh_digito(c)) estado = 1;
        else if (estado == 1 && c == '.')     estado = 2;
        else if (estado == 2 && eh_digito(c)) estado = 3;
        else if (estado == 3 && eh_digito(c)) estado = 3;
        else break;                                   /* sem seta: para */
        pos++;
        if (estado == 1) { fim_valido = pos; tipo_valido = T_INTEIRO; }
        if (estado == 3) { fim_valido = pos; tipo_valido = T_REAL; }
    }
    pos = fim_valido;                                 /* volta ao ultimo final */
    adicionar_token(tipo_valido, &texto[inicio], pos - inicio, coluna_de(inicio));
}

/* Figura 4: q0 -aspa-> q1 ; q1 -x-> q1 ; q1 -\-> q2 -qualquer-> q1 ; q1 -aspa-> q3 */
static void ler_string(void) {
    int inicio = pos;
    char aspa = texto[pos];
    int estado = 1;
    pos++;

    while (estado != 3) {
        char c = texto[pos];
        if (c == '\0' || c == '\n') {                 /* sem seta: string nao fechada */
            erro_lexico("string nao fechada", &texto[inicio], pos - inicio, coluna_de(inicio));
            return;
        }
        if      (estado == 1 && c == '\\') estado = 2;
        else if (estado == 1 && c == aspa) estado = 3;
        else if (estado == 2)              estado = 1;
        pos++;
    }
    adicionar_token(T_STRING, &texto[inicio], pos - inicio, coluna_de(inicio));
}

/* Figura 6: operadores e delimitadores. Sempre o maior lexema. */
static void ler_operador(void) {
    int inicio = pos;
    char c = texto[pos++];
    char prox = texto[pos];
    TipoToken tipo;

    if (strchr("()[]{},:.;", c)) {                    /* q11 */
        tipo = T_DELIM;
    } else if (c == '%') {                            /* q3 */
        tipo = T_OP_ARIT;
    } else if (c == '*' || c == '/') {                /* q4 / q6 */
        if (prox == c)        { pos++; tipo = T_OP_ARIT; }   /* ** e // : q5 / q7 */
        else if (prox == '=') { pos++; tipo = T_ATRIB; }     /* *= e /= : q2 */
        else                  tipo = T_OP_ARIT;
    } else if (c == '-' && prox == '>') {             /* -> (anotacao de retorno) */
        pos++;
        tipo = T_DELIM;
    } else if (c == '+' || c == '-') {                /* q1 */
        if (prox == '=') { pos++; tipo = T_ATRIB; }
        else             tipo = T_OP_ARIT;
    } else if (c == '<' || c == '>') {                /* q10 */
        if (prox == '=') pos++;
        tipo = T_OP_REL;
    } else if (c == '=') {                            /* q8 */
        if (prox == '=') { pos++; tipo = T_OP_REL; }
        else             tipo = T_ATRIB;
    } else {                                          /* '!' -> q9, nao e' final */
        if (prox == '=') {
            pos++;
            tipo = T_OP_REL;
        } else {
            erro_lexico("'!' sozinho nao e' operador (esperado '!=')",
                        &texto[inicio], 1, coluna_de(inicio));
            return;
        }
    }
    adicionar_token(tipo, &texto[inicio], pos - inicio, coluna_de(inicio));
}

/* Secao 3.7: chamada no inicio de cada linha. Usa a pilha de niveis. */
static void tratar_indentacao(void) {
    int espacos = 0;
    while (texto[pos] == ' ' || texto[pos] == '\t') {
        if (texto[pos] == '\t') espacos = (espacos / 8 + 1) * 8;  /* tab = ate o proximo multiplo de 8 */
        else                    espacos++;
        pos++;
    }

    char c = texto[pos];
    if (c == '\n' || c == '\r' || c == '#' || c == '\0')
        return;                       /* linha vazia ou so comentario: nao mexe na pilha */

    int coluna = coluna_de(pos);
    if (espacos > pilha[topo]) {
        if (topo + 1 >= MAX_PILHA) {
            erro_lexico("indentacao profunda demais", "", 0, coluna);
            return;
        }
        pilha[++topo] = espacos;
        adicionar_token(T_INDENT, "", 0, coluna);
    } else {
        while (espacos < pilha[topo]) {
            topo--;
            adicionar_token(T_DEDENT, "", 0, coluna);
        }
        if (espacos != pilha[topo])   /* voltou para um nivel que nao existia */
            erro_lexico("indentacao inconsistente (nivel nao corresponde a nenhum bloco)",
                        "", 0, coluna);
    }
}

int analisar_lexico(const char *caminho) {
    FILE *f = fopen(caminho, "r");
    if (f == NULL) {
        printf("erro: nao foi possivel abrir %s\n", caminho);
        return 1;
    }
    int n = (int)fread(texto, 1, MAX_TEXTO - 1, f);
    if (fgetc(f) != EOF) {
        printf("erro: arquivo maior que %d bytes\n", MAX_TEXTO - 1);
        fclose(f);
        return 1;
    }
    fclose(f);
    texto[n] = '\0';

    pilha[0] = 0;
    int inicio_linha = 1;

    /* Despachante: o primeiro caractere escolhe o automato */
    while (texto[pos] != '\0') {
        if (inicio_linha) {
            tratar_indentacao();
            inicio_linha = 0;
            continue;
        }
        char c = texto[pos];
        if (c == '\n') {
            if (linha_tem_token) adicionar_token(T_NEWLINE, "\\n", 2, coluna_de(pos));
            linha_tem_token = 0;
            linha++;
            pos++;
            inicio_da_linha = pos;
            inicio_linha = 1;
        } else if (c == ' ' || c == '\t' || c == '\r') {
            pos++;
        } else if (c == '#') {                            /* Figura 5: descarta */
            while (texto[pos] != '\n' && texto[pos] != '\0')
                pos++;
        } else if (eh_letra(c)) {
            ler_identificador();
        } else if (eh_digito(c)) {
            ler_numero();
        } else if (c == '"' || c == '\'') {
            ler_string();
        } else if (strchr("+-*/%=!<>()[]{},:.;", c)) {
            ler_operador();
        } else {
            /* Caractere invalido. Se for acentuado (UTF-8, mais de um byte),
             * junta os bytes de continuacao para registrar o caractere inteiro. */
            int inicio = pos;
            pos++;
            while (((unsigned char)texto[pos] & 0xC0) == 0x80)
                pos++;
            erro_lexico("caractere invalido", &texto[inicio], pos - inicio, coluna_de(inicio));
        }
    }

    /* Fim do arquivo: fecha a ultima linha, todos os blocos abertos
     * e marca o fim com EOF (o sintatico usa como sentinela). */
    if (linha_tem_token) adicionar_token(T_NEWLINE, "\\n", 2, coluna_de(pos));
    while (topo > 0) {
        topo--;
        adicionar_token(T_DEDENT, "", 0, coluna_de(pos));
    }
    adicionar_token(T_EOF, "EOF", 3, coluna_de(pos));
    return 0;
}

void imprimir_tokens(void) {
    printf("=== TABELA DE TOKENS (%d) ===\n", num_tokens);
    printf("%-20s %-20s %-6s %s\n", "LEXEMA", "TOKEN", "LINHA", "COLUNA");
    for (int i = 0; i < num_tokens; i++)
        printf("%-20s %-20s %-6d %d\n",
               tokens[i].lexema, nome_token[tokens[i].tipo],
               tokens[i].linha, tokens[i].coluna);
}
