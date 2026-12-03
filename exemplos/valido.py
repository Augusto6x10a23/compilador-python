# Programa valido: declaracoes com tipo, funcoes, escopos aninhados,
# condicionais, repeticao e chamadas de funcao.

def fatorial(n: int) -> int:
    resultado: int = 1
    while n > 1:
        resultado *= n
        n = n - 1
    return resultado

def media(a: float, b: float) -> float:
    return (a + b) / 2

def classifica(nota: float) -> str:
    if nota >= 7:
        return "aprovado"
    elif nota >= 5:
        return "recuperacao"
    else:
        return "reprovado"

def escala(fator: float) -> float:
    base: float = 10
    def aplica(valor: float) -> float:
        return valor * base * fator
    return aplica(2)

nome: str = "Ana"
nota_final: float = media(6, 8.5)
situacao: str = classifica(nota_final)
total: int = 0
for i in range(5):
    total += fatorial(i)
mensagem: str = nome + " esta " + situacao
print(mensagem, total, escala(1.5))
