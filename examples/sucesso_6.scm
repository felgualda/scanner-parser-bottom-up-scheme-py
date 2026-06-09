;; examples/sucesso_6.scm
(define (calcula_desconto valor)
    (let* ((taxa 10)
           (desconto (/ valor taxa)))
        (- valor desconto)
    )
)