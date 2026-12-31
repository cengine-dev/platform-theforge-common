# 48 - A sombra perto e longe

- **Status:** done (0.50.0), visto em 2026-12-31
- **Categoria:** Plataforma / 3D
- **Roteiro da primeira pessoa (cengine):** etapa 3

Um mapa de sombra só obriga a escolher: ou ele é pequeno e nítido, e a sombra acaba a poucos metros, ou cobre tudo e ela sai
borrada no pé de quem olha. De cima isso não aparecia, porque a câmera vê sempre o mesmo tamanho de chão.

Agora a cena pode dar duas áreas: `setShadow(perto, longe)`. Cada uma tem o seu mapa. O de perto vale onde alcança, e na
borda dele, no último décimo, um se mistura com o outro.

- **Quem dá uma área só não paga nada:** sem `farShadowMapSize` não há segundo mapa, nem segundo desenho.
- **O custo** é desenhar duas vezes tudo o que faz sombra. A etapa 4 do roteiro devolve parte.
  Medido na cena 21 do `diorama`: 3,5 ms da placa com os dois, contra 2,9 a 3,0 com um.
- O lugar das áreas é da cena. O centro anda em passos de um ponto do mapa, então podem seguir quem olha sem cintilar.
