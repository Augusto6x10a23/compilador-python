# Makefile do compilador
#   make          -> compila
#   make testes   -> roda os casos de teste da demonstracao
#   make clean    -> apaga o executavel e os objetos

CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -pedantic
FONTES  = main.c lexer.c parser.c semantic.c ast.c simbolos.c erros.c comum.c
OBJETOS = $(FONTES:.c=.o)

compilador: $(OBJETOS)
	$(CC) $(CFLAGS) -o $@ $(OBJETOS)

# Cada .o depende do seu .c e dos cabecalhos
%.o: %.c *.h
	$(CC) $(CFLAGS) -c $<

testes: compilador
	-./compilador exemplos/valido.py
	-./compilador exemplos/lexico.py
	-./compilador exemplos/erros.py
	-./compilador exemplos/semantico.py

clean:
	rm -f compilador $(OBJETOS)

.PHONY: testes clean
