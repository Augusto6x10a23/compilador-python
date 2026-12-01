# Compilador para um subconjunto de Python

Trabalho da disciplina de Compiladores, implementado em C.

**Integrantes:** Augusto Mol, Italo Eduardo Soares Silva, Lucas Fernandes

## Fases implementadas
- Analise lexica: automatos finitos, tabela de tokens e tabela de erros

## Como compilar e executar
```
gcc -Wall -Wextra -o compilador main.c tabelas.c lexer.c
./compilador exemplos/lexico.py
```

## Arquivos
| Arquivo | Papel |
|---|---|
| `compilador.h` | estruturas e prototipos compartilhados |
| `tabelas.c` | tabelas e impressao |
| `lexer.c` | analisador lexico (automatos) |
| `main.c` | executa as fases |
