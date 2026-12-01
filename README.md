# Compilador para um subconjunto de Python

Trabalho da disciplina de Compiladores, implementado em C.

**Integrantes:** Augusto Mol, Italo Eduardo Soares Silva, Lucas Fernandes

## Fases implementadas
- Analise lexica: automatos finitos, tabela de tokens e tabela de erros
- Analise sintatica: descida recursiva, arvore sintatica abstrata (AST) e tabela de simbolos
- Analise semantica: escopo, uso antes da definicao, tipos, chamadas, return/break fora de contexto

## Como compilar e executar
```
gcc -Wall -Wextra -o compilador main.c tabelas.c lexer.c ast.c parser.c semantico.c
./compilador exemplos/semantico.py
```

## Arquivos
| Arquivo | Papel |
|---|---|
| `compilador.h` | estruturas e prototipos compartilhados |
| `tabelas.c` | tabelas e impressao |
| `lexer.c` | analisador lexico (automatos) |
| `main.c` | executa as fases |
| `ast.c` | criacao, impressao e liberacao da arvore |
| `parser.c` | analisador sintatico (gramatica) |
| `semantico.c` | analisador semantico |
