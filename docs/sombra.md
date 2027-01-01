# Ficha de uso: sombra

A luz do `setLight` faz sombra onde a cena pedir (`#include "ForgeMesh.h"`). Para ver funcionando: cena 21 do `diorama`,
tecla `\`, com a tecla `F` trocando entre uma área e duas.

Os tempos são da placa integrada do dono (Radeon, 1280x720), onde um quadro tem 16,7 ms.

## 1. Uma área: `setShadow`

**Para que serve.** Um jogo visto de cima, ou um lugar pequeno.

```cpp
desc.mesh.shadowMapSize = 2048;               // no main, antes de abrir a janela
forgemesh::setShadow({ meio, 12.0f });        // o centro e o raio, em metros. Vale até a próxima chamada
```

**O raio também é a nitidez.** O mapa inteiro cobre o diâmetro: com 2048 pontos, um raio de 9 m dá um ponto a cada
0,9 cm, e um de 45 m, a cada 4,4 cm. Use o menor raio que cubra o que se vê.

**Cuidado.** Se a área acompanha o jogador, o que sai dela perde a sombra. Num lugar que cabe inteiro, deixe-a parada.

## 2. Perto e longe: `setShadow` com duas áreas

**Para que serve.** Quem olha ao longe, como na primeira pessoa: nítida ao pé, e presente até o fundo.

```cpp
desc.mesh.farShadowMapSize = 2048;            // além do shadowMapSize

using namespace cengine::camera3d;
const float raio = 9.0f;
forgemesh::setShadow({ olhos.position + heading(olhos, { 0.0f, 0.0f, -0.6f * raio }), raio },  // um pouco à frente
                     { meioDaFase, raioDaFase });                                              // parada
```

Na borda da área de perto as duas se misturam, sem linha.

**Quanto custa.** Um segundo desenho de tudo o que faz sombra. Na cena 21, 0,5 ms. Cada mapa de 2048 ocupa 16 MB.

**Quando não usar.** De cima. A `arena` pede as duas só pelos olhos do guerreiro, e assim a vista de cima não paga.

## 3. O que não se desenha

Não há o que ligar: o casco mede cada malha ao carregá-la, e o que está fora da vista não vai para a placa. Vale para
toda cena, e a imagem é a mesma.

- **Quem desenha primeiro é o menor corpo,** seja qual for a ordem em que você pede. A imagem não muda, e evita uma trava da
  placa (task 50 do casco).
- **A sombra se escolhe pela luz,** e não pela câmera: quem está atrás de você ainda faz sombra à sua frente.
- **Com esqueleto,** o tamanho acompanha a pose. Um braço erguido não some.
- **`forgemesh::lastFrameStats().foraDaVista`** diz quantos ficaram de fora.
- **Para comparar,** `forgemesh::setModoDeConferencia({ .descartar = false })` desenha tudo.

**Quanto se ganha.** Com 240 corpos em volta, a placa foi de 5,3 para 4,3 ms.

**Cuidado.** Uma malha grande aparece inteira se um pedaço dela aparece. Um cenário enorme numa malha só não ganha nada:
divida-o em partes.
