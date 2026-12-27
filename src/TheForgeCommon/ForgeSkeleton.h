#pragma once

// ForgeSkeleton — **a hierarquia visivel** (task 14, item 4 do escopo).
//
//   forgeui        texto
//   forgesprite    quads texturizados
//   forgeline      linhas e triangulos 2D
//   forgemesh      malha 3D vinda de um `.bin` do AssetPipelineCmd
//   forgeskeleton  as JUNTAS e os OSSOS de um `skeleton.ozz`          <- este
//
// ## O que ele e, e o que ele NAO e
//
// **E ferramenta de conferencia, nao enfeite.** A task 14 escreve isso com
// todas as letras, e a razao e de metodo: skinning e deformacao da malha, e uma
// malha deformada errada continua sendo uma malha. Sem ver a hierarquia, "a
// pose esta errada" e indistinguivel de "o esqueleto entrou errado" — e as duas
// se corrigem em lugares diferentes.
//
// Por isso ele vem ANTES da deformacao, e por isso ele nao precisa de `Animation`
// nenhuma: o `AnimatedObject::ComputeBindPose` posa o rig com o
// `joint_rest_poses()` do proprio esqueleto. **A pose de repouso e um fato do
// `skeleton.ozz`**, e conferi-la nao depende de existir um clipe.
//
// ## Ele desenha SEM PROFUNDIDADE, e isso e a decisao central deste arquivo
//
// O `forgemesh` diz, no cabecalho dele, *"ele desenha ANTES do overlay, e nunca
// depois"* — ele e quem usa o passe com depth. Este faz o oposto: chama
// `forgeframe::enterOverlay()` e desenha por cima de tudo, sem teste de
// profundidade. **Tres razoes independentes, e cada uma sozinha ja bastava:**
//
// 1. **O esqueleto mora DENTRO da malha.** Com teste de profundidade, um rig de
//    cilindro nao aparece nenhum pixel — ele esta inteiro atras da superficie.
//    O Blender resolve o mesmo problema com o "In Front" da armadura, ligado por
//    padrao ao editar pose. Uma ferramenta de conferencia que so funciona quando
//    nao ha nada na frente nao e uma ferramenta.
//
// 2. **O `SkeletonBatcher` do The-Forge e Z INVERTIDO, e este casco nao e.** O
//    pipeline dele fixa `mDepthFunc = CMP_GEQUAL` (`SkeletonBatcher.cpp:205`),
//    que e a convencao dos samples (clear 0.0). O default deste casco e a
//    convencao padrao (clear 1.0, `CMP_LEQUAL`) — a tabela esta no
//    `TheForgeDepthDesc`, e ela avisa que combinar errado da "tudo desenhando"
//    ou "nada desenhando". Aqui daria **nada**. Nao ha desc que mude o
//    `mDepthFunc` dele, e o The-Forge e terceiro: nao se corrige, contorna-se.
//
// 3. E, no fim, e o que a cena quer: overlay vem por cima, e o esqueleto e
//    overlay.
//
// **Consequencia registrada:** o esqueleto e desenhado por cima do HUD se a cena
// chamar `desenhar()` depois do texto. A ordem certa e malha -> esqueleto ->
// HUD, e ela e a mesma ordem que o `forgemesh` ja pedia.
//
// ## O que este modulo NAO escreveu, e por que isso importa
//
// Nada de geometria. `generateQuad` e `generateIndexedBonePoints` vivem em
// `ModifiedSonyMath/common.hpp`, dentro do `Common_3` — sao do The-Forge, e
// entram por `MathTypes.h`. Os shaders (`joint.vert/frag`, `bone.vert/frag`)
// tambem: eles sao compilados pelo projeto `OS` do The-Forge
// (`OS.vcxproj:181-185`, via `AnimationShaders.list`) e o `PreLinkEvent` que
// todo consumidor deste casco ja tem copia os binarios para o `CompiledShaders`
// do jogo. **Nao ha um FSL novo neste modulo**, e por isso ele nao acrescenta
// uma entrada no `Shaders.list` de ninguem.
//
// O que ele adiciona ao consumidor sao DUAS bibliotecas de link:
// `ozz_base.lib` e `ozz_animation.lib`, que a solution do The-Forge ja produz
// ao lado de `OS.lib` e `Renderer.lib`. Esta e a "vazadura" desta task, e ela
// esta declarada no `TheForgeCommon.props` (task 23) em vez de ficar por conta
// de cada `.vcxproj` descobrir sozinho.
//
// ## Por que isto e SO um cabecalho
//
// Mesma razao do `ForgeFrame.h` e do `ForgeMesh.h`, e ela e regra do repo: o
// casco nao e biblioteca com alvo de build, cada jogo enumera os `.cpp` dele no
// proprio `.vcxproj`, e um `.cpp` novo aqui nao e aditivo.

