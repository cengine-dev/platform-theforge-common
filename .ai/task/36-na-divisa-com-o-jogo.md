# 36 - Na divisa com o jogo

- **Status:** done (0.38.0), vista no `diorama` e na arena em 2026-12-28
- **Categoria:** Plataforma
- **Origem:** [segunda revisão de saúde](../../../cengine/.ai/revisao-de-saude.md), T1 a T3,
  e um travamento da placa de vídeo visto em 2026-12-28

## O que entrou

| | o que o jogo escrevia | agora |
|---|---|---|
| T1 | abrir e fechar os subsistemas do The-Forge, com um par de chaves para a ordem | `SubsistemasDoForge` |
| T2 | `deColunaMaior(matriz.m)` em cada desenho | `draw`, `drawSkinned` e `setCamera` com a `Mat4` |
| T3 | a conta da memória de vídeo | `forgeframe::gpuMemoryUsed()` |

## A placa que para de responder

O Windows reinicia o driver quando a placa trava, e tudo o que estava nela se perde
(`0x887A0005`). O casco não olhava: o jogo seguia, o The-Forge esperava 5 segundos a cada
quadro, e a carga seguinte caía com acesso inválido.

Agora o casco pergunta duas vezes por quadro, depois de esperar a GPU e depois de enviar os
comandos. Se ela caiu, registra o motivo, mostra uma mensagem e fecha.

- **Não recria o dispositivo.** Seria recarregar tudo o que o jogo tem na placa, e o casco
  não sabe o que é. Reabrir o jogo faz isso.
- **Fecha sem destrutores.** Eles pediriam coisas a uma placa que não responde.
- **O que não cobre:** a placa cair no meio de uma carga, antes da pergunta seguinte.

A causa dos travamentos daquele dia estava no computador, e não no casco: outros programas
travavam junto, e já havia dezenas deles antes.

## Como se confere

- `diorama` e arena abrem, desenham e fecham como antes.
- Cena 11 do `diorama`, tecla `X`: derruba a placa **só para este programa**
  (`ID3D12Device5::RemoveDevice`, que existe para testar isto). Tem de aparecer a mensagem, e
  o programa fechar ao confirmar.
