# Por onde começar: o casco

Janela, desenho, animação e som, com o The-Forge, para jogos feitos com a `cengine`. **Comece pelo `AGENTS.md` da `cengine`**
(a pasta ao lado, ou `deps/cengine/` num jogo): lá estão as regras que valem nos dois. Aqui, só o que é deste lado.

Não leia o código para usar. A ficha explica, e `docs/api/` tem as assinaturas.

| preciso de | peça | ler |
|---|---|---|
| um jogo novo que já compila | `node tools/novo-jogo.js <pasta> "<Titulo>"` | `modelo/` |
| abrir a janela e ligar o resto | `TheForgeWindowDesc` | API `janela-e-2d` |
| texto | `forgeui::drawText` | API `janela-e-2d` |
| sprite, barra, linha | `forgesprite`, `forgeline` | API `janela-e-2d` |
| teclado e mouse de verdade | `forgeui::keyboard()`, `forgeui::mouse()` | API `input`, da cengine |
| malha, material, câmera, transparência | `forgemesh` | API `3d` |
| luz, halo, céu e chão | `forgemesh` | [luz e cor](docs/luz-e-cor.md) |
| sombra | `forgemesh::setShadow` | [sombra](docs/sombra.md) |
| carregar e soltar por fase | `PacoteDeRecursos` | API `3d` |
| explosão, faísca, rastro | `Particulas` | API `3d` |
| desenhar um `.scene` | `lerCena`, `CenaDeArquivo` | API `3d` |
| boneco animado, misturar clipes, golpear andando | `forgeanim`, `PassoDoCorpo` | API `animacao` |
| pés na ladeira | `plantFeet` | [pés no chão](https://github.com/cengine-dev/cengine/blob/main/docs/pes-no-chao.md) |
| som e música | `forgeaudio::AudioPlayer` | API `audio` |
| o jogo engasga, a placa trava, algo sai branco | o log | [quando algo dá errado](docs/quando-algo-da-errado.md) |

## O que mais engana

- **Tudo nasce desligado.** Sem `depth.enabled`, `mesh.enabled` ou `lines.enabled` na desc, as funções não fazem nada, e calam.
- **O que não cabe some,** ou sai branco: `maxMeshes`, `maxMaterials`, `maxInstances`. Só o log diz.
- **No `.vcxproj`:** `<TheForgeCommon3D>`, `<TheForgeCommonSkeleton>` e `<TheForgeCommonAudio>` ligam as partes, antes do Import.
- **No `render`:** câmera, luz e sombra antes do primeiro `draw`; o texto por último.
- **O texto:** sem acento, que nunca foi conferido na tela; até umas 110 chamadas por quadro, e a fonte não tem letras da mesma largura.
- **`onEnter` roda a cada quadro** num `IGameManager` próprio: carregue só na primeira vez.
- **O `IMemory.h` do The-Forge é sempre o último include.**
- **O jogo inteiro é para placa fraca:** a referência é uma Radeon integrada, em 1280x720.

## De onde vêm os modelos

O jogo lê `.bin` (malha), `.ozz` (esqueleto e clipe) e `.tex` (textura), de `assets/`. O `modelo/` traz cubo, esfera e cápsula. Para
outros, as ferramentas moram no `diorama`, e precisam do Blender 5.2:

- `diorama/tools/blender_para_assets.py`: um `.blend` vira malha, esqueleto, clipes e texturas.
- `diorama/tools/blender_para_cena.py`: um `.blend` vira um lugar inteiro, com colisão e luzes.
- `diorama/tools/boneco_de_caixas.py`: um boneco com esqueleto, por script. A `arena/tools/gerar_modelos.py` mostra como vesti-lo.

O topo de cada arquivo diz como rodar. Um por vez: eles dividem pastas.

## Mexer no casco

- **Testes** do que não depende do The-Forge: `cmake -S test -B out/test && cmake --build out/test && ctest --test-dir out/test`.
  O resto se confere compilando o `diorama` e a `arena`.
- **O The-Forge é só leitura.**
- **Porta nova nasce desligada,** para não mudar quem já usa. Antes de publicar, rode `test/projeto-antigo.ps1`.
- **Mudou um cabeçalho público:** `node ../cengine/tools/api.js .`
- **Mudou o que um jogo precisa ligar:** mude o `modelo/` junto, gere um jogo com ele e compile.
- **Versão:** `TheForgeCommon.props` e `README.md` sobem juntos. Publicar só com o sim do dono.
