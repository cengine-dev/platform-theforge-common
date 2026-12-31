# 50 - A trava na sombra

- **Status:** in-progress
- **Categoria:** Plataforma / 3D

O registro da trava (task 46) falou pela primeira vez em 2026-12-31. Cinco quedas, `0x887A0006`, e as cinco no passe de
sombra do mapa de perto:

| quando | onde | desenhos em andamento |
|---|---|---|
| 10:35:19 | diorama | 35 a 46 de 98, de `cubo.bin` a `cubo.bin` |
| 10:48:43 | arena, fase 6, casco 0.51.0 | 14 a 59 de 133, de `fosso/lajes.bin` a `guerreiro.bin` |
| 11:05:34 | arena, fase 6, pelos olhos | 10 a 34 de 132, de `fosso/lajes.bin` a `cubo.bin` |
| 11:06:33 | arena, fase 6, pelos olhos | 10 a 59 de 190, de `fosso/lajes.bin` a `inimigo.bin` |
| 11:21:20 | arena, fase 5, pelos olhos, **com a conferência ligada** | 11 a 37 de 107, de `ladeira/encosta_direita.bin` a `sombra de longe` |

O computador já travava antes de a arena existir, até em outros programas. Mas a sombra é uma parte pequena do quadro, e
cinco em cinco não parece acaso.

## Passos

1. **`conferirComandos` (0.52.0):** o Direct3D confere cada comando nosso, e o log acusa os errados. Provado sem janela: um
   uso certo não gera nada, e uma transição errada é acusada com o nome do recurso.
   **Resultado:** em quatro minutos a 60 quadros por segundo, com uma trava no fim, só o aviso 820, inofensivo, da cor de limpeza da tela. Os
   comandos são válidos.
2. **Em curso, com um ensaio que joga sozinho e fica fora do repositório (`arena/out/ensaio`):** trocar
   uma peça do passe por vez: o pipeline sem shader de fragmento, o `mDepthClampEnable`, o `mSlopeScaledDepthBias`, e o
   mapa que se lê e se reescreve a cada quadro.

   Primeira passada (11:31 a 11:49), a fase 6 sozinha, com a sombra 12 vezes por quadro, em voltas de 120 s:

   | peça | volta 1 | volta 2 |
   |---|---|---|
   | 0, como é | 120 s sem travar | **travou** aos 111 s |
   | 1, com fragmento | 120 s sem travar | 120 s sem travar |
   | 2, sem o `mDepthClampEnable` | 120 s sem travar | **travou** aos 98 s |
   | 3, sem o `mSlopeScaledDepthBias` | **travou** aos 70 s | 120 s sem travar |
   | 4, sem o registro da trava | **travou** aos 22 s | 120 s sem travar |

   O Windows registrou mais uma trava às 11:26, num começo do ensaio que foi reiniciado. O log dela se perdeu, então ela não
   entra na conta.

   O grampo, a inclinação e o registro não são a causa: sem cada um deles, travou igual. Sobra o fragmento, mas por pouco:
   sem ele foram 4 travas em 781 s, e a esse ritmo 240 s passariam limpos por acaso em umas 3 de cada 10 vezes. A segunda
   passada (16:35 a 17:00) repetiu a peça 1 em oito voltas, com a peça 0 em quatro no meio, e **nada travou**, nem a peça 0.
   Não decide: a trava vem em rajadas (dez entre 10:35 e 11:45, e nenhuma nos 26 minutos da tarde, com o mesmo driver e sem
   reiniciar), e as duas só se comparam dentro da mesma rajada. O ensaio agora reveza a 0 e a 1 de minuto em minuto, e para
   com 6 travas. Se as 6 forem da peça 0, a chance de ser acaso é de 1 em 64.

   **Mais uma trava às 19:54**, na fase 5, jogando com o casco 0.54.0: de novo em 'sombra' (marcas 11 a 37 de 111, a sombra de
   perto). São nove lidas, e as nove nesse passe.

## Já descartado, lendo o código

- O mapa ligado para leitura enquanto é escrito: ele mora no conjunto do material, que o passe de sombra não liga.
- Transição faltando entre escrever e ler o mapa.
