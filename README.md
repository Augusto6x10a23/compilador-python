# Compilador para um subconjunto de Python

Trabalho da disciplina de Compiladores (Prof. Amanda Danielle Lima de Oliveira), implementado em C.

**Integrantes:** Augusto Mol, Italo Eduardo Soares Silva, Lucas Fernandes

O programa recebe um arquivo `.py` e executa as três primeiras fases de um compilador:

1. **Análise léxica:** lista de tokens reconhecidos.
2. **Análise sintática:** árvore sintática abstrata (AST), ou a lista de erros que impedem o programa de pertencer à gramática.
3. **Análise semântica:** verificações de significado, com emissão de erros.

Em toda execução são exibidas a **tabela de tokens**, a **tabela de símbolos** e a **tabela de erros**.

## Como compilar e executar

```
make                                # compila
./compilador exemplos/valido.py     # executa sobre um arquivo
make testes                         # executa os quatro exemplos
```

Sem `make`: `gcc -Wall -Wextra -o compilador main.c tabelas.c lexer.c ast.c parser.c semantico.c`

| Exemplo | O que demonstra |
|---|---|
| `exemplos/lexico.py` | tokens e erros léxicos (`!` sozinho, caractere inválido) |
| `exemplos/valido.py` | programa correto: AST completa e tabela de símbolos com tipos |
| `exemplos/erros.py` | erros léxicos e sintáticos, um por linha com problema |
| `exemplos/semantico.py` | um erro de cada verificação semântica |

## Estrutura do código

| Arquivo | Papel |
|---|---|
| `compilador.h` | estruturas (`Token`, `Erro`, `Simbolo`, `No`) e protótipos compartilhados |
| `tabelas.c` | as três tabelas, as funções que as preenchem e as que as imprimem |
| `lexer.c` | analisador léxico: um autômato finito por função |
| `ast.c` | criação, impressão e liberação da árvore |
| `parser.c` | analisador sintático por descida recursiva |
| `semantico.c` | analisador semântico: percurso da AST |
| `main.c` | executa as fases em ordem |

As tabelas são vetores de `struct` definidos uma única vez em `tabelas.c` e declarados como `extern` em `compilador.h`, para que todas as fases leiam e escrevam nas mesmas tabelas.

## 1. Análise léxica

Cada categoria de token tem uma expressão regular e um autômato finito determinístico, implementado numa função `ler_*`. Um despachante escolhe o autômato pelo primeiro caractere. Abreviações: `d` = dígito `[0-9]`, `l` = letra `[a-zA-Z]`.

| Token | Expressão regular | Função |
|---|---|---|
| Palavra reservada | união das 35 palavras do Python | `ler_identificador` + consulta à lista |
| Identificador | `(l\|_)(l\|d\|_)*` | `ler_identificador` |
| Inteiro / Real | `d+` / `d+\.d+` | `ler_numero` |
| String | `"([^"\\\n]\|\\.)*"` e a versão com aspas simples | `ler_string` |
| Comentário | `#[^\n]*` (descartado) | despachante |
| Operadores e delimitadores | `+ - * / // % ** == != < > <= >= = += -= *= /= ( ) [ ] { } , : . ;` | `ler_operador` |
| NEWLINE, INDENT, DEDENT | gerados pela pilha de indentação | `tratar_indentacao` |

Decisões:

- **Maior lexema possível.** O autômato anda enquanto houver transição e guarda o último estado final visitado. Em `3.x`, ele volta para o `3` e devolve `INTEIRO`.
- **Palavras reservadas** são reconhecidas como identificador e depois consultadas na lista, comparando tamanho e conteúdo (assim `in` não casa com `import`).
- **Indentação não é regular**, porque exige lembrar os níveis anteriores. Por isso usa uma pilha: recuo maior empilha e gera INDENT; recuo menor desempilha e gera um DEDENT por nível retirado. Linhas em branco e linhas só com comentário são ignoradas.
- O léxico termina com um token **EOF**, que o parser usa como sentinela.

## 2. Análise sintática

Gramática (`{ }` = zero ou mais vezes, `[ ]` = opcional):

