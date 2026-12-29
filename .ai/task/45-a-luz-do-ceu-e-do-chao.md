# 45 - A luz do céu e a do chão

- **Status:** done (0.47.0), visto no `diorama` em 2026-12-29
- **Categoria:** Plataforma / 3D
- **Origem:** etapa 3 do [roteiro da luz](../../../cengine/.ai/roteiro-luz.md)

Na sombra só chega a ambiente, e com uma cor só todas as faces de um corpo ficam iguais: um cubo vira
uma mancha. Agora ela pode ter duas cores, a do céu e a que volta do chão.

## Decidido

- **`setAmbient(ceu, chao)`, ao lado do `setAmbient` de uma cor.** Um campo novo na `Ambient` teria um
  valor padrão, e mudaria a imagem de quem já a preenche.
- **Com uma cor só, a imagem é a mesma, bit a bit.** Há teste para isso.
- **Não há o que ligar.** São uma soma e uma multiplicação por ponto, sem imagem nem passada a mais.
- **Vale a normal com o relevo do mapa.** Assim o relevo também aparece na sombra.
- **O chão não sabe onde está.** A cor que volta dele é a mesma perto e longe, dentro e fora de casa.
