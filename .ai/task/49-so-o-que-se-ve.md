# 49 - Só o que se vê

- **Status:** done (0.51.0), visto em 2026-12-31
- **Categoria:** Plataforma / 3D
- **Roteiro da primeira pessoa (cengine):** etapa 4
- **Precisa da cengine 0.43.0**

Quem olha em volta tem a maior parte do mundo às costas, e tudo ia para a placa. Agora cada malha ganha uma esfera que a
envolve, medida na carga, e o que está fora da vista não é desenhado. Vale para todas as cenas, sem ninguém pedir.

- **A sombra tem a conta dela.** O que está atrás de quem olha ainda pode fazer sombra à frente, então quem entra no mapa se
  escolhe pela luz.
- **Um corpo animado sai da esfera de repouso** quando ergue o braço. Cada junta tem a sua esfera, e a do corpo envolve todas
  elas, na pose do quadro.
- **Na dúvida, desenha.** Uma malha que não se sabe medir vai sempre à placa, e o log avisa.
- **As luzes** já tinham essa mesma conta, escrita à parte. Agora as duas usam a da `cengine`.

A conta tem teste. A imagem se confere na cena 21 do `diorama`, que liga e desliga o descarte.

## O que não faz

- Não descarta o que está atrás de uma parede: só o que está fora da tela.
- As partículas seguem indo todas.