```
programa   -> { comando } EOF
comando    -> if | while | def | simples NEWLINE
simples    -> 'return' [expr] | 'pass' | 'break' | 'continue' | expr [ ATRIB expr ]
if         -> 'if' expr ':' bloco { 'elif' expr ':' bloco } [ 'else' ':' bloco ]
while      -> 'while' expr ':' bloco
def        -> 'def' IDENT '(' [ IDENT { ',' IDENT } ] ')' ':' bloco
bloco      -> NEWLINE INDENT comando { comando } DEDENT

expr       -> e { 'or' e }
e          -> nao { 'and' nao }
nao        -> 'not' nao | comparacao
comparacao -> soma [ OP_REL soma ]
soma       -> termo { ('+'|'-') termo }
termo      -> fator { ('*'|'/'|'//'|'%') fator }
fator      -> ('+'|'-') fator | potencia
potencia   -> primario [ '**' fator ]
primario   -> atomo { '(' [ expr { ',' expr } ] ')' }
atomo      -> IDENT | INTEIRO | REAL | STRING | 'True' | 'False' | 'None' | '(' expr ')'
```

Decisões:

- **Descida recursiva:** cada regra é uma função. O token atual decide qual alternativa seguir (LL(1)).
- **Precedência pelos níveis da gramática:** quanto mais abaixo, mais forte o operador. `2 + 3 * 4` vira `2 + (3 * 4)`.
- **Laço no lugar de recursão à esquerda:** `soma -> soma '+' termo` causaria recursão infinita, então vira um `while`, que também garante associatividade à esquerda.
- **`**` associa à direita** (`2 ** 3 ** 2` = `2 ** (3 ** 2)`), por isso usa recursão em vez de laço.
- **Atribuição:** o parser lê uma expressão e, se vier `=` em seguida, era atribuição. Depois confere se o lado esquerdo é um nome.
- **AST:** cada nó tem um ponteiro para o primeiro filho e outro para o próximo irmão, o que permite qualquer número de filhos. Os nós são alocados com `malloc` e liberados em `liberar_ast`. Parênteses, `:` e INDENT/DEDENT não viram nós.
- **Tabela de símbolos:** recebe funções, parâmetros e variáveis (na primeira atribuição), com o escopo (`global` ou o nome da função).
- **Recuperação de erro (modo pânico):** registra só o primeiro erro de cada comando e descarta tokens até o fim da linha (ou até o fim do bloco, se o comando tinha um), retomando a análise no comando seguinte.

## 3. Análise semântica

Percorre a AST na ordem do código. Só é executada quando não há erros léxicos nem sintáticos, porque uma árvore incompleta geraria erros falsos.

| Verificação | Exemplo que gera erro |
|---|---|
| Nome usado sem ter sido definido, ou antes de ser definido | `print(y)` sem `y` atribuído antes |
| Variável local usada antes de receber valor | `z = z + 1` dentro de uma função |
| Número errado de argumentos | `def f(a, b)` chamada como `f(1)` |
| Chamar algo que não é função | `x = 5` e depois `x()` |
| `return` fora de função | `return 1` no nível global |
| `break` / `continue` fora de laço | `break` fora de um `while` |
| Tipos incompatíveis numa operação | `"abc" - 5`, `"a" + 1`, `-"texto"`, `None + 1` |
| Divisão por zero literal | `x / 0`, `x % 0` |
| Parâmetro repetido | `def f(a, a)` |

Decisões:

- **Busca de nomes** na ordem do Python: escopo local, global, funções embutidas (`print`, `len`, `input`, ...).
- **Ordem de definição:** um campo `definido` na tabela de símbolos é ligado quando o percurso passa pela definição. No nível global, um nome precisa estar definido antes do uso. Dentro de uma função basta existir, porque o corpo só executa quando a função é chamada.
- **Tipagem dinâmica:** em Python, o tipo de uma variável pode mudar. O analisador infere tipos (`int`, `float`, `str`, `bool`, `None`, `funcao`) e usa **desconhecido** quando não há certeza. Só acusa erro quando o tipo dos dois lados é conhecido. Se uma variável recebe tipos diferentes, ela passa a ser desconhecida.

## Limitações

- Fora da gramática: `for`, listas, fatiamento (`s[1:]`), `import`, classes, bloco na mesma linha (`if x: pass`), comparação encadeada (`a < b < c`) e números hexadecimais.
- Strings com aspas triplas não são reconhecidas.
- Quebra de linha dentro de parênteses gera NEWLINE (no Python real, não gera).
- Função dentro de função não enxerga as variáveis da função externa.
- A coluna conta bytes: numa linha com acento antes do token, ela fica deslocada.
