(define calcular-juros
  (lambda (capital taxa meses)
    (let* ((fator (+ 1 (/ taxa 100)))
           (limite meses))
      (if (< meses 1)
          capital
          (do ((m 0 (+ m 1))
               (montante capital (* montante fator)))
              ((= m limite) montante)
              (registra-mes m montante))))))