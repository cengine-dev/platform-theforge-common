# 35 - A troca de cenário

- **Status:** done (0.37.0), medida na cena 11 do `diorama` em 2026-12-28
- **Categoria:** Plataforma / 3D
- **Roteiro (cengine):** [fases](../../../cengine/.ai/roteiro-fases.md), etapa 3

## A pergunta

Trocar uma fase inteira cabe no escurecer da tela, numa chamada só? Se couber, acabou. Se
não couber, o pacote passa a carregar um item por quadro.

## Como se mede

Cena 11 do `diorama` (tecla `-`). Cada cenário tem 21 malhas, 21 materiais, 40 texturas,
10 animações e 10 bonecos, uns 6 MB em arquivos: umas 60 vezes o que a arena carrega.
Cada troca escreve uma linha `[troca]` no registro, com o tempo de soltar, de carregar cada
tipo, o pior quadro e a memória no pico e depois.

**O que ela não mede:** texturas grandes (as daqui têm 87 KB) e a primeira leitura do disco,
porque o Windows guarda os arquivos na memória depois da primeira vez.

## O que entrou

`forgeframe::setClearColor`: a cor de fundo do próximo quadro. **Vale para um quadro só**,
para a cor de uma fase não sobrar na outra.

## Resultado

41 trocas, com a tela sincronizada ao monitor, sempre soltando antes de carregar:

| | mediana | máximo |
|---|---|---|
| carregar tudo | 19,6 ms | 21,6 ms |
| pior quadro da troca | 19,9 ms | 32,2 ms |

Os materiais, com 40 texturas, levam perto de dois terços da carga; as malhas, um terço; a
animação, meio milissegundo. A memória ficou em 116,2 MB da segunda troca à última. Na
primeira eram 176,2 MB, e a causa não foi investigada.

**Decisão: a troca é uma chamada só.** O pior caso são dois quadros com a tela preta, e o
dono não viu tranco. Carregar um item por quadro não entra.

**A ordem é soltar, esperar `Stats::esperandoGpu` chegar a zero e carregar.** Assim só há um
cenário na memória. A ordem contrária está na cena (tecla `O`), mas não foi medida.

**Quando reabrir:** uma fase com texturas grandes, ou uma travada vista num jogo.
