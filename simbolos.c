/*
 * simbolos.c
 * Tabela de simbolos como tabela hash com encadeamento separado.
 *
 * - A funcao hash usa so o NOME. Assim todas as entradas com o mesmo
 *   nome (em escopos diferentes) caem no mesmo balde, e a busca por
 *   nome + escopo percorre uma lista curta.
 * - Colisoes (nomes diferentes no mesmo balde) ficam numa lista ligada
 *   pelo campo 'proximo'.
 * - Uma segunda lista, por 'proximo_ordem', guarda a ordem de insercao
 *   para a impressao sair na ordem em que os nomes apareceram.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "simbolos.h"

/* Nomes dos tipos de dado, na mesma ordem do enum TipoDado */
const char *nome_tipo[] = {
    "-", "desconhecido", "int", "float", "str", "bool", "None", "funcao"
};

static const char *nome_categoria[] = {
    "pendente", "variavel", "funcao", "parametro", "embutida"
};

static Simbolo *tabela[TAM_TABELA_HASH];   /* os baldes (comecam em NULL) */
static Simbolo *primeiro = NULL;           /* lista em ordem de insercao  */
static Simbolo *ultimo   = NULL;
static int      quantidade = 0;

/* Funcao hash djb2: h = h * 33 + c, para cada caractere do nome */
static int hash(const char *nome) {
    unsigned long h = 5381;
    for (int i = 0; nome[i] != '\0'; i++)
        h = h * 33 + (unsigned char)nome[i];
    return (int)(h % TAM_TABELA_HASH);
}

/* Cria um simbolo novo e o encadeia no balde e na lista de ordem */
static Simbolo *criar(const char *nome, const char *escopo,
                      Categoria categoria, int linha) {
    Simbolo *s = malloc(sizeof(Simbolo));
    if (s == NULL) {
        printf("erro: memoria insuficiente\n");
        exit(1);
    }
    copiar_lexema(s->nome, nome, (int)strlen(nome));
    copiar_lexema(s->escopo, escopo, (int)strlen(escopo));
    s->categoria      = categoria;
    s->tipo           = (categoria == S_FUNCAO) ? D_FUNCAO : D_NAO_ANALISADO;
    s->linha          = linha;
    s->definido       = 0;
    s->declarado      = 0;
    s->linha_definicao = 0;
    s->num_parametros = 0;
    s->anotado        = 0;
    s->tipo_declarado = D_NAO_ANALISADO;
    s->tipo_retorno   = D_NAO_ANALISADO;
    for (int i = 0; i < MAX_PARAMETROS; i++)
        s->tipos_parametros[i] = D_NAO_ANALISADO;

    s->balde   = hash(s->nome);
    s->proximo = tabela[s->balde];        /* insere no inicio do balde */
    tabela[s->balde] = s;

    s->proximo_ordem = NULL;              /* insere no fim da lista de ordem */
    if (ultimo == NULL) primeiro = s;
    else                ultimo->proximo_ordem = s;
    ultimo = s;

    quantidade++;
    return s;
}

Simbolo *simbolos_buscar(const char *nome, const char *escopo) {
    for (Simbolo *s = tabela[hash(nome)]; s != NULL; s = s->proximo)
        if (strcmp(s->nome, nome) == 0 && strcmp(s->escopo, escopo) == 0)
            return s;
    return NULL;
}

/* Existe alguma entrada com este nome, em qualquer escopo? */
static int nome_existe(const char *nome) {
    for (Simbolo *s = tabela[hash(nome)]; s != NULL; s = s->proximo)
        if (strcmp(s->nome, nome) == 0)
            return 1;
    return 0;
}

void simbolos_registrar_identificador(const char *nome, int tam, int linha) {
    char texto[MAX_LEXEMA];
    copiar_lexema(texto, nome, tam);
    if (!nome_existe(texto))
        criar(texto, "", S_PENDENTE, linha);
}

Simbolo *simbolos_declarar(const char *nome, Categoria categoria,
                           const char *escopo, int linha) {
    Simbolo *s = simbolos_buscar(nome, escopo);
    if (s != NULL)                       /* ja declarado neste escopo */
        return s;

    s = simbolos_buscar(nome, "");       /* entrada pendente do lexico? */
    if (s != NULL) {
        copiar_lexema(s->escopo, escopo, (int)strlen(escopo));
        s->categoria = categoria;
        s->tipo      = (categoria == S_FUNCAO) ? D_FUNCAO : D_NAO_ANALISADO;
        s->linha     = linha;
        return s;
    }
    return criar(nome, escopo, categoria, linha);   /* mesmo nome, outro escopo */
}

TipoDado tipo_de_anotacao(const char *nome) {
    if (strcmp(nome, "int") == 0)   return D_INTEIRO;
    if (strcmp(nome, "float") == 0) return D_REAL;
    if (strcmp(nome, "str") == 0)   return D_STRING;
    if (strcmp(nome, "bool") == 0)  return D_BOOL;
    if (strcmp(nome, "None") == 0)  return D_NONE;
    return D_DESCONHECIDO;
}

void simbolos_montar_escopo(char destino[], const char *pai, const char *nome) {
    char caminho[2 * MAX_LEXEMA + 2];
    if (strcmp(pai, "global") == 0)
        strcpy(caminho, nome);
    else {
        strcpy(caminho, pai);
        strcat(caminho, ".");
        strcat(caminho, nome);
    }
    copiar_lexema(destino, caminho, (int)strlen(caminho));   /* corta se passar do limite */
}

Simbolo *simbolos_primeiro(void) { return primeiro; }
int      simbolos_quantidade(void) { return quantidade; }

void imprimir_simbolos(void) {
    printf("\n=== TABELA DE SIMBOLOS (%d) - hash com %d baldes ===\n",
           quantidade, TAM_TABELA_HASH);
    if (quantidade == 0) {
        printf("nenhum simbolo\n");
        return;
    }
    printf("%-18s %-10s %-13s %-20s %-6s %s\n",
           "NOME", "CATEGORIA", "TIPO", "ESCOPO", "LINHA", "BALDE");
    for (Simbolo *s = primeiro; s != NULL; s = s->proximo_ordem)
        printf("%-18s %-10s %-13s %-20s %-6d %d\n",
               s->nome, nome_categoria[s->categoria], nome_tipo[s->tipo],
               s->escopo[0] != '\0' ? s->escopo : "-", s->linha, s->balde);
}

void liberar_simbolos(void) {
    Simbolo *s = primeiro;
    while (s != NULL) {
        Simbolo *proximo = s->proximo_ordem;   /* guarda antes de liberar */
        free(s);
        s = proximo;
    }
    for (int i = 0; i < TAM_TABELA_HASH; i++)
        tabela[i] = NULL;
    primeiro = ultimo = NULL;
    quantidade = 0;
}
