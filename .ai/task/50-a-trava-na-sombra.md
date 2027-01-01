# 50 - A trava na sombra

- **Status:** done (0.55.1). Reabrir se travar de novo na sombra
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

3. **A ordem dos desenhos (2026-12-31, à noite).** Com a sombra repetida 12 vezes por quadro, toda trava lida para na
   **primeira** das 12, por volta das marcas 14 a 63 de umas 800. O suspeito deixa de ser a sombra e passa a ser o começo do
   quadro. Uma tentativa por branch, a fase 6 em voltas de 1 min:

   | revezamento | versão | travas | voltas |
   |---|---|---|---|
   | C | `trava/1-aquecer`: a primeira sombra vai para um mapa que ninguém lê | 8 | 25 |
   | C | `trava/2-sem-descanso`: sem esperar o monitor | 0 | 25 |
   | C | `trava/3-rampa`: a sombra do menor corpo para o maior | 0 | 25 |
   | D | `trava/0-ensaio`: a base, sem mudança | 4 | 30 |
   | D | `trava/3-rampa` | 0 | 30 |
   | E, igual ao D | `trava/0-ensaio` | 3 | 30 |
   | E, igual ao D | `trava/3-rampa` | 0 | 30 |

   No C, a 1 tem o mapa a mais e não serve de base para as outras; por isso o D e o E,
   em que só a ordem muda. Somados, 7 travas em 60 voltas contra 0 em 60: a chance de ser acaso é de 1 em 154.

   A causa continua sem prova: a suspeita é a placa falhar ao sair do repouso direto para desenhos grandes. Isso combina com
   a 2 não travar, mas a 2 não foi comparada com a base. A queda do diorama, entre cubos e no meio da sombra, não se encaixa.

   **Correção proposta (`trava/4-correcao`):** `ordenarSombra`, do menor corpo para o maior. A imagem não muda. Entrou
   na 0.54.1. Ainda não foi jogada no uso normal, que é o que decide: por isso esta tarefa continua aberta.

4. **O fragmento (2027-01-01).** A ordem não bastava: com ela e o desenho novo (0.55.0), travou de novo na fase 6, e agora em
   `fosso/lajes.bin` no **fim** da sombra (30 de 65). Juntando todas as travas lidas dessa fase, a placa estava sempre nela, a
   malha mais pesada, ou na vizinha. O passe dos opacos desenha a mesma malha logo depois, e ali nunca travou. A diferença entre
   os dois é o shader de fragmento, a peça 1 do passo 2. De minuto em minuto, na mesma tarde:

   | versão | travas | voltas |
   |---|---|---|
   | 0.55.0 | 6 | 8 |
   | 0.55.0 com o fragmento na sombra (`trava/5-fragmento`) | 0 | 8 |

   A chance de ser acaso é de 1 em 286. Entrou na 0.55.1, com a imagem idêntica, e custa de 0,16 a 0,55 ms.

   **O que não se sabe:** por que a placa trava sem ele. Parece defeito da placa ou do driver dela, porque os comandos são válidos e
   ela já travava em outros programas. A 0.55.0 travava bem mais que as de antes (7 em 60 voltas), mas em outro dia:
   pode ser o desenho novo, pode ser a rajada.

   **Confirmação, no mesmo dia (12:58 a 13:47),** com três voltas corrigidas para cada uma sem: **0 travas em 28 voltas** com a 0.55.1,
   e 4 em 9 com a 0.55.0. Somados os dois ensaios, 0 em 36 contra 10 em 17.

   **No uso normal:** o dono jogou as sete fases na mesma tarde, umas 20 mil imagens seguidas, quase tudo pelos olhos do guerreiro,
   sem travar.

## Já descartado, lendo o código

- O mapa ligado para leitura enquanto é escrito: ele mora no conjunto do material, que o passe de sombra não liga.
- Transição faltando entre escrever e ler o mapa.
