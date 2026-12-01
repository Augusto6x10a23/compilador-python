# programa valido
def fatorial(n):
    resultado = 1
    while n > 1:
        resultado *= n
        n = n - 1
    return resultado

def classifica(x, limite):
    if x >= limite and not x == 0:
        return "grande"
    elif x < 0:
        return "negativo"
    else:
        return "pequeno"

total = fatorial(5) + 2 * 3 ** 2
print(classifica(total, 100))
nome = "Ana"
pi = 3.14
ativo = True
mensagem = nome + " tem " + str(total)
