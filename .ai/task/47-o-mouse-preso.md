# 47 - O mouse preso

- **Status:** done (0.49.0), visto em 2026-12-31
- **Categoria:** Plataforma
- **Roteiro da primeira pessoa (cengine):** etapa 2
- **Precisa da cengine 0.42.0**

Para olhar em volta, o mouse não pode parar na borda da tela. A cena pede com `forgeui::mouse().capture(true)`, e o casco
esconde o ponteiro, prende-o à janela e lê o movimento direto do aparelho, sem a aceleração do Windows.

**Solta sempre em:** ESC, trocar de janela, minimizar, abrir o menu da janela, a mensagem da trava e o fim do programa. Depois
disso, um clique dentro da janela prende de novo. Esse clique e esse ESC não chegam ao jogo.

As letras e os números passam a contar como segurados: `forgeui::keyboard().isHeld('w')`. E uma tecla solta com o ALT apertado
não fica mais presa, o que também valia para as setas.

A decisão mora no `PonteiroPreso.h`, sem Windows, e tem teste. O resto se confere na cena 21 do `diorama`.

## O que não faz

- Mouse que informa posição, e não movimento, como o da área de trabalho remota, não gira a vista.
