(define (computa_potencia base expoente)
    (if (< expoente 0)
        0
        (if (= expoente 0)
            1
            (do ((i 1 (+ i 1))
                 (acumulado base (* acumulado base)))
                ((= i expoente) acumulado)
                (display acumulado)
            )
        )
    )
)