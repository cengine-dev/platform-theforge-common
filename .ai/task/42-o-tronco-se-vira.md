# 42 - O tronco se vira

- **Status:** done (0.44.0), visto no `diorama` em 2026-12-29
- **Categoria:** Animação
- **Origem:** etapa 2 do [roteiro das camadas](../../../cengine/.ai/roteiro-camadas.md)

As pernas apontam para onde o corpo anda, e o tronco, para o alvo.

## Decidido

- **O corpo se desenha com o giro das pernas,** e a camada gira por cima, em volta do eixo vertical
  do modelo. Pernas mais torção dá o giro do tronco, e por isso a mão não sai do lugar.
- **As pernas são um desvio limitado a partir do tronco,** e não um ângulo solto. É o que as faz
  passar pela frente do corpo ao trocar de lado, e nunca por trás.
- **A folga dos 90 graus:** quem anda bem de lado oscila em volta do limite, e sem ela as pernas
  trocariam a cada passo.
- **69 graus,** escolhidos pelo dono entre 46, 69 e 92.
- **Andando bem de lado sobra um pouco de pé deslizando:** a torção para em 69 graus, e faltariam
  uns 20. Torcer mais parece quebrado.
