# 39 - Onde o quadro demora

- **Status:** done (0.41.0): a medida funciona. A causa do engasgo da cripta segue em aberto, na task 09 da arena
- **Categoria:** Plataforma
- **Origem:** o quadro lento e isolado da cripta, na arena

Um quadro da cripta levou 160 ms numa partida, 86 ms em outra e nada numa terceira, com os
mesmos arquivos. A média não muda, e o pior tempo sozinho não diz de quem é a culpa.

O casco é quem vê o quadro inteiro, então a medida mora aqui, e não no jogo. Cada quadro é
partido em cinco, e o que passar de 25 ms vai para o log com as cinco partes, quanto o
processador trabalhou de fato, e se a janela estava sem foco.

| o que aparece alto | de quem é |
|---|---|
| jogo, com processador alto | do nosso código |
| jogo, com processador perto de zero | arquivo, trava, ou outro programa com a vez |
| placa ou tela | da placa de vídeo, do driver ou do Windows |
| janela | redimensionar, arrastar ou trocar de janela |

**Os registros anteriores ficam.** O The-Forge apaga o log ao abrir: uma partida inteira se
perdeu porque o jogo foi aberto de novo.
