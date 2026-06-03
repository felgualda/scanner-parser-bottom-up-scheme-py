def registra_mes(m, montante):
    return print(m)

def calcular_juros(capital, taxa, meses):
    fator = (1 + (taxa / 100))
    limite = meses
    if (meses < 1):
        return capital
    else:
        m = 0
        montante = capital
        while not ((m == limite)):
            registra_mes(m, montante)
            m = (m + 1)
            montante = (montante * fator)
        return montante


# >> Traducao concluida com sucesso!
