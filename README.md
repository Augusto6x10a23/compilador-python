# Compilador para um subconjunto de Python

Trabalho da disciplina de Compiladores (Prof.ª Amanda Danielle Lima de Oliveira), implementado em C (C99).

**Integrantes:** Augusto Mol Ferreira Pena, Italo Eduardo Soares Silva, Lucas Fernandes de Souza

O programa recebe um arquivo `.py` pela linha de comando e executa as três primeiras fases de um compilador:

1. **Análise léxica:** tabela de tokens, erros léxicos com linha e coluna e tabela de símbolos inicial.
2. **Análise sintática:** árvore sintática abstrata (AST) indentada, ou os erros que impedem o programa de pertencer à gramática.
3. **Análise semântica:** escopos, declaração antes do uso, redeclaração, tipos em atribuições e expressões, aridade e tipos dos argumentos, tipo de retorno.

Em toda execução são exibidas a **tabela de tokens**, a **tabela de símbolos** e a **tabela de erros**.

O relatório técnico completo está em [`relatorio.pdf`](relatorio.pdf).

## Como compilar e executar

Requisitos: GCC ou Clang e `make`.

```
make                                # compila
./compilador exemplos/valido.py     # analisa um arquivo
make testes                         # executa os casos de teste
make clean                          # remove o executavel e os objetos
```

## Casos de teste

| Arquivo | O que demonstra |
|---|---|
| `exemplos/valido.py` | programa correto: AST completa, tipos na tabela de símbolos, nenhum erro |
| `exemplos/lexico.py` | tokens variados e erros léxicos |
| `exemplos/erros.py` | um erro léxico ou sintático por linha, com recuperação |
| `exemplos/semantico.py` | um erro de cada verificação semântica |

## Módulos

| Arquivo | Papel |
|---|---|
| `lexer.c/.h` | autômatos dos tokens, tabela de tokens, pilha de indentação |
| `parser.c/.h` | analisador sintático por descida recursiva (LL(1)) |
| `semantic.c/.h` | analisador semântico: percurso da AST |
| `ast.c/.h` | criação, impressão e liberação da árvore |
| `simbolos.c/.h` | tabela de símbolos como tabela hash com encadeamento |
| `erros.c/.h` | tabela de erros comum às três fases |
| `comum.c/.h` | limites e utilitários |
| `main.c` | executa as fases e imprime os resultados |

## Sublinguagem aceita

Funções (`def`, com parâmetros e retorno anotados ou não), declarações com tipo (`x: int = 5`), atribuições (`=`, `+=`, `-=`, `*=`, `/=`), expressões aritméticas, relacionais e lógicas, `if/elif/else`, `while`, `for ... in`, `return`, `break`, `continue`, `pass` e chamadas de função. A gramática completa em EBNF está no topo de `parser.c` e no relatório.

## Uso de IA generativa

Declarado na seção 9 do relatório, conforme o enunciado.
