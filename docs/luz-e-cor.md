# Ficha de uso: luz e cor

Quatro ferramentas da ponte 3D (`#include "ForgeMesh.h"`). Cada uma se usa sem as outras, menos o halo,
que liga a primeira. Para ver todas funcionando: cena 16 do `diorama`, tecla `]`.

Os tempos são da placa integrada do dono (Radeon, 1280x720), onde um quadro tem 16,7 ms. As passadas de
tela inteira custam sempre o mesmo, com ou sem coisas na cena, e **crescem com o tamanho da janela**.

## 1. Luz forte sem corte: `mesh.hdr` e `setTone`

**Para que serve.** A tela mostra de 0 a 1. Sem isto, o que passa é cortado canal por canal, e o laranja de
uma explosão vira amarelo chapado. Com isto, a cor se mantém e clareia aos poucos.

```cpp
desc.mesh.hdr = true;                         // no main, antes de abrir a janela
forgemesh::setTone({ .exposure = 1.2f });     // opcional, vale até a próxima chamada
```

| número | padrão | o que muda |
|---|---|---|
| `exposure` | 1 | multiplica toda a luz, como a abertura de uma câmera |
| `knee` | 0,8 | onde a compressão começa. Menor suaviza mais cedo, e escurece os tons claros. Em 1, corta como antes |

**Quanto custa.** 0,2 ms, e uma imagem de 4 bytes por ponto (3,5 MB). Se um degradê largo, como um céu, aparecer em
faixas, o `mesh.hdrPreciso` usa 8 bytes por ponto: custa mais 0,3 ms, somando o halo.

**Quando não usar.** Se nenhuma luz da cena passa de 1, a imagem sai igual e o custo fica.

**Cuidado.** O texto e as pontes 2D não passam pela curva. O `setTone` ainda é EXPERIMENTAL: nenhum jogo
precisou mudar o padrão.

## 2. Halo: `mesh.halo` e `setHalo`

**Para que serve.** O que é mais claro que a tela ganha um brilho em volta, da mesma cor. Diz "isto é luz",
e não só "isto é claro".

```cpp
desc.mesh.halo = true;                        // liga o hdr junto
forgemesh::setHalo({ .threshold = 1.5f });    // opcional
fogo.color[0] = 3.5f;                         // um billboard só tem halo se a cor passar do limite
```

| número | padrão | o que muda |
|---|---|---|
| `threshold` | 1 | onde o halo começa. Suba se o chão claro ao lado do fogo também brilhar: a arena usa 1,5 |
| `strength` | 1 | a força. Zero desliga, e a placa não faz nada |
| `size` | 0,8 | de 0, colado em quem brilha, a 1, espalhado |

**Quanto custa.** 0,2 ms, e mais um terço da imagem do `hdr`.

**Quando não usar.** Em tudo. O halo chama o olho: na arena ele é só do fogo e das explosões, para o
perigo se destacar.

**Cuidado.** Um material muito claro (o piscar de quem é atingido) também passa do limite. Se não for para
brilhar, baixe a cor dele.

## 3. Céu e chão: `setAmbient` com duas cores

**Para que serve.** Na sombra só chega a luz ambiente. Com uma cor só, todas as faces de um cubo ficam
iguais, e ele parece uma mancha. Com duas, o topo, o lado e o fundo se distinguem.

```cpp
forgemesh::setAmbient({ .color = { 0.15f, 0.19f, 0.30f } },   // o céu
                      { .color = { 0.18f, 0.14f, 0.10f } });  // o que o chão devolve
```

Uma face para cima recebe a do céu, uma para baixo a do chão, e uma de pé, metade de cada. Não há o que
ligar na desc.

**Quanto custa.** Pouco demais para separar na medida.

**Quando não usar.** Se a cor única já serve, use o `setAmbient` de uma cor: a imagem é a mesma.

**Cuidado.** O chão visto de cima só recebe a cor do céu. Trocar uma cor só por céu e chão com a mesma
média muda a claridade dele.

## 4. O tempo da placa: `forgetempo::relogio()`

**Para que serve.** Saber quanto trabalho a placa de vídeo tem. Com a tela a 60 quadros por segundo, um
efeito que dobra esse trabalho não aparece em lugar nenhum, até o dia em que não cabe.

```cpp
const forgetempo::Resumo r = forgetempo::relogio().tirar();   // desde a última vez
// r.desenho.quadro, r.desenho.tela e r.desenho.halo: a média, em ms; r.piorDesenho: o maior
```

Anda sozinho em quem usa a ponte 3D. Chame `tirar` no começo e no fim do trecho que quer medir.

**Cuidado.** A placa folgada baixa o próprio ritmo, e o número sobe sem o trabalho ter mudado. Compare a
mesma cena, na mesma máquina.
