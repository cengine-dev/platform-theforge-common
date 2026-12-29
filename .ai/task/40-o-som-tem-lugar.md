# 40 - O som tem lugar

- **Status:** done (0.42.0), ouvido no `diorama` em 2026-12-29, pelo som do monitor. Trocar de fone com o jogo aberto não foi testado
- **Categoria:** Plataforma
- **Origem:** etapa 2 do [roteiro do som](../../../cengine/.ai/roteiro-som.md)

O `AudioPlayer` toca com volume e lado, e repete um som até alguém pará-lo. A conta de quem
ouve o quê é da `cengine::audio3d`; aqui chegam só dois números. Os jogos 2D compilam este
arquivo com uma `cengine` antiga, e ele não pode pedir um módulo novo.

## O que se mediu no XAudio2

Com a saída capturada e zerada, em silêncio:

| | resultado |
|---|---|
| som mono, sem mexer em nada | cada alto-falante recebe o volume inteiro |
| mudar o volume ou o lado | vai de um ao outro em 1 ms, sem clique |
| `Stop` | corta na hora, no meio da onda: **é o clique** |

Por isso parar um som é calá-lo, e a voz só para de fato quando outro a ocupa.

## Decidido

- **De lado, o som não enfraquece,** e o outro ouvido não se cala de todo.
- **Quem se repete tem vozes só suas,** 16. As 8 dos golpes continuam.
- **Faltou voz, cala o mais baixo.** Se o som novo é o mais baixo de todos, é ele que não toca.
