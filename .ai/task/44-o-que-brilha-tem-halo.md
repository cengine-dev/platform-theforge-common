# 44 - O que brilha tem halo

- **Status:** done (0.46.0), visto no `diorama` em 2026-12-29
- **Categoria:** Plataforma / 3D
- **Origem:** etapa 2 do [roteiro da luz](../../../cengine/.ai/roteiro-luz.md)

Com `mesh.halo`, o que passa do teto da tela se espalha em volta e soma ao resto.

## Decidido

- **Só o que passa do limite,** e o limite padrão é o teto da tela. Uma parede branca ao sol comum fica de
  fora. A conta é a `sobraDoHalo`, no `CurvaDeTom.h`, com teste.
- **Desce por cinco imagens, cada uma com metade da anterior, e volta somando.** São nove passadas, todas
  em imagens menores que a janela.
- **O halo entra antes da curva.** Ele é luz a mais, e por isso não estoura nem muda de cor.
- **Três números para o jogo:** onde começa, a força e o tamanho.
- **A sobra nunca chega a 10.** Um ponto ofuscante não lava a tela inteira.
- **Ligar o halo liga o `hdr`.** Sem ele nada passa do teto.
- **Força zero não custa nada na placa.** Sem `mesh.halo`, nem as imagens existem.
