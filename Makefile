CC = gcc
CFLAGS = -Wall -Wextra
FONTES = main.c tabelas.c lexer.c ast.c parser.c semantico.c

# make          -> compila
# make testes   -> roda os quatro exemplos
# make clean    -> apaga o executavel

compilador: $(FONTES) compilador.h
	$(CC) $(CFLAGS) -o compilador $(FONTES)

testes: compilador
	-./compilador exemplos/lexico.py
	-./compilador exemplos/valido.py
	-./compilador exemplos/erros.py
	-./compilador exemplos/semantico.py

clean:
	rm -f compilador

.PHONY: testes clean