#include <cstdint>

// The-Forge (o include path do projeto aponta para a raiz do The-Forge).
//
// O `SkeletonBatcher.h` arrasta `Rig.h` e `AnimatedObject.h`, e por eles o
// ozz-animation inteiro. E o motivo de a desc morar em `ForgeSkeletonDesc.h`.
#include "Common_3/Resources/AnimationSystem/Animation/SkeletonBatcher.h"
#include "Common_3/Utilities/Interfaces/ILog.h"
#include "Common_3/Utilities/Math/MathTypes.h"

#include "ForgeFrame.h"
#include "ForgeSkeletonDesc.h"

namespace forgeskeleton {

/// A razao entre a largura do osso e o comprimento dele, como no 21_Animations
/// (`gBoneWidthRatio = 0.2f`). Ela so afeta a piramide do osso; o tamanho da
/// junta vem do `SkeletonBatcherDesc::raioDaJunta`.
inline constexpr float kLarguraDoOsso = 0.2f;

namespace detalhe {

inline Renderer*           gRenderer = NULL;
inline SkeletonBatcherDesc gDesc = {};

/// Ligado na desc E com renderer. Vira false se o pipeline nao subir.
inline bool gEnabled = false;

// O alvo, guardado no `load()`. O `loadSkeleton` precisa dele e roda DEPOIS,
// na carga da cena — ver o comentario de la sobre a ordem.
inline TinyImageFormat gColorFormat = TinyImageFormat_UNDEFINED;
inline SampleCount     gSampleCount = SAMPLE_COUNT_1;
inline uint32_t        gSampleQuality = 0;

// **Um esqueleto por processo, e esta escrito no `loadSkeleton`.** Nao e
// limitacao do `SkeletonBatcher` (ele aceita varios objetos animados), e sim
// deste modulo: o `SkeletonRenderDesc` tem UM buffer de ossos, e o
// `SkeletonBatcher::Draw` divide o lote por `mAnimatedObjects[0]->mRig->mNumJoints`
// (`SkeletonBatcher.cpp:537`) — ou seja, o proprio The-Forge ja assume que todos
// os objetos de um batcher compartilham a FORMA do rig. Dois esqueletos
// diferentes sao dois batchers, e isso e a task do dia em que houver dois.
inline Rig             gRig;
inline AnimatedObject  gObjeto;
inline SkeletonBatcher gBatcher;

inline Buffer* gVbDeJuntas = NULL;
inline Buffer* gVbDeOssos = NULL;
inline int     gPontosDeJunta = 0;
inline int     gPontosDeOsso = 0;

inline bool gCarregado = false; // o rig esta na memoria
inline bool gPronto = false;    // o batcher tem pipeline
inline bool gVisivel = true;
inline bool gPosado = false; // o `setPose` manda; senao, a pose de repouso

inline Cmd*     gCmd = NULL;
inline uint32_t gFrameIndex = 0;

inline mat4 gViewProj = mat4::identity();
inline mat4 gVista = mat4::identity();
inline mat4 gRaiz = mat4::identity();
inline vec3 gLuzPosicao = vec3(0.0f, 10.0f, 0.0f);
inline vec3 gLuzCor = vec3(1.0f, 1.0f, 1.0f);

} // namespace detalhe

// --- ciclo de vida (chamado pelo casco) ---

inline void init(Renderer* renderer, const SkeletonBatcherDesc& desc)
{
    detalhe::gRenderer = renderer;
    detalhe::gDesc = desc;
    detalhe::gEnabled = desc.enabled && renderer != NULL;
}

/// Guarda o formato do alvo. **Nao cria pipeline nenhum** — quem cria e o
/// `loadSkeleton`, e a razao e a ordem: o `SkeletonRenderDesc` exige o buffer de
/// ossos, que so pode ser gerado depois de o rig dizer quantas juntas tem e
/// quem e pai de quem. E o rig chega na carga da CENA, que roda depois disto.
///
/// `depthFormat` NAO entra: ver o cabecalho. Este modulo desenha em overlay.
inline void load(const ReloadDesc* reloadDesc, const TinyImageFormat colorFormat, const SampleCount sampleCount,
                 const uint32_t sampleQuality)
{
    if (!detalhe::gEnabled)
    {
        return;
    }

    detalhe::gColorFormat = colorFormat;
    detalhe::gSampleCount = sampleCount;
    detalhe::gSampleQuality = sampleQuality;

    // Recarga com o batcher ja de pe (troca de formato/shader): repassa.
    if (detalhe::gPronto)
    {
        SkeletonBatcherLoadDesc carga = {};
        carga.mLoadType = reloadDesc->mType;
        carga.mColorFormat = colorFormat;
        carga.mDepthFormat = TinyImageFormat_UNDEFINED;
        carga.mSampleCount = sampleCount;
        carga.mSampleQuality = sampleQuality;
        detalhe::gBatcher.Load(&carga);
    }
}

inline void unload(const ReloadDesc* reloadDesc)
{
    if (!detalhe::gPronto)
    {
        return;
    }
    detalhe::gBatcher.Unload(reloadDesc->mType);
}

inline void exit()
{
    if (!detalhe::gCarregado)
    {
        detalhe::gEnabled = false;
        detalhe::gRenderer = NULL;
        return;
    }

    if (detalhe::gPronto)
    {
        detalhe::gBatcher.RemoveAllAnimatedObjects();
        detalhe::gBatcher.Exit();
        detalhe::gPronto = false;
    }

    // **Nesta ordem**: o objeto animado aponta para o rig, e o `Exit` dele so
    // libera a propria alocacao — mas ler `mRig` depois de o esqueleto morrer
    // seria a mesma familia de defeito que a revisao arquitetural achou nos
    // subsistemas do casco ("morrem antes dos destrutores").
    detalhe::gObjeto.Exit();
    detalhe::gRig.Exit();

    if (detalhe::gVbDeJuntas)
    {
        removeResource(detalhe::gVbDeJuntas);
        detalhe::gVbDeJuntas = NULL;
    }
    if (detalhe::gVbDeOssos)
    {
        removeResource(detalhe::gVbDeOssos);
        detalhe::gVbDeOssos = NULL;
    }

    detalhe::gCarregado = false;
    detalhe::gEnabled = false;
    detalhe::gRenderer = NULL;
}

inline void begin(Cmd* cmd, const uint32_t frameIndex)
{
    if (!detalhe::gEnabled)
    {
        return;
    }
    detalhe::gCmd = cmd;
    detalhe::gFrameIndex = frameIndex;
}

inline void end() { detalhe::gCmd = NULL; }

// --- carga do esqueleto (chamada pela CENA, fora do quadro) ---

/// Carrega um `skeleton.ozz` do `AssetPipelineCmd -pa`, relativo ao
/// `RD_ANIMATIONS` do PathStatement do jogo, e o poe na **pose de repouso**.
///
/// ## O que acontece aqui, em ordem
///
/// 1. `Rig::Initialize` le o arquivo e monta a hierarquia (nomes, pais, poses
///    de repouso em espaco LOCAL);
/// 2. `AnimatedObject::Initialize(rig, NULL)` aloca as matrizes por junta.
///    **O `NULL` e deliberado e seguro aqui**: `Initialize` so guarda o
///    ponteiro. Quem o desreferencia sem checar e o `Update` (`mAnimation->Sample`,
///    `AnimatedObject.cpp:163`) — e este modulo nunca chama `Update`. Quem
///    chamar precisa de uma `Animation`, e isso e a outra metade da task 14.
/// 3. `ComputeBindPose` roda o `LocalToModelJob` com `joint_rest_poses()` e
///    produz as matrizes de MUNDO;
/// 4. a geometria das juntas e dos ossos e gerada (pelo The-Forge) e sobe;
/// 5. o `SkeletonBatcher` e inicializado e carregado.
///
/// ## Por que as JUNTAS tem tamanho fixo
///
/// O The-Forge tem `AnimatedObject::ComputeJointScales`, que da a cada junta um
/// tamanho proporcional ao osso que a liga ao pai. Este modulo **nao a chama**,
/// e a razao foi medida: o `.ozz` exportado de uma armadura do Blender tem o
/// **no do OBJETO armadura** como raiz, na mesma posicao do primeiro osso. O
/// osso entre os dois tem comprimento ZERO, e `ComputeJointScales` traduz isso
/// em `vec3(0)` — duas juntas invisiveis, logo a raiz e o primeiro osso, que sao
/// justamente as que a conferencia de hierarquia mais precisa ver.
///
/// Tamanho proporcional e bonito; **tamanho que some e mentira**.
[[nodiscard]] inline Handle loadSkeleton(const char* arquivoOzz)
{
    if (!detalhe::gEnabled)
    {
        return kSemEsqueleto;
    }
    if (detalhe::gCarregado)
    {
        LOGF(eERROR, "[forgeskeleton] ja ha um esqueleto carregado - este modulo suporta UM (ver ForgeSkeleton.h)");
        return kSemEsqueleto;
    }
    if (arquivoOzz == NULL || arquivoOzz[0] == '\0')
    {
        LOGF(eERROR, "[forgeskeleton] loadSkeleton com caminho vazio");
        return kSemEsqueleto;
    }

    detalhe::gRig.Initialize(RD_ANIMATIONS, arquivoOzz);
    if (detalhe::gRig.mNumJoints == 0)
    {
        // O `Rig::Initialize` ja loga o erro dele, mas ele devolve `void`:
        // quem nao conferir `mNumJoints` segue com um rig vazio e ve uma tela
        // sem esqueleto, sem saber que o arquivo nao abriu.
        LOGF(eERROR, "[forgeskeleton] '%s' nao carregou (RD_ANIMATIONS do PathStatement aponta para a pasta certa?)",
             arquivoOzz);
        return kSemEsqueleto;
    }
    detalhe::gCarregado = true;

    detalhe::gObjeto.Initialize(&detalhe::gRig, NULL);
    detalhe::gObjeto.ComputeBindPose(detalhe::gRaiz);

    // --- a geometria, e nenhuma linha dela e nossa ---
    detalhe::gPontosDeJunta = 0;
    generateQuad(NULL, &detalhe::gPontosDeJunta, detalhe::gDesc.raioDaJunta);
    float* juntas = (float*)tf_malloc(sizeof(float) * detalhe::gPontosDeJunta);
    generateQuad(juntas, &detalhe::gPontosDeJunta, detalhe::gDesc.raioDaJunta);

    detalhe::gPontosDeOsso = 0;
    generateIndexedBonePoints(NULL, &detalhe::gPontosDeOsso, kLarguraDoOsso, detalhe::gRig.mNumJoints,
                              &detalhe::gRig.mSkeleton.joint_parents()[0]);
    float* ossos = (float*)tf_malloc(sizeof(float) * detalhe::gPontosDeOsso);
    generateIndexedBonePoints(ossos, &detalhe::gPontosDeOsso, kLarguraDoOsso, detalhe::gRig.mNumJoints,
                              &detalhe::gRig.mSkeleton.joint_parents()[0]);

    BufferLoadDesc vbJuntas = {};
    vbJuntas.mDesc.mDescriptors = DESCRIPTOR_TYPE_VERTEX_BUFFER;
    vbJuntas.mDesc.mMemoryUsage = RESOURCE_MEMORY_USAGE_GPU_ONLY;
    vbJuntas.mDesc.mSize = (uint64_t)detalhe::gPontosDeJunta * sizeof(float);
    vbJuntas.mDesc.pName = "ForgeSkeleton VB juntas";
    vbJuntas.pData = juntas;
    vbJuntas.ppBuffer = &detalhe::gVbDeJuntas;
    addResource(&vbJuntas, NULL);

    BufferLoadDesc vbOssos = {};
    vbOssos.mDesc.mDescriptors = DESCRIPTOR_TYPE_VERTEX_BUFFER;
    vbOssos.mDesc.mMemoryUsage = RESOURCE_MEMORY_USAGE_GPU_ONLY;
    vbOssos.mDesc.mSize = (uint64_t)detalhe::gPontosDeOsso * sizeof(float);
    vbOssos.mDesc.pName = "ForgeSkeleton VB ossos";
    vbOssos.pData = ossos;
    vbOssos.ppBuffer = &detalhe::gVbDeOssos;
    addResource(&vbOssos, NULL);

    // O `pData` do BufferLoadDesc e copiado pelo loader durante o upload, entao
    // esperar aqui e o que autoriza soltar os dois blocos logo abaixo.
    waitForAllResourceLoads();
    tf_free(juntas);
    tf_free(ossos);

    SkeletonRenderDesc render = {};
    render.mRenderer = detalhe::gRenderer;
    render.mFrameCount = detalhe::gDesc.frameCount;
    render.mMaxSkeletonBatches = 1; // 804 instancias por lote; temos dezenas
    render.mMaxAnimatedObjects = 1;
    render.mJointVertexBuffer = detalhe::gVbDeJuntas;
    render.mNumJointPoints = (uint32_t)detalhe::gPontosDeJunta;
    render.mJointVertexStride = sizeof(float) * 6; // posicao + normal
    render.mBoneVertexBuffer = detalhe::gVbDeOssos;
    render.mNumBonePoints = (uint32_t)detalhe::gPontosDeOsso;
    render.mBoneVertexStride = sizeof(float) * 8; // posicao + normal + 4 indices de 16 bits
    render.mDrawBones = detalhe::gDesc.desenharOssos;
    render.mJointMeshType = QuadSphere;
    detalhe::gBatcher.Initialize(render);
    detalhe::gBatcher.AddAnimatedObject(&detalhe::gObjeto);

    SkeletonBatcherLoadDesc carga = {};
    carga.mLoadType = RELOAD_TYPE_ALL;
    carga.mColorFormat = detalhe::gColorFormat;
    // **UNDEFINED, e nao o formato do depth buffer.** Ver o cabecalho: o
    // pipeline deste batcher e Z INVERTIDO e este casco nao e, e o esqueleto
    // precisa aparecer por cima da malha em que ele mora dentro.
    carga.mDepthFormat = TinyImageFormat_UNDEFINED;
    carga.mSampleCount = detalhe::gSampleCount;
    carga.mSampleQuality = detalhe::gSampleQuality;
    detalhe::gBatcher.Load(&carga);

    // **A conferencia que transforma um risco em um diagnostico.** Pedir
    // `mDepthFormat = UNDEFINED` a um pipeline que declara `pDepthState` com
    // `mDepthTest = true` e territorio que o proprio The-Forge nao exercita: as
    // combinacoes dele sempre param o teste junto com o formato
    // (`FontSystem.cpp:407`). Se o D3D12 recusar o PSO, `mJointPipeline` fica
    // NULL e o `cmdBindPipeline` seguinte corromperia o command buffer.
    const bool faltaOsso = detalhe::gDesc.desenharOssos && detalhe::gBatcher.mBonePipeline == NULL;
    if (detalhe::gBatcher.mJointPipeline == NULL || faltaOsso)
    {
        LOGF(eERROR,
             "[forgeskeleton] o pipeline %s nao subiu (depth UNDEFINED com teste ligado?) - modulo desligado",
             detalhe::gBatcher.mJointPipeline == NULL ? "das juntas" : "dos ossos");
        detalhe::gEnabled = false;
        return kSemEsqueleto;
    }
    detalhe::gPronto = true;

    LOGF(eINFO, "[forgeskeleton] '%s': %u juntas, raiz '%s' (indice %u)", arquivoOzz, detalhe::gRig.mNumJoints,
         detalhe::gRig.mSkeleton.joint_names()[detalhe::gRig.mRootIndex], detalhe::gRig.mRootIndex);
    return 0u;
}

// --- a hierarquia, para quem for CONFERIR ---
//
// Estas quatro leituras sao o criterio do degrau 08 do `diorama` em forma de
// numero. A imagem mostra que ha um esqueleto; elas mostram que e ESTE.

/// Quantas juntas o `.ozz` tem. Zero quando nao ha esqueleto.
///
/// **Cuidado ao comparar com o Blender:** o exportador de glTF poe o no do
/// OBJETO armadura na hierarquia, entao uma armadura de N ossos costuma virar
/// N+1 juntas. Nao e defeito, e o formato — mas e exatamente o tipo de coisa
/// que so aparece quando alguem conta.
[[nodiscard]] inline uint32_t jointCount()
{
    return detalhe::gCarregado ? detalhe::gRig.mNumJoints : 0u;
}

/// O nome da junta, como o `.ozz` o guarda. NULL fora de faixa.
[[nodiscard]] inline const char* jointName(const uint32_t junta)
{
    if (!detalhe::gCarregado || junta >= detalhe::gRig.mNumJoints)
    {
        return NULL;
    }
    return detalhe::gRig.mSkeleton.joint_names()[junta];
}

/// O indice do PAI, ou `-1` na raiz. `-1` tambem fora de faixa.
[[nodiscard]] inline int32_t jointParent(const uint32_t junta)
{
    if (!detalhe::gCarregado || junta >= detalhe::gRig.mNumJoints)
    {
        return -1;
    }
    return (int32_t)detalhe::gRig.mSkeleton.joint_parents()[junta];
}

/// A posicao da junta em espaco de MUNDO, na pose atual (a de repouso, ate a
/// animacao entrar). Origem fora de faixa.
[[nodiscard]] inline vec3 jointPosition(const uint32_t junta)
{
    if (!detalhe::gCarregado || junta >= detalhe::gRig.mNumJoints)
    {
        return vec3(0.0f, 0.0f, 0.0f);
    }
    return detalhe::gObjeto.mJointWorldMats[junta].getCol3().getXYZ();
}

// --- estado do quadro ---

/// A transformacao da RAIZ do rig: onde o esqueleto inteiro fica no mundo.
///
/// Ela precisa ser **a mesma matriz de modelo** que o `forgemesh::draw` recebe
/// para a malha do mesmo objeto; se as duas divergirem, o esqueleto fica ao lado
/// do corpo — que e uma imagem plausivel e errada.
inline void setRootTransform(const mat4& raiz)
{
    detalhe::gRaiz = raiz;
    if (detalhe::gCarregado)
    {
        if (detalhe::gPosado)
        {
            detalhe::gObjeto.ComputePose(raiz);
        }
        else
        {
            detalhe::gObjeto.ComputeBindPose(raiz);
        }
    }
}

/// Mostra a pose de um ator em vez da de repouso (task 14).
///
/// `juntas` sao as matrizes em espaco de MODELO (`forgeanim::jointMatrices`).
/// NULL volta para a pose de repouso. Quantidade diferente da do esqueleto e
/// recusada: seria a pose de outro rig.
inline void setPose(const mat4* juntas, const uint32_t quantas)
{
    if (!detalhe::gCarregado)
    {
        return;
    }
    detalhe::gPosado = juntas != NULL && quantas == detalhe::gRig.mNumJoints;
    if (detalhe::gPosado)
    {
        for (uint32_t i = 0; i < quantas; ++i)
        {
            detalhe::gObjeto.mJointModelMats[i] = juntas[i];
        }
    }
    setRootTransform(detalhe::gRaiz);
}

/// `viewProj` e a mesma matriz que vai ao `forgemesh::setCamera`; `vista` e a
/// matriz de VISTA sozinha.
///
/// **As duas, e nao so a primeira**, porque a junta e um BILLBOARD: o
/// `joint.vert` extrai o "direita" e o "cima" da camera das duas primeiras
/// linhas da matriz de vista para orientar o quad (`Joint.vert.fsl:58-60`). Com
/// uma vista errada as bolinhas viram elipses tortas conforme a camera gira.
inline void setCamera(const mat4& viewProj, const mat4& vista)
{
    detalhe::gViewProj = viewProj;
    detalhe::gVista = vista;
}

/// A luz do esqueleto e um PONTO, e nao a direcional da cena.
///
/// E assim no shader do The-Forge (`gUniformBlock.lightPosition`, com
/// `normalize(pos - fragmento)`), e nao vale a pena discordar: isto e
/// sombreamento de ferramenta, para dar volume as bolinhas. Quem quer paridade
/// de iluminacao com o Blender esta olhando para a malha, nao para o esqueleto.
inline void setLight(const vec3& posicao, const vec3& cor)
{
    detalhe::gLuzPosicao = posicao;
    detalhe::gLuzCor = cor;
}

inline void setVisible(const bool visivel) { detalhe::gVisivel = visivel; }

[[nodiscard]] inline bool visible() { return detalhe::gVisivel; }

/// Desenha o esqueleto. **Chame depois da malha e antes do HUD.**
///
/// Ele troca o quadro para o passe de overlay (`forgeframe::enterOverlay()`), e
/// essa troca nao volta atras: um `forgemesh::draw` depois desta chamada perde
/// a profundidade em silencio.
inline void draw()
{
    if (!detalhe::gPronto || !detalhe::gVisivel || detalhe::gCmd == NULL)
    {
        return;
    }

    forgeframe::enterOverlay();

    CameraMatrix viewProj;
    viewProj.mCamera = detalhe::gViewProj;

    detalhe::gBatcher.SetSharedUniforms(viewProj, detalhe::gVista, Vector3(detalhe::gLuzPosicao),
                                        Vector3(detalhe::gLuzCor));
    detalhe::gBatcher.PreSetInstanceUniforms(detalhe::gFrameIndex);
    detalhe::gBatcher.SetPerInstanceUniforms(detalhe::gFrameIndex);
    detalhe::gBatcher.Draw(detalhe::gCmd, detalhe::gFrameIndex);
}

} // namespace forgeskeleton
