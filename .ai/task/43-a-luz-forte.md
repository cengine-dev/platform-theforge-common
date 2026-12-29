# 43 - A luz forte não é cortada

- **Status:** done (0.45.0), visto no `diorama` em 2026-12-29
- **Categoria:** Plataforma / 3D
- **Origem:** etapa 1 do [roteiro da luz](../../../cengine/.ai/roteiro-luz.md)

A tela mostra de 0 a 1. Uma explosão passa de 4 no chão em volta dela, e cada canal era cortado
sozinho: o laranja virava amarelo claro.

Com `mesh.hdr`, a cena se desenha numa imagem à parte, que guarda valores acima de 1. Antes do primeiro
texto ela vai para a tela por uma curva.

## Decidido

- **A curva olha o canal mais forte, e os outros dois o acompanham.** Até 0,8 nada muda. É a mesma
  conta no shader e nos testes: os dois incluem o `CurvaDeTom.h`.
- **Muito acima do teto, a cor clareia um pouco.** Sem isso uma luz ofuscante pareceria só uma cor chapada.
- **Dois números para o jogo:** a exposição e onde a compressão começa. Em 1, a curva corta como antes, e
  é assim que a cena compara.
- **16 bits por canal.** O formato de 11 pesa metade, e tem menos passos que a tela nos tons claros.
- **Nasce desligado.** Sem ele não há imagem, shader nem passada a mais.
- **O texto não passa pela curva,** porque a conversão acontece antes dele.

## A medida

O casco agora mede quanto a placa de vídeo leva por quadro, e quanto disso é a ida para a tela
(`RelogioDaPlaca.h`). A espera que o registro já mostrava não serve: a 60 quadros por segundo, a placa
folgada e a placa no limite esperam pela mesma tela.
