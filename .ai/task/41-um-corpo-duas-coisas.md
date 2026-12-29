# 41 - Um corpo que faz duas coisas

- **Status:** done (0.43.0), visto no `diorama` em 2026-12-29
- **Categoria:** Animação
- **Origem:** etapa 1 do [roteiro das camadas](../../../cengine/.ai/roteiro-camadas.md)

Um ator ganha uma camada: um osso, e tudo o que sai dele, segue outro clipe. As pernas andam e os
braços golpeiam.

## Decidido

- **Uma camada por ator.** Duas ninguém pediu.
- **A conta fica sem The-Forge** (`CamadasDeClipes.h`): duas `TransicaoDeClipes`, a do corpo e a da
  camada, e dois números, a força da camada e quanto ela se espalha pelo resto. Em cada osso a
  soma é sempre um.
- **O corpo inteiro é o caso simples da mesma conta:** sem camada, os pesos são idênticos aos de
  antes, e nenhuma máscara existe.
- **O ritmo é de cada clipe.** O `dt` do `update` continua valendo para todos.

A mistura por osso é do The-Forge (`ClipMask`), que já a tinha.
