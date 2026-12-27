# 14 - Esqueleto e animacao, com skinning na GPU

- **Status:** **done** — item 4 na 0.24.0, itens 1 a 3 na 0.25.0 (2026-12-27), validados pelo degrau 09 do `diorama`
- **Categoria:** Plataforma (a ultima do pipeline, e a mais cara)
- **Registrada em:** 2026-09-03
- **Depende de:** task 11 (obrigatoriamente)

## A licao que reordenou esta task

O plano do Vigil tinha "animacao esqueletica" como degrau C, cedo. Ao fechar, o
degrau 24 registrou o erro:

> **Animacao sem skinning na GPU nao faz sentido** -- o que mostra que o degrau
> C estava mal colocado no plano desde que foi escrito.

Deformar a malha na CPU a cada quadro, para uma malha que ja esta na GPU, e
pagar duas vezes pelo mesmo trabalho e perder as duas. Por isso esta task e a
**ultima**, e depende da 11 de forma dura, nao de conveniencia.

## O problema

| o `AssetPipelineCmd` produz | o jogo consome |
|---|---|
| `skeleton.ozz` + `<nome>.ozz` (`-pa`) | **nao** |

O `-pa` do `AssetPipelineCmd` ja gera o esqueleto e os clipes em formato `ozz`.
O The-Forge ja tem o sistema inteiro montado em
`Common_3/Resources/AnimationSystem/Animation/`: `Rig`, `Clip`,
`ClipController`, `AnimatedObject`, `SkeletonBatcher`.

Nada disso precisa ser escrito. Precisa ser **ligado**.

## Escopo

1. **Carga:** `forgemesh` aceita `skeleton.ozz` e clipes ao lado do `.bin`.
2. **Amostragem:** `ClipController` avanca no `dt` da cengine, `AnimatedObject`
   produz as matrizes de junta.
3. **Skinning na GPU:** as matrizes vao num buffer estruturado; o
   `mesh.vert.fsl` ganha os indices e pesos de junta e deforma no vertex shader.
   Referencia direta: `28_Skinning/Shaders/FSL/skinning.vert.fsl`.
4. **O esqueleto visivel:** `SkeletonBatcher` desenhando as juntas por cima da
   malha -- e ferramenta de conferencia, nao enfeite. E o unico jeito de ver que
   a hierarquia entrou certa antes de a deformacao entrar.

   > **ENTREGUE na 0.24.0** (`ForgeSkeleton.h` + `ForgeSkeletonDesc.h`),
   > validado pelo degrau 08 do `diorama`. O que se aprendeu fazendo esta
   > abaixo, em "O que o item 4 descobriu".

## O que o item 4 descobriu

Tres coisas, e nenhuma delas estava no plano:

**1. Quase nada precisava ser escrito, e o que faltava nao era codigo de
desenho.** A geometria de junta e de osso vive em
`ModifiedSonyMath/common.hpp` (`generateQuad`, `generateIndexedBonePoints`) e
os shaders sao compilados pelo projeto `OS` do The-Forge, entao chegam de graca
no `CompiledShaders` de qualquer consumidor deste casco. O modulo inteiro e
cola: ciclo de vida, a ordem entre `Rig` e `SkeletonBatcher`, e a traducao de
camera.

**2. `ComputeBindPose` nao precisa de `Animation` nenhuma** — ela roda o
`LocalToModelJob` com `joint_rest_poses()`. Isso **partiu a task em duas** de
um jeito limpo: a hierarquia se confere sem tocar em clipe, e o degrau 08 do
lab existiu por causa disso.

Cuidado: `AnimatedObject::Initialize(rig, NULL)` e seguro (so guarda o
ponteiro), mas `Update` desreferencia `mAnimation` **sem checar**
(`AnimatedObject.cpp:163`). Este modulo nunca chama `Update`.

**3. A CONVENCAO DE PROFUNDIDADE do The-Forge nao e a deste casco, e so se
descobre lendo o `.cpp`.** O pipeline do `SkeletonBatcher` fixa
`mDepthFunc = CMP_GEQUAL` (`SkeletonBatcher.cpp:205`) — Z invertido, a
convencao dos samples. O default daqui e Z padrao (clear 1.0, `CMP_LEQUAL`), e
a tabela do `TheForgeDepthDesc` ja dizia que combinar errado da "tudo
desenhando" ou "nada desenhando".

Nao houve conflito porque o esqueleto **quer** desenhar sem profundidade de
qualquer jeito (ele mora dentro da malha). Mas a coincidencia e sorte, e fica
registrada: **um modulo de terceiro pode trazer uma convencao de Z junto, e ela
nao aparece em assinatura nenhuma.**

## O que os itens 1 a 3 decidiram (0.25.0)

- **O `forgemesh` nao carrega clipe**, ao contrario do que o item 1 dizia. Ele
  recebe matrizes; quem carrega e amostra e o `ForgeAnimation.h`. Uma pose vinda
  de outro lugar usa o mesmo `drawSkinned`.
- **Um buffer de juntas por quadro, e nao por objeto.** Cada objeto guarda o
  indice da primeira junta dele.
- **Os pesos da transicao sao nossos.** O `CROSS_DISSOLVE` do The-Forge percorre
  os clipes na ordem do registro, e passaria por um terceiro no caminho.
- **A pergunta sobre o `cengine::anim`, respondida: e diferente.** O tempo aqui e
  do `ClipController`, que o amostrador do ozz exige. Extrair daria uma segunda
  copia do mesmo relogio.

## O que a cengine PODE ganhar aqui, e o que nao pode

**Nao pode:** amostragem de clipe esqueletico, blending, o formato `ozz`. Isso e
mecanismo do The-Forge, e reimplementar seria o oposto do que este projeto e.

**Pode, e ja existe:** o `cengine::anim` de hoje e clipe de QUADROS (2D). Um
`ClipController` -- tempo normalizado, `loop`, `finished` -- ja e da engine
(`ClipDesc::loop` e `Animator::finished`, 0.12.0). Se o controle de tempo do
clipe esqueletico for a mesma coisa, e **extracao**; se for diferente, a
diferenca e o achado. A pergunta fica registrada, sem resposta antecipada.

## Criterios de Aceite

1. Um modelo do Blender com esqueleto e uma acao toca a animacao, com a malha
   deformando -- e a deformacao acontece **no vertex shader**.
2. ~~As juntas desenhadas pelo `SkeletonBatcher` batem com a hierarquia do
   Blender (numero de ossos, pai de cada um, pose de repouso).~~ **CUMPRIDO**
   (degrau 08 do `diorama`) — com um achado: uma armadura de **3 ossos** vira
   **4 juntas** no `.ozz`, porque o glTF poe o no do OBJETO armadura na
   hierarquia. E o `.ozz` guarda a CABECA de cada osso, nunca a cauda, entao
   sobram **2 segmentos** desenhaveis. Nada disso e defeito; e o formato — e so
   apareceu porque alguem contou.
3. Um quadro escolhido da animacao, parado, bate com o mesmo quadro no Blender.
4. Dois objetos com o mesmo esqueleto e clipes diferentes rodam ao mesmo tempo.
