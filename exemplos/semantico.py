# Programa com erros semanticos (sintaxe correta, significado errado)

def area(base: float, altura: float) -> float:
    return base * altura / 2

def saudacao(nome: str) -> str:
    return "Ola, " + nome

def dobro(n: int) -> int:
    return "dois"

idade: int = "vinte"
peso: float = 70
peso = "setenta"
peso: str = "x"
def area(lado: float) -> float:
    return lado * lado
a1: float = area(3.0, 4.0)
s1: str = saudacao(42)
print(resultado)
contador = 10
contador()
texto = "abc" - 2
metade = contador / 0
def externa():
    segredo: int = 42
    def interna() -> int:
        return segredo + 1
    return interna()
print(segredo)
v: inteiro = 3
return 5
break
