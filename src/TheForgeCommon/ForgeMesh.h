#pragma once

// ForgeMesh — **o quarto irmao das pontes de desenho** (task 11), e o primeiro
// que desenha em TRES dimensoes.
//
//   forgeui      texto
//   forgesprite  quads texturizados
//   forgeline    linhas e triangulos 2D
//   forgemesh    malha 3D vinda de um `.bin` do AssetPipelineCmd   <- este
//
// ## A diferenca que muda tudo
//
// As tres pontes 2D recebem posicao **ja em NDC**: quem calcula onde o vertice
// cai na tela e a CPU, todo quadro, vertice a vertice. O `line.vert.fsl` diz
// isso por escrito -- *"sem SRT: este shader nao le recurso nenhum"*.
//
// Esta ponte recebe **uma matriz**. A geometria sobe uma vez para a GPU, fica
// la, e o que viaja por quadro sao 64 bytes por objeto.
//
// **O custo de nao ter isto foi medido.** O Vigil pedia
// `GEOMETRY_LOAD_FLAG_SHADOWED` para trazer a malha de volta para a CPU --
// ignorando os vertex buffers que o `loadGeometry` ja tinha enchido --,
// reprojetava tudo a cada quadro e empurrava o resultado pelo vertex buffer
// dinamico do `forgeline`. Dai vinham a projecao a mao, o descarte de face a
// mao, a iluminacao a mao e o teto de lote (`Stats::dropped`), que so existia
// por causa disso. Sao 684 linhas em `ForgeMalha.h` que esta ponte substitui.
//
// ## A LUZ e da CENA, e nao do objeto (task 13)
//
// `setLight` e `setAmbient` valem para o quadro inteiro, como o `setCamera`.
// Dois corpos na mesma cena reagem a mesma luz **sem cada um carregar o seu
// rig** -- que e exatamente o que o Vigil nao conseguia fazer, porque a
// iluminacao dele era um conjunto de numeros ajustados a mao dentro do laco de
// desenho de um corpo so.
//
// Uma direcional mais uma ambiente, e nao um sistema de luzes: quantas luzes
// uma cena tem e decisao de JOGO, e o casco nao opina sobre isso.
//
// ## Duas regras que ele NAO compartilha com os irmaos 2D
//
// **1. Nao ha lote.** Um `draw` = um `cmdDrawIndexed`. Batching existe para
// amortizar a chamada quando cada primitiva e minuscula; uma malha nao e
// minuscula, e cada uma tem matriz propria. As duas coisas resolvem problemas
// opostos.
//
// **2. Ele desenha ANTES do overlay, e nunca depois.** As pontes 2D chamam
// `forgeframe::enterOverlay()` no primeiro desenho do quadro, e a partir dali o
// quadro nao tem mais profundidade (ver `ForgeFrame.h`). Esta ponte **nao**
// chama -- ela e quem usa o passe com depth. Consequencia pratica para a cena:
// desenhe a malha primeiro, o HUD depois. Que e a ordem que toda cena deste
// ecossistema ja usa.
//
// ## Por que isto e SO um cabecalho
//
// Mesma razao do `ForgeFrame.h`, e ela agora e regra do repo: **o casco nao e
// biblioteca com alvo de build.** Cada jogo enumera os `.cpp` do casco no
// proprio `.vcxproj`, entao um `.cpp` novo aqui nao e aditivo -- e uma edicao
// obrigatoria em 8+ projetos que ja existem. Foi assim que a 0.16.0 quebrou o
// link de todo mundo. Estado em variavel `inline` (C++17): uma instancia por
// programa, zero unidade de traducao nova.

#include <cstdint>

// The-Forge (o include path do projeto aponta para a raiz do The-Forge).
#include "Common_3/Graphics/Interfaces/IGraphics.h"
#include "Common_3/Resources/ResourceLoader/Interfaces/IResourceLoader.h"
#include "Common_3/Utilities/Interfaces/ILog.h"
#include "Common_3/Utilities/Math/MathTypes.h"

#include "ForgeFrame.h"
#include "ForgeMeshDesc.h"
#include "TabelaDeRecursos.h"

// O defaults.h do FSL TEM de vir antes do .srt.h: e ele que define as macros
// (BEGIN_SRT_NO_AB, DECL_CBUFFER, SRT_SET_DESC...) que o lado C++ expande.
#include "Common_3/Graphics/FSL/defaults.h"

#include "Shaders/FSL/mesh.srt.h"

namespace forgemesh {

/// **O formato dos atributos EMPACOTADOS, e ele NAO e float3.**
///
/// O passo do vertice que o layout desta ponte PEDE: 12 bytes de posicao mais
/// tres atributos empacotados de 4. E o numero contra o qual o `.bin` e
/// conferido na carga -- ver `loadMesh`.
inline constexpr uint32_t kPassoEsperado = 3u * sizeof(float) + 3u * sizeof(uint32_t);

/// O `AssetPipelineCmd` grava a normal EMPACOTADA em 4 bytes: octaedral, dois
/// `unorm` de 16 bits (`encodeDir` + `packUnorm2x16`). Medido nos quatro `.bin`
/// do banco de provas do `diorama`, lendo o `ShadowData` do arquivo:
///
///     POSITION stride=12   NORMAL/TANGENT/TEXCOORD0 stride=4
///
/// **Pedir `R32G32B32_SFLOAT` aqui nao da erro nenhum num build Release** -- e
/// foi assim que a primeira versao desta ponte desenhou dois cubos PRETOS:
///
///   - `ResourceLoader.cpp:1767` tem um `ASSERT(dstFormatSize == srcFormatSize)`
///     que so existe em Debug;
///   - `ResourceLoader.cpp:1793` pula a copia de um atributo ausente com um
///     `continue` silencioso;
///   - o `memcpy` de `1821` copia `mVertexStrides[i]` bytes -- os 4 do arquivo
///     -- para um campo de 12, deixando 8 bytes indefinidos. A normal chega
///     invalida, `normalize()` devolve NaN e o alvo UNORM grampeia em zero.
///
/// **Este valor e o shader sao UMA decisao em dois arquivos.** O
/// `mesh.vert.fsl` declara `DATA(uint, Normal, NORMAL)` e desempacota com
/// `decodeDir(unpackUnorm2x16(...))`. Mudar um sem o outro devolve o preto.
/// Precedente do proprio The-Forge: `28_Skinning` faz exatamente isto.
///
/// Vale para NORMAL, TANGENT e TEXCOORD0 -- os tres cabem em 4 bytes, e os tres
/// foram medidos assim nos `.bin` do banco de provas. O que muda e como o shader
/// DESEMPACOTA: `decodeDir(unpackUnorm2x16(...))` para as duas direcoes,
/// `unpack2Floats` (half2) para a UV.
inline constexpr TinyImageFormat kFormatoEmpacotado = TinyImageFormat_R32_UINT;

/// A variante de um pipeline de malha.
///
/// O unico eixo que existe e o esqueleto (task 14), porque so ele muda o LAYOUT
/// de vertice. Textura nao e variante: sem mapa, o mapa e um padrao (task 12).
enum Variante : uint32_t
{
    kSimples = 0,
    kComEsqueleto,
    kVariantes,
};

/// O passo do vertice de cada variante. A animada soma 4 indices de junta de 16
/// bits e 4 pesos `float` -- os formatos em que a `-pgltf` os grava.
[[nodiscard]] inline constexpr uint32_t passoDe(const uint32_t variante)
{
    return variante == kComEsqueleto ? kPassoEsperado + 4u * sizeof(uint16_t) + 4u * sizeof(float) : kPassoEsperado;
}

/// **A UNICA definicao de layout de vertice deste modulo** (task 15a).
///
/// Ela existe porque havia DUAS, e as duas tinham de concordar: uma montava o
/// pipeline (`addPipeline`), a outra pedia o arranjo ao `ResourceLoader`
/// (`GeometryLoadDesc`). Divergirem nao daria erro — o `ResourceLoader` copia o
/// tamanho da ORIGEM e o unico guarda-corpo, o
/// `ASSERT(dstFormatSize == srcFormatSize)` de `ResourceLoader.cpp:1767`, so
/// existe em Debug.
///
/// **E a assinatura exata do defeito que produziu os cubos PRETOS** no degrau 04
/// do `diorama`: layout pedido diferente do que o arquivo tem, normal invalida,
/// `normalize()` devolvendo NaN, alvo UNORM grampeando em zero. Duas copias de
/// uma decisao que precisa ser uma so e esse defeito esperando acontecer.
///
/// A variante animada ACRESCENTA dois atributos no fim; os quatro primeiros sao
/// os mesmos, no mesmo lugar.
[[nodiscard]] inline VertexLayout layoutDe(const uint32_t variante)
{
    VertexLayout layout = {};
    layout.mBindingCount = 1;
    // O PASSO, explicito. O irmao `forgesprite` sempre o declarou; aqui ele
    // ficava zero, e zero significa "loader, deduza". Deduzir da o mesmo numero
    // hoje -- e e mais uma decisao morando implicita num modulo cujo defeito
    // assinatura e justamente layout que nao bate com o arquivo.
    layout.mBindings[0].mStride = passoDe(variante);
    layout.mAttribCount = 4;

    layout.mAttribs[0].mSemantic = SEMANTIC_POSITION;
    layout.mAttribs[0].mFormat = TinyImageFormat_R32G32B32_SFLOAT;
    layout.mAttribs[0].mBinding = 0;
    layout.mAttribs[0].mLocation = 0;
    layout.mAttribs[0].mOffset = 0;

    layout.mAttribs[1].mSemantic = SEMANTIC_NORMAL;
    layout.mAttribs[1].mFormat = kFormatoEmpacotado;
    layout.mAttribs[1].mBinding = 0;
    layout.mAttribs[1].mLocation = 1;
    layout.mAttribs[1].mOffset = 3 * sizeof(float);

    // A TANGENTE usa a MESMA codificacao octaedral da normal -- o
    // `AssetPipeline` trata as duas no mesmo ramo (`AssetPipeline.cpp:1894`).
    //
    // **Ela nao existe em todo `.bin`:** o exportador do Blender so a produz
    // para malha com material de normal map. Pedir um atributo ausente nao da
    // erro (o `continue` de `ResourceLoader.cpp:1793`), e o campo fica zerado.
    // Isso e inofensivo aqui porque a tangente so e LIDA quando ha mapa de
    // normal, e sem mapa o padrao e plano -- a tangente some da conta.
    layout.mAttribs[2].mSemantic = SEMANTIC_TANGENT;
    layout.mAttribs[2].mFormat = kFormatoEmpacotado;
    layout.mAttribs[2].mBinding = 0;
    layout.mAttribs[2].mLocation = 2;
    layout.mAttribs[2].mOffset = 3 * sizeof(float) + sizeof(uint32_t);

    // A UV sao dois `half` (4 bytes), e **nao** um par unorm: coordenada de
    // textura passa de 1 quando a textura repete. O shader desempacota com
    // `unpack2Floats`, e nao com o `unpackUnorm2x16` da normal.
    layout.mAttribs[3].mSemantic = SEMANTIC_TEXCOORD0;
    layout.mAttribs[3].mFormat = kFormatoEmpacotado;
    layout.mAttribs[3].mBinding = 0;
    layout.mAttribs[3].mLocation = 3;
    layout.mAttribs[3].mOffset = 3 * sizeof(float) + 2 * sizeof(uint32_t);

    if (variante == kComEsqueleto)
    {
        layout.mAttribCount = 6;

        layout.mAttribs[4].mSemantic = SEMANTIC_JOINTS;
        layout.mAttribs[4].mFormat = TinyImageFormat_R16G16B16A16_UINT;
        layout.mAttribs[4].mBinding = 0;
        layout.mAttribs[4].mLocation = 4;
        layout.mAttribs[4].mOffset = kPassoEsperado;

        layout.mAttribs[5].mSemantic = SEMANTIC_WEIGHTS;
        layout.mAttribs[5].mFormat = TinyImageFormat_R32G32B32A32_SFLOAT;
        layout.mAttribs[5].mBinding = 0;
        layout.mAttribs[5].mLocation = 5;
        layout.mAttribs[5].mOffset = kPassoEsperado + 4 * sizeof(uint16_t);
    }

    return layout;
}

namespace detalhe {

inline Renderer*      gRenderer = NULL;
inline MeshBatcherDesc gDesc = {};

/// A ponte DESENHA? Vira false quando o `load()` recusa (sem depth target).
inline bool gEnabled = false;

/// A ponte ALOCOU? Separado do `gEnabled` de proposito.
///
/// O `init()` aloca quando habilitada; o `load()` pode DESABILITAR depois (mesh
/// sem depth). O `exit()` saia cedo em `!gEnabled` -- e os tres blocos do
/// `init()` nunca eram liberados. Vazamento no caminho de FALHA, que e o
/// caminho que menos se olha.
inline bool gAlocado = false;

inline Shader*   gShaders[kVariantes] = {};
inline Pipeline* gPipelines[kVariantes] = {};

// **Um conjunto por FREQUENCIA** (task 18). Ate a 0.22.1 havia um so, chamado
// `PerFrame` e ligado por DESENHO, carregando as tres cadencias juntas.
inline DescriptorSet* gConjuntoDoQuadro = NULL;  // camera + luz: frameCount
inline DescriptorSet* gConjuntoDeMaterial = NULL; // material: maxMaterials + 1
inline DescriptorSet* gConjuntoDoObjeto = NULL;  // a modelo: frameCount x maxInstances

inline Buffer** gCbDoQuadro = NULL;    // frameCount
inline Buffer** gCbDoMaterial = NULL;  // maxMaterials + 1
inline Buffer** gCbDoObjeto = NULL;    // frameCount x maxInstances
inline Buffer** gBufDeJuntas = NULL;   // frameCount, com maxJuntas matrizes cada
inline uint32_t gJuntasUsadas = 0;     // neste quadro

// O `PerFrame` e escrito UMA vez por quadro, no primeiro `draw`. Ver o
// comentario do `draw` sobre por que isso vira um contrato para a cena.
inline bool gQuadroEscrito = false;
inline bool gAvisouSetterTardio = false;

inline Geometry** gMalhas = NULL;
// So nas malhas animadas: a pose de repouso inversa e o mapa "junta da malha ->
// junta do esqueleto". NULL numa malha simples, e e assim que se distingue.
inline GeometryData** gDadosDeSkin = NULL;
inline TabelaDeRecursos gVagasDeMalha; // o handle publico -> indice em `gMalhas`

// Os materiais. O indice 0 do descriptor set e sempre o PADRAO (mapa de cor
// branco 1x1, mapa de normal plano 1x1); os carregados vem depois. Por isso o
// material da vaga `v` mora no slot `v + 1`.
inline Texture** gTexturas = NULL; // 2 por material carregado
inline Texture*       gCorPadrao = NULL;
inline Texture*       gNormalPadrao = NULL;
inline TabelaDeRecursos gVagasDeMaterial;
inline MaterialHandle gMaterialDoQuadro = kSemMaterial;

// quadro em andamento
inline Cmd*     gCmd = NULL;
inline uint32_t gFrameIndex = 0;
inline uint32_t gUsadas = 0; // instancias ja gastas neste quadro
inline mat4     gViewProj = mat4::identity();
inline bool     gOverflowLogged = false;

// Os dois irmaos do `gOverflowLogged`, e pela mesma razao: o log e uma vez por
// EXECUCAO, porque `draw` acontece 60 vezes por segundo. Quem conta e o
// `Stats::dropped`, que e por quadro.
inline bool gHandleInvalidoLogado = false;
inline bool gSkinInvalidoLogado = false;
inline bool gJuntasEstouradasLogado = false;
inline bool gMaterialInvalidoLogado = false;

// A luz do quadro. Vale ate a proxima chamada de `setLight`/`setAmbient`, como
// a camera -- e, como ela, e estado de CENA e nao de objeto: dois corpos no
// mesmo quadro reagem a mesma luz sem cada um carregar o seu rig (criterio 3 da
// task 13).
inline DirectionalLight  gLuz = {};
inline Ambient           gAmbiente = {};
inline ModoDeConferencia gModo = {};

inline Stats gCurrent = {};
inline Stats gLastFrame = {};

} // namespace detalhe

namespace detalhe {

/// Uma textura 1x1 de um pixel so, para ser o material PADRAO.
///
/// **E ela que faz "sem mapa" deixar de ser um caso especial.** Com um branco
/// 1x1 no lugar do mapa de cor e um plano 1x1 no de normal, o shader multiplica
/// e transforma como sempre, e o resultado e o material constante -- sem `if`,
/// sem variante de pipeline, sem um caminho de codigo que so alguns modelos
/// percorrem (e que so alguns modelos testam).
inline Texture* criarTextura1x1(const uint8_t r, const uint8_t g, const uint8_t b, const uint8_t a, const char* nome)
{
    TextureDesc desc = {};
    desc.mWidth = 1;
    desc.mHeight = 1;
    desc.mDepth = 1;
    desc.mArraySize = 1;
    desc.mMipLevels = 1;
    // **`SAMPLE_COUNT_1`, e nao o zero do valor-inicializado.** O enum comeca em
    // 1 (`IGraphics.h:321`), entao um `TextureDesc` zerado pede zero amostras --
    // e o D3D12 recusa com `E_INVALIDARG` (0x80070057) na criacao do recurso.
    // Faltar este campo derrubou o executavel do degrau 07 antes da janela abrir.
    desc.mSampleCount = SAMPLE_COUNT_1;
    desc.mFormat = TinyImageFormat_R8G8B8A8_UNORM;
    desc.mStartState = RESOURCE_STATE_SHADER_RESOURCE;
    desc.mDescriptors = DESCRIPTOR_TYPE_TEXTURE;
    desc.pName = nome;

    Texture*        textura = NULL;
    TextureLoadDesc carga = {};
    carga.ppTexture = &textura;
    carga.pDesc = &desc;
    addResource(&carga, NULL);
    waitForAllResourceLoads();

    if (textura == NULL)
    {
        return NULL;
    }

    const uint8_t      pixel[4] = { r, g, b, a };
    TextureUpdateDesc atualizacao = { textura, 0, 1, 0, 1, RESOURCE_STATE_SHADER_RESOURCE };
    beginUpdateResource(&atualizacao);
    TextureSubresourceUpdate linha = atualizacao.getSubresourceUpdateDesc(0, 0);
    memcpy(linha.pMappedData, pixel, sizeof(pixel));
    endUpdateResource(&atualizacao);
    waitForAllResourceLoads();
    return textura;
}

/// Cria um vetor de constant buffers persistentemente mapeados.
///
/// Os tres conjuntos (quadro, material, objeto) usam a mesma mecanica e
/// diferem so na CONTAGEM e no tamanho -- que e a task 18 em uma frase.
inline Buffer** criarConstantBuffers(const uint32_t quantos, const uint64_t tamanho, const char* nome)
{
    Buffer** buffers = (Buffer**)tf_calloc(quantos, sizeof(Buffer*));
    for (uint32_t i = 0; i < quantos; ++i)
    {
        BufferLoadDesc cbDesc = {};
        cbDesc.mDesc.mDescriptors = DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        cbDesc.mDesc.mMemoryUsage = RESOURCE_MEMORY_USAGE_CPU_TO_GPU;
        cbDesc.mDesc.mFlags = BUFFER_CREATION_FLAG_PERSISTENT_MAP_BIT;
        cbDesc.mDesc.mSize = tamanho;
        cbDesc.mDesc.pName = nome;
        cbDesc.ppBuffer = &buffers[i];
        addResource(&cbDesc, NULL);
    }
    return buffers;
}

inline void liberarConstantBuffers(Buffer**& buffers, const uint32_t quantos)
{
    if (buffers == NULL)
    {
        return;
    }
    for (uint32_t i = 0; i < quantos; ++i)
    {
        if (buffers[i])
        {
            removeResource(buffers[i]);
        }
    }
    tf_free(buffers);
    buffers = NULL;
}

/// Escreve uma struct no constant buffer dado.
template <typename T>
inline void escreverCb(Buffer* destino, const T& dado)
{
    BufferUpdateDesc atualizacao = { destino };
    beginUpdateResource(&atualizacao);
    memcpy(atualizacao.pMappedData, &dado, sizeof(T));
    endUpdateResource(&atualizacao);
}

/// Quantas matrizes o buffer de juntas tem. Com o skinning desligado sobra UMA:
/// o descritor existe nos dois shaders, e descritor sem recurso nao se liga.
inline uint32_t capacidadeDeJuntas()
{
    return (gDesc.skinning && gDesc.maxJuntas > 0) ? gDesc.maxJuntas : 1u;
}

/// Liga os dois mapas e o fator de um slot do descriptor set de material.
inline void ligarMaterial(const uint32_t slot, Texture* cor, Texture* normal)
{
    DescriptorData recursos[3] = {};
    recursos[0].mIndex = SRT_RES_IDX(MeshSrtData, PerBatch, gMaterial);
    recursos[0].ppBuffers = &gCbDoMaterial[slot];
    recursos[1].mIndex = SRT_RES_IDX(MeshSrtData, PerBatch, gMapaDeCor);
    recursos[1].ppTextures = &cor;
    recursos[2].mIndex = SRT_RES_IDX(MeshSrtData, PerBatch, gMapaDeNormal);
    recursos[2].ppTextures = &normal;
    updateDescriptorSet(gRenderer, slot, gConjuntoDeMaterial, 3, recursos);
}

} // namespace detalhe

namespace detalhe {

inline void soltarMalha(const uint32_t vaga)
{
    if (gMalhas[vaga])
    {
        removeResource(gMalhas[vaga]);
        gMalhas[vaga] = NULL;
    }
    if (gDadosDeSkin[vaga])
    {
        removeResource(gDadosDeSkin[vaga]);
        gDadosDeSkin[vaga] = NULL;
    }
}

inline void soltarMaterial(const uint32_t vaga)
{
    for (uint32_t i = vaga * 2u; i < vaga * 2u + 2u; ++i)
    {
        if (gTexturas[i])
        {
            removeResource(gTexturas[i]);
            gTexturas[i] = NULL;
        }
    }
}

} // namespace detalhe

// --- ciclo de vida (chamado pelo casco da plataforma) ---

inline void init(Renderer* renderer, const MeshBatcherDesc& desc)
{
    detalhe::gRenderer = renderer;
    detalhe::gDesc = desc;
    detalhe::gEnabled = desc.enabled && renderer != NULL;
    if (!detalhe::gEnabled)
    {
        return;
    }
    detalhe::gAlocado = true;

    detalhe::gVagasDeMalha.iniciar(desc.maxMeshes);
    detalhe::gVagasDeMaterial.iniciar(desc.maxMaterials);

    detalhe::gMalhas = (Geometry**)tf_calloc(desc.maxMeshes, sizeof(Geometry*));
    detalhe::gDadosDeSkin = (GeometryData**)tf_calloc(desc.maxMeshes, sizeof(GeometryData*));

    detalhe::gTexturas = (Texture**)tf_calloc(desc.maxMaterials * 2u, sizeof(Texture*));
}

inline void exit()
{
    // **`gAlocado`, e nao `gEnabled`.** Ver a declaracao dos dois: uma ponte que
    // o `load()` desligou continua tendo o que liberar.
    if (!detalhe::gAlocado)
    {
        return;
    }
    // As malhas sao liberadas aqui: quem chamou `loadMesh` durante a carga da
    // cena nao tem como saber a ordem de teardown do casco, e vazar Geometry no
    // fim do processo esconderia vazamento de verdade em ferramenta de leak.
    //
    // Todas as vagas, inclusive as que esperavam a GPU: o casco ja a deixou ociosa.
    for (uint32_t i = 0; i < detalhe::gVagasDeMalha.capacidade(); ++i)
    {
        detalhe::soltarMalha(i);
    }
    for (uint32_t i = 0; i < detalhe::gVagasDeMaterial.capacidade(); ++i)
    {
        detalhe::soltarMaterial(i);
    }
    tf_free(detalhe::gMalhas);
    tf_free(detalhe::gDadosDeSkin);
    tf_free(detalhe::gTexturas);
    detalhe::gMalhas = NULL;
    detalhe::gDadosDeSkin = NULL;
    detalhe::gTexturas = NULL;
    detalhe::gVagasDeMalha.iniciar(0);
    detalhe::gVagasDeMaterial.iniciar(0);
    detalhe::gRenderer = NULL;
    detalhe::gEnabled = false;
    detalhe::gAlocado = false;
}

/// Cria shader, descriptor set, constant buffers e pipeline.
///
/// `depthFormat` vem do casco (`forgeframe::target().depthFormat`). Se vier
/// `UNDEFINED`, a ponte se desliga e loga: um pipeline com `pDepthState` e sem
/// depth target nao desenha, e o sintoma seria a tela vazia.
inline void load(const ReloadDesc* reloadDesc, const TinyImageFormat colorFormat, const SampleCount sampleCount,
                 const uint32_t sampleQuality, const TinyImageFormat depthFormat)
{
    if (!detalhe::gEnabled)
    {
        return;
    }

    if (depthFormat == TinyImageFormat_UNDEFINED)
    {
        LOGF(eERROR, "[forgemesh] mesh.enabled sem depth.enabled - a ponte 3D fica desligada");
        detalhe::gEnabled = false;
        return;
    }

    const uint32_t trechos = detalhe::gDesc.frameCount * detalhe::gDesc.maxInstances;

    if (reloadDesc->mType & RELOAD_TYPE_SHADER)
    {
        ShaderLoadDesc shaderDesc = {};
        shaderDesc.mVert.pFileName = "mesh.vert";
        shaderDesc.mFrag.pFileName = "mesh.frag";
        addShader(detalhe::gRenderer, &shaderDesc, &detalhe::gShaders[kSimples]);
        if (detalhe::gDesc.skinning)
        {
            shaderDesc.mVert.pFileName = "mesh_skin.vert"; // o fragment e o mesmo
            addShader(detalhe::gRenderer, &shaderDesc, &detalhe::gShaders[kComEsqueleto]);
        }

        const uint32_t quadros = detalhe::gDesc.frameCount;
        const uint32_t materiais = detalhe::gDesc.maxMaterials + 1u; // +1 = o padrao

        // ---- PerFrame: camera e luz, UM por quadro em voo ----
        //
        // Eram `frameCount x maxInstances` ate a 0.22.1, porque a camera e a luz
        // viajavam dentro do buffer de cada objeto. Com o default sao 2 em vez
        // de 128.
        DescriptorSetDesc quadroDesc = SRT_SET_DESC(MeshSrtData, PerFrame, quadros, 0);
        addDescriptorSet(detalhe::gRenderer, &quadroDesc, &detalhe::gConjuntoDoQuadro);
        detalhe::gCbDoQuadro =
            detalhe::criarConstantBuffers(quadros, sizeof(UniformeDoQuadro), "ForgeMesh CB quadro");

        detalhe::gBufDeJuntas = (Buffer**)tf_calloc(quadros, sizeof(Buffer*));
        for (uint32_t i = 0; i < quadros; ++i)
        {
            const uint32_t colunas = detalhe::capacidadeDeJuntas() * 4u;
            BufferLoadDesc juntas = {};
            juntas.mDesc.mDescriptors = DESCRIPTOR_TYPE_BUFFER;
            juntas.mDesc.mMemoryUsage = RESOURCE_MEMORY_USAGE_CPU_TO_GPU;
            juntas.mDesc.mFlags = BUFFER_CREATION_FLAG_PERSISTENT_MAP_BIT;
            juntas.mDesc.mStartState = RESOURCE_STATE_SHADER_RESOURCE;
            juntas.mDesc.mFirstElement = 0;
            juntas.mDesc.mElementCount = colunas;
            juntas.mDesc.mStructStride = sizeof(vec4);
            juntas.mDesc.mSize = (uint64_t)colunas * sizeof(vec4);
            juntas.mDesc.pName = "ForgeMesh juntas";
            juntas.ppBuffer = &detalhe::gBufDeJuntas[i];
            addResource(&juntas, NULL);
        }

        // ---- PerDraw: a matriz de modelo, uma por (quadro x instancia) ----
        DescriptorSetDesc objetoDesc = SRT_SET_DESC(MeshSrtData, PerDraw, trechos, 0);
        addDescriptorSet(detalhe::gRenderer, &objetoDesc, &detalhe::gConjuntoDoObjeto);
        detalhe::gCbDoObjeto =
            detalhe::criarConstantBuffers(trechos, sizeof(UniformeDoObjeto), "ForgeMesh CB objeto");

        // ---- PerBatch: o material ----
        DescriptorSetDesc materialDesc = SRT_SET_DESC(MeshSrtData, PerBatch, materiais, 0);
        addDescriptorSet(detalhe::gRenderer, &materialDesc, &detalhe::gConjuntoDeMaterial);
        detalhe::gCbDoMaterial =
            detalhe::criarConstantBuffers(materiais, sizeof(UniformeDoMaterial), "ForgeMesh CB material");

        waitForAllResourceLoads();

        for (uint32_t i = 0; i < quadros; ++i)
        {
            DescriptorData p[2] = {};
            p[0].mIndex = SRT_RES_IDX(MeshSrtData, PerFrame, gQuadro);
            p[0].ppBuffers = &detalhe::gCbDoQuadro[i];
            p[1].mIndex = SRT_RES_IDX(MeshSrtData, PerFrame, gJuntas);
            p[1].ppBuffers = &detalhe::gBufDeJuntas[i];
            updateDescriptorSet(detalhe::gRenderer, i, detalhe::gConjuntoDoQuadro, 2, p);
        }
        for (uint32_t i = 0; i < trechos; ++i)
        {
            DescriptorData p = {};
            p.mIndex = SRT_RES_IDX(MeshSrtData, PerDraw, gObjeto);
            p.ppBuffers = &detalhe::gCbDoObjeto[i];
            updateDescriptorSet(detalhe::gRenderer, i, detalhe::gConjuntoDoObjeto, 1, &p);
        }

        // O material (task 12). `+1` porque o slot 0 e o padrao.
        // Branco 1x1 e normal plana 1x1. A normal plana e `(0,0,1)` codificada
        // no swizzle `{x,x,x,y}` da `-pt --normalmap`: X e Y no meio da faixa
        // (128) e Z reconstruido como 1.
        detalhe::gCorPadrao = detalhe::criarTextura1x1(255, 255, 255, 255, "ForgeMesh cor padrao");
        detalhe::gNormalPadrao = detalhe::criarTextura1x1(128, 128, 128, 128, "ForgeMesh normal padrao");
        // O material PADRAO: fator branco, mapas neutros.
        UniformeDoMaterial padrao = {};
        padrao.baseColor = float4(1.0f, 1.0f, 1.0f, 1.0f);
        detalhe::escreverCb(detalhe::gCbDoMaterial[0], padrao);
        detalhe::ligarMaterial(0, detalhe::gCorPadrao, detalhe::gNormalPadrao);

        // Os materiais que ja tinham sido carregados voltam a ser ligados: o
        // `load` roda de novo em reload de shader, e o descriptor set e novo.
        //
        // **O fallback para os padroes tem de estar AQUI tambem.** Um material
        // sem mapa guarda `NULL` em `gTexturas` (e o caso legitimo do "so
        // fator"), e ligar `NULL` no descriptor set nao e o mesmo que ligar o
        // padrao. A primeira versao deste laco nao fazia o fallback: era codigo
        // errado que nunca tinha rodado, porque hoje o `load` acontece antes de
        // qualquer `loadMaterial` e o laco fica vazio.
        for (uint32_t i = 0; i < detalhe::gVagasDeMaterial.capacidade(); ++i)
        {
            Texture* cor = detalhe::gTexturas[i * 2u];
            Texture* normal = detalhe::gTexturas[i * 2u + 1u];
            detalhe::ligarMaterial(i + 1u, cor ? cor : detalhe::gCorPadrao, normal ? normal : detalhe::gNormalPadrao);
        }
    }

    if (reloadDesc->mType & (RELOAD_TYPE_SHADER | RELOAD_TYPE_RENDERTARGET))
    {
        // **O descarte de face e do RASTERIZADOR** (criterio 3 da task 11). No
        // Vigil ele era feito na CPU e ficou com o sinal invertido por um degrau
        // inteiro -- o jogo desenhava as COSTAS dos corpos.
        //
        // `FRONT_FACE_CCW`, que e o default e e o do glTF: a face da frente e
        // anti-horaria, e as matrizes que esta ponte espera **preservam a mao**.
        //
        // > **Isto era `FRONT_FACE_CW` na 0.18.0, e a mudanca nao e cosmetica.**
        // > Naquela versao o consumidor montava a camera com o `lookAtLH`/
        // > `perspectiveLH` do The-Forge -- matrizes CANHOTAS sobre malha
        // > DESTRA. A troca de mao inverte o enrolamento na tela, e por isso o
        // > `CW` funcionava... desenhando a cena ESPELHADA. Espelhado continua
        // > parecendo certo enquanto nao ha com o que comparar.
        // >
        // > A `cengine::camera3d` (task 29) emite matrizes destras, e com elas o
        // > enrolamento do glTF chega intacto. **Quem alimentar esta ponte com
        // > matrizes canhotas vera o interior dos corpos** -- e esse e o sintoma
        // > certo, porque diz que a camera esta espelhando a cena.
        RasterizerStateDesc rasterizador = {};
        rasterizador.mCullMode = CULL_MODE_BACK;
        rasterizador.mFrontFace = FRONT_FACE_CCW;

        DepthStateDesc profundidade = {};
        profundidade.mDepthTest = true;
        profundidade.mDepthWrite = true;
        // LEQUAL porque o casco limpa a profundidade em 1.0 (Z padrao). Ver
        // TheForgeDepthDesc::clearDepth -- e uma decisao em tres lugares.
        profundidade.mDepthFunc = CMP_LEQUAL;

        PipelineDesc desc = {};
        desc.mType = PIPELINE_TYPE_GRAPHICS;
        // Os TRES conjuntos, cada um na sua cadencia (task 18). O primeiro
        // argumento (`Persistent`) segue NULL: o modulo nao tem recurso que
        // viva o programa inteiro.
        PIPELINE_LAYOUT_DESC(desc, NULL, SRT_LAYOUT_DESC(MeshSrtData, PerFrame),
                             SRT_LAYOUT_DESC(MeshSrtData, PerBatch),
                             SRT_LAYOUT_DESC(MeshSrtData, PerDraw));
        GraphicsPipelineDesc& grafico = desc.mGraphicsDesc;
        grafico.mPrimitiveTopo = PRIMITIVE_TOPO_TRI_LIST;
        grafico.mRenderTargetCount = 1;
        grafico.pColorFormats = (TinyImageFormat*)&colorFormat;
        grafico.mSampleCount = sampleCount;
        grafico.mSampleQuality = sampleQuality;
        grafico.mDepthStencilFormat = depthFormat;
        grafico.pRasterizerState = &rasterizador;
        grafico.pDepthState = &profundidade;
        for (uint32_t v = 0; v < kVariantes; ++v)
        {
            if (detalhe::gShaders[v] == NULL)
            {
                continue; // skinning desligado
            }
            // Sem `const`: o `GraphicsPipelineDesc::pVertexLayout` e um ponteiro
            // NAO-const, ao contrario do da carga.
            VertexLayout layout = layoutDe(v);
            grafico.pVertexLayout = &layout;
            grafico.pShaderProgram = detalhe::gShaders[v];
            addPipeline(detalhe::gRenderer, &desc, &detalhe::gPipelines[v]);
        }
    }
}

inline void unload(const ReloadDesc* reloadDesc)
{
    if (!detalhe::gEnabled)
    {
        return;
    }

    if (reloadDesc->mType & (RELOAD_TYPE_SHADER | RELOAD_TYPE_RENDERTARGET))
    {
        for (Pipeline*& pipeline : detalhe::gPipelines)
        {
            if (pipeline)
            {
                removePipeline(detalhe::gRenderer, pipeline);
                pipeline = NULL;
            }
        }
    }

    if (reloadDesc->mType & RELOAD_TYPE_SHADER)
    {
        const uint32_t trechos = detalhe::gDesc.frameCount * detalhe::gDesc.maxInstances;
        detalhe::liberarConstantBuffers(detalhe::gCbDoQuadro, detalhe::gDesc.frameCount);
        detalhe::liberarConstantBuffers(detalhe::gBufDeJuntas, detalhe::gDesc.frameCount);
        detalhe::liberarConstantBuffers(detalhe::gCbDoObjeto, trechos);
        detalhe::liberarConstantBuffers(detalhe::gCbDoMaterial, detalhe::gDesc.maxMaterials + 1u);

        for (DescriptorSet** conjunto: { &detalhe::gConjuntoDoQuadro, &detalhe::gConjuntoDeMaterial,
                                         &detalhe::gConjuntoDoObjeto })
        {
            if (*conjunto)
            {
                removeDescriptorSet(detalhe::gRenderer, *conjunto);
                *conjunto = NULL;
            }
        }
        // As texturas PADRAO morrem com o conjunto; as dos materiais carregados
        // sobrevivem (sao dado, e nao recurso de pipeline) e sao religadas no
        // proximo `load`.
        if (detalhe::gCorPadrao)
        {
            removeResource(detalhe::gCorPadrao);
            detalhe::gCorPadrao = NULL;
        }
        if (detalhe::gNormalPadrao)
        {
            removeResource(detalhe::gNormalPadrao);
            detalhe::gNormalPadrao = NULL;
        }
        for (Shader*& shader : detalhe::gShaders)
        {
            if (shader)
            {
                removeShader(detalhe::gRenderer, shader);
                shader = NULL;
            }
        }
    }
}

inline void begin(Cmd* cmd, const uint32_t frameIndex)
{
    if (!detalhe::gEnabled)
    {
        return;
    }
    // O casco ja esperou a GPU terminar o quadro que usava este `frameIndex`: o
    // que foi aposentado naquela epoca pode ser solto.
    detalhe::gVagasDeMalha.passarQuadro(detalhe::soltarMalha);
    detalhe::gVagasDeMaterial.passarQuadro(detalhe::soltarMaterial);

    detalhe::gCmd = cmd;
    detalhe::gFrameIndex = frameIndex;
    detalhe::gUsadas = 0;
    detalhe::gJuntasUsadas = 0;
    detalhe::gQuadroEscrito = false;

    detalhe::gLastFrame = detalhe::gCurrent;
    detalhe::gCurrent = {};
}

inline void end() { detalhe::gCmd = NULL; }

// --- carga de malha (chamada pela CENA, fora do quadro) ---

namespace detalhe {

/// **Sem `GEOMETRY_LOAD_FLAG_SHADOWED`** -- e essa ausencia e o ponto da task 11.
/// A flag existe para trazer uma copia de volta para a CPU; pedi-la significa
/// que alguem vai mexer nos vertices por conta propria, que e exatamente o que
/// esta ponte torna desnecessario.
inline Handle carregarMalha(const char* binPath, const Variante variante)
{
    if (!detalhe::gEnabled)
    {
        return kSemMalha;
    }
    if (!detalhe::gVagasDeMalha.temVaga())
    {
        LOGF(eERROR, "[forgemesh] maxMeshes (%u) estourado carregando '%s' (%u ainda esperam a GPU)",
             detalhe::gDesc.maxMeshes, binPath, detalhe::gVagasDeMalha.esperando());
        return kSemMalha;
    }

    // **O MESMO layout que montou o pipeline** (task 15a). Ele diz ao loader
    // como ARRUMAR o dado na GPU, e o loader converte o que estiver no arquivo;
    // pedir um arranjo diferente do que o pipeline espera nao da erro, da lixo.
    const VertexLayout layout = layoutDe(variante);

    Geometry*        geometria = NULL;
    GeometryData*    dados = NULL;
    GeometryLoadDesc desc = {};
    desc.ppGeometryData = (variante == kComEsqueleto) ? &dados : NULL;
    desc.pFileName = binPath;
    desc.pVertexLayout = &layout;
    desc.ppGeometry = &geometria;
    desc.mFlags = GEOMETRY_LOAD_FLAG_NONE; // <- o ponto da task
    addResource(&desc, NULL);
    waitForAllResourceLoads();

    if (geometria == NULL)
    {
        LOGF(eERROR, "[forgemesh] '%s' nao carregou", binPath);
        return kSemMalha;
    }
    if (variante == kComEsqueleto && (dados == NULL || dados->mJointCount == 0))
    {
        // Sem este aviso os pesos chegariam zerados, todo vertice iria para a
        // origem e a malha sumiria.
        LOGF(eERROR, "[forgemesh] '%s' nao tem juntas - use loadMesh, ou exporte com o esqueleto", binPath);
        if (dados)
        {
            removeResource(dados);
        }
        removeResource(geometria);
        return kSemMalha;
    }

    const Handle   h = detalhe::gVagasDeMalha.ocupar();
    const uint32_t vaga = TabelaDeRecursos::vagaDe(h);
    detalhe::gMalhas[vaga] = geometria;
    detalhe::gDadosDeSkin[vaga] = dados;

    // **O passo, CONFERIDO e nao so registrado.** Ele sai do LAYOUT pedido, e
    // nao do arquivo, entao ele nao detecta o desencontro descrito em
    // `kFormatoEmpacotado` -- mas ele detecta o layout ter mudado sem este
    // cabecalho ser relido, que e a outra metade do mesmo defeito.
    //
    // A pergunta que pega esta classe e sempre *"o que este numero DEVERIA
    // ser?"*, e ela so protege se alguem a fizer.
    if (geometria->mVertexStrides[0] != passoDe(variante))
    {
        LOGF(eERROR, "[forgemesh] '%s': passo %u B, esperado %u B - o layout e o shader divergiram", binPath,
             geometria->mVertexStrides[0], passoDe(variante));
    }

    LOGF(eINFO, "[forgemesh] '%s': %u indices, %u vertices, %u draw args, passo %u B", binPath,
         geometria->mIndexCount, geometria->mVertexCount, geometria->mDrawArgCount, geometria->mVertexStrides[0]);
    return h;
}

} // namespace detalhe

/// Carrega um `.bin` do `AssetPipelineCmd`, relativo ao `RD_MESHES` do
/// PathStatement do jogo.
[[nodiscard]] inline Handle loadMesh(const char* binPath) { return detalhe::carregarMalha(binPath, kSimples); }

/// Carrega um `.bin` COM juntas e pesos, para o `drawSkinned` (task 14).
///
/// **EXPERIMENTAL** (cengine, ADR 0004). Exige `mesh.skinning` na desc. O handle
/// serve tambem ao `draw` comum, que o mostra na pose de repouso.
[[nodiscard]] inline Handle loadSkinnedMesh(const char* binPath)
{
    if (detalhe::gEnabled && !detalhe::gDesc.skinning)
    {
        LOGF(eERROR, "[forgemesh] loadSkinnedMesh('%s') com mesh.skinning desligado", binPath);
        return kSemMalha;
    }
    return detalhe::carregarMalha(binPath, kComEsqueleto);
}

/// Carrega um material: dois mapas, opcionais.
///
/// **Caminho COM extensao**, relativo ao `RD_TEXTURES` (ex.: `"textura/albedo.tex"`).
/// A `-pt` do `AssetPipelineCmd` produz `.tex`, e nao `.dds`; o
/// `TextureLoadDesc` usa o nome como esta.
///
/// Um caminho nulo NAO e erro: fica o mapa padrao (branco 1x1 ou normal plana
/// 1x1), e o resultado e o material constante. **Um mapa que FALHA em carregar
/// tambem cai no padrao, mas com log** -- a diferenca entre "nao pedi" e "pedi e
/// nao veio" tem de aparecer, senao o defeito vira uma cor levemente diferente.
[[nodiscard]] inline MaterialHandle loadMaterial(const MaterialDesc& material)
{
    if (!detalhe::gEnabled)
    {
        return kSemMaterial;
    }
    if (detalhe::gConjuntoDeMaterial == NULL)
    {
        // **Falha com voz.** Sem este log, chamar antes do `load()` do casco
        // devolveria "sem material" e o objeto sairia BRANCO -- plausivel, e sem
        // nada dizendo por que. Todo outro caminho de erro deste modulo loga; a
        // primeira versao deste esqueceu.
        LOGF(eERROR, "[forgemesh] loadMaterial antes do load() do casco - carregue material no onEnter da cena");
        return kSemMaterial;
    }
    if (!detalhe::gVagasDeMaterial.temVaga())
    {
        LOGF(eERROR, "[forgemesh] maxMaterials (%u) estourado (%u ainda esperam a GPU)", detalhe::gDesc.maxMaterials,
             detalhe::gVagasDeMaterial.esperando());
        return kSemMaterial;
    }

    const auto carregar = [](const char* caminho, const bool ehCor) -> Texture* {
        if (caminho == NULL)
        {
            return NULL;
        }
        Texture*        textura = NULL;
        TextureLoadDesc carga = {};
        carga.pFileName = caminho;
        carga.ppTexture = &textura;
        // **SRGB so na cor.** O mapa de normal guarda DIRECAO, e nao luz;
        // interpreta-lo como sRGB distorce os valores por uma gama de 2.2 e o
        // relevo sai errado -- de um jeito plausivel, que e o pior.
        carga.mCreationFlag = ehCor ? TEXTURE_CREATION_FLAG_SRGB : TEXTURE_CREATION_FLAG_NONE;
        addResource(&carga, NULL);
        waitForAllResourceLoads();
        if (textura == NULL)
        {
            LOGF(eERROR, "[forgemesh] textura '%s' nao carregou - fica o mapa padrao", caminho);
        }
        return textura;
    };

    const MaterialHandle h = detalhe::gVagasDeMaterial.ocupar();
    const uint32_t       vaga = TabelaDeRecursos::vagaDe(h);
    Texture*             cor = carregar(material.baseColorPath, true);
    Texture*             normal = carregar(material.normalPath, false);

    detalhe::gTexturas[vaga * 2u] = cor;
    detalhe::gTexturas[vaga * 2u + 1u] = normal;
    // O FATOR vai para o constant buffer DO MATERIAL, uma vez, na carga (task
    // 18). Ate a 0.22.1 ele era reescrito a cada desenho, dentro do buffer do
    // objeto: dois corpos com o mesmo material escreviam o mesmo numero duas
    // vezes, e "material" nao era uma unidade que se ligasse de uma vez.
    UniformeDoMaterial uniforme = {};
    uniforme.baseColor = float4(material.baseColorFactor[0], material.baseColorFactor[1],
                                material.baseColorFactor[2], 1.0f);
    detalhe::escreverCb(detalhe::gCbDoMaterial[vaga + 1u], uniforme);

    detalhe::ligarMaterial(vaga + 1u, cor ? cor : detalhe::gCorPadrao, normal ? normal : detalhe::gNormalPadrao);

    LOGF(eINFO, "[forgemesh] material %u: cor='%s'%s normal='%s'%s", vaga,
         material.baseColorPath ? material.baseColorPath : "(padrao)", cor ? "" : " [FALTOU]",
         material.normalPath ? material.normalPath : "(padrao)", normal ? "" : " [FALTOU]");
    return h;
}

/// Libera uma malha. **EXPERIMENTAL** (cengine, ADR 0004).
///
/// Pode ser chamada a qualquer momento, inclusive depois de desenhar a malha neste
/// quadro. O handle deixa de valer na hora: desenhar com ele nao desenha nada e
/// conta em `Stats::dropped`. **A memoria e a vaga voltam `frameCount` quadros
/// depois**, quando a GPU terminou: quem libera uma cena e carrega outra no mesmo
/// quadro precisa de `maxMeshes` para as duas.
///
/// Handle invalido ou ja liberado nao faz nada.
inline void unloadMesh(const Handle h) { detalhe::gVagasDeMalha.aposentar(h, detalhe::gDesc.frameCount); }

/// Libera um material e as texturas dele. As regras sao as do `unloadMesh`, menos
/// uma: o corpo desenhado com o handle antigo aparece, com o material padrao.
inline void unloadMaterial(const MaterialHandle h)
{
    detalhe::gVagasDeMaterial.aposentar(h, detalhe::gDesc.frameCount);
}

/// Numero de vertices de uma malha carregada (0 para handle invalido).
[[nodiscard]] inline uint32_t vertexCount(const Handle h)
{
    if (!detalhe::gVagasDeMalha.vale(h))
    {
        return 0;
    }
    return detalhe::gMalhas[TabelaDeRecursos::vagaDe(h)]->mVertexCount;
}

// --- desenho (modo imediato, dentro do quadro) ---

/// A camera do quadro: `projecao * vista`. Vale ate a proxima chamada.
/// Avisa, uma vez por execucao, quando estado de QUADRO chega depois de o
/// quadro ja ter sido escrito.
///
/// Desde a task 18 a camera e a luz vao para a GPU **uma vez por quadro**, no
/// primeiro `draw`. Mexer nelas depois disso nao tem efeito naquele quadro --
/// antes tinha, porque cada objeto carregava a sua copia. E uma mudanca de
/// contrato, e ela precisa falhar com voz em vez de ignorar em silencio.
inline void avisarSeTardio(const char* quem)
{
    if (detalhe::gQuadroEscrito && !detalhe::gAvisouSetterTardio)
    {
        LOGF(eWARNING,
             "[forgemesh] %s chamado DEPOIS do primeiro draw do quadro: sem efeito ate o proximo. "
             "Estado de quadro (camera, luz, ambiente, modo) vai a GPU no primeiro desenho.",
             quem);
        detalhe::gAvisouSetterTardio = true;
    }
}

inline void setCamera(const mat4& viewProj)
{
    if (detalhe::gEnabled)
    {
        avisarSeTardio("setCamera");
        detalhe::gViewProj = viewProj;
    }
}

/// A luz direcional da cena. Vale ate a proxima chamada.
///
/// `direction` e **para onde a luz viaja** (a convencao do Blender); a negacao
/// e a normalizacao acontecem aqui dentro, uma vez por chamada, e nao por pixel.
inline void setLight(const DirectionalLight& luz)
{
    if (detalhe::gEnabled)
    {
        avisarSeTardio("setLight");
        detalhe::gLuz = luz;
    }
}

/// A luz ambiente da cena. Vale ate a proxima chamada.
inline void setAmbient(const Ambient& ambiente)
{
    if (detalhe::gEnabled)
    {
        avisarSeTardio("setAmbient");
        detalhe::gAmbiente = ambiente;
    }
}

/// O modo de conferencia (`usarMaterial = false` devolve a normal do vertice
/// como cor). Ate a task 19 transforma-lo em variante de pipeline.
inline void setModoDeConferencia(const ModoDeConferencia& modo)
{
    if (detalhe::gEnabled)
    {
        avisarSeTardio("setModoDeConferencia");
        detalhe::gModo = modo;
    }
}

namespace detalhe {

/// O caminho unico dos dois desenhos. `juntas` NULL = pose de repouso.
inline void desenhar(const Handle h, const mat4& model, const MaterialHandle material, const mat4* juntas,
                     const uint32_t quantasJuntas)
{
    if (!detalhe::gEnabled || detalhe::gCmd == NULL || detalhe::gPipelines[kSimples] == NULL)
    {
        return;
    }
    if (!detalhe::gVagasDeMalha.vale(h))
    {
        // **Nao e no-op: e um corpo que sumiu.** O caminho normal para chegar
        // aqui e um `loadMesh` que falhou e devolveu `kSemMalha` -- e a cena
        // segue desenhando o quadro inteiro sem ele. Este modulo prega em tres
        // comentarios que falhar calado e o pior jeito de errar; este era um
        // `return;` seco.
        //
        // O log e uma vez por execucao (a cena chama isto 60 vezes por segundo);
        // o `dropped` e o numero, e ele e o mesmo contador do lote cheio,
        // porque a pergunta que o consumidor faz e uma so: *sumiu alguma coisa?*
        if (!detalhe::gHandleInvalidoLogado)
        {
            LOGF(eWARNING, "[forgemesh] draw com malha invalida (0x%x) - o loadMesh falhou, ou ela ja foi liberada?", h);
            detalhe::gHandleInvalidoLogado = true;
        }
        ++detalhe::gCurrent.dropped;
        return;
    }
    const bool temMaterial = detalhe::gVagasDeMaterial.vale(material);
    if (material != kSemMaterial && !temMaterial)
    {
        // Material invalido NAO dropa o desenho: o corpo aparece com o material
        // padrao, que e uma imagem util. Mas ele tem de se distinguir de
        // `kSemMaterial` ("nao pedi"), senao um `loadMaterial` que falhou vira
        // uma cor levemente diferente e mais nada.
        if (!detalhe::gMaterialInvalidoLogado)
        {
            LOGF(eWARNING, "[forgemesh] draw com material invalido (0x%x) - fica o padrao", material);
            detalhe::gMaterialInvalidoLogado = true;
        }
    }
    if (detalhe::gUsadas >= detalhe::gDesc.maxInstances)
    {
        if (!detalhe::gOverflowLogged)
        {
            LOGF(eWARNING, "[forgemesh] lote cheio (%u instancias) - malha dropada", detalhe::gDesc.maxInstances);
            detalhe::gOverflowLogged = true;
        }
        ++detalhe::gCurrent.dropped;
        return;
    }

    // ---- as juntas (task 14) ----
    //
    // Antes de gastar a instancia: um corpo que nao coube nao ocupa lugar.
    const uint32_t      vaga = TabelaDeRecursos::vagaDe(h);
    const GeometryData* skin = detalhe::gDadosDeSkin[vaga];
    const Variante      variante = skin ? kComEsqueleto : kSimples;
    const uint32_t      primeiraJunta = detalhe::gJuntasUsadas;
    if (skin)
    {
        if (primeiraJunta + skin->mJointCount > detalhe::gDesc.maxJuntas)
        {
            if (!detalhe::gJuntasEstouradasLogado)
            {
                LOGF(eWARNING, "[forgemesh] maxJuntas (%u) estourado - corpo animado dropado",
                     detalhe::gDesc.maxJuntas);
                detalhe::gJuntasEstouradasLogado = true;
            }
            ++detalhe::gCurrent.dropped;
            return;
        }

        mat4* destino = (mat4*)detalhe::gBufDeJuntas[detalhe::gFrameIndex]->pCpuMappedAddress + primeiraJunta;
        for (uint32_t i = 0; i < skin->mJointCount; ++i)
        {
            // O indice que o vertice guarda e da MALHA; o `pJointRemaps` leva ao
            // do esqueleto, que tem juntas a mais (a armadura e a 0).
            const uint32_t junta = skin->pJointRemaps[i];
            destino[i] = (juntas && junta < quantasJuntas) ? juntas[junta] * skin->pInverseBindPoses[i]
                                                           : mat4::identity();
        }
        detalhe::gJuntasUsadas += skin->mJointCount;
        detalhe::gCurrent.juntas = detalhe::gJuntasUsadas;
    }

    const uint32_t trecho = detalhe::gFrameIndex * detalhe::gDesc.maxInstances + detalhe::gUsadas;
    ++detalhe::gUsadas;

    // ---- o quadro, UMA vez (task 18) ----
    //
    // Camera, luz, ambiente e o modo de conferencia vao a GPU no PRIMEIRO
    // desenho do quadro, e nao em cada objeto. Antes da task 18 eles viajavam
    // dentro do buffer de cada corpo: dois corpos, duas copias da mesma luz.
    //
    // **O contrato que isto cria para a cena:** estado de quadro tem de ser
    // posto ANTES do primeiro `draw`. Chamar `setCamera`/`setLight` depois nao
    // tem efeito naquele quadro, e os setters avisam (uma vez) quando isso
    // acontece.
    if (!detalhe::gQuadroEscrito)
    {
        UniformeDoQuadro quadro = {};
        quadro.viewProj = detalhe::gViewProj;

        // **A negacao acontece aqui**, uma vez por QUADRO agora: o desc guarda
        // "para onde a luz viaja" (convencao do Blender) e o shader quer "de
        // onde ela vem", que e o sinal que o `dot(N, L)` espera.
        //
        // `float4` e nao `vec4`: o `DATA(float4, ...)` do FSL expande, no lado
        // C++, para o `float4` POD do ModifiedSonyMath -- so `float4x4` e
        // remapeado (para `mat4`, `fsl_srt.h:34`). Os dois existem e nao se
        // convertem.
        const vec3  viaja = vec3(detalhe::gLuz.direction[0], detalhe::gLuz.direction[1], detalhe::gLuz.direction[2]);
        const float comprimento = length(viaja);
        const vec3  vem = (comprimento > 1e-6f) ? (-viaja / comprimento) : vec3(0.0f, 1.0f, 0.0f);

        quadro.luzDirecao = float4(vem.getX(), vem.getY(), vem.getZ(), 0.0f); // w nao usado
        quadro.luzCor =
            float4(detalhe::gLuz.color[0], detalhe::gLuz.color[1], detalhe::gLuz.color[2], detalhe::gLuz.intensity);
        quadro.ambiente = float4(detalhe::gAmbiente.color[0], detalhe::gAmbiente.color[1],
                                 detalhe::gAmbiente.color[2], detalhe::gAmbiente.intensity);
        // `x != 0` LIGA a conferencia. O sentido inverteu em relacao ao
        // `albedo.w` da 0.22.1, onde zero ligava -- e esta escrito nos dois
        // lados.
        quadro.modoDeConferencia = float4(detalhe::gModo.usarMaterial ? 0.0f : 1.0f, 0.0f, 0.0f, 0.0f);

        detalhe::escreverCb(detalhe::gCbDoQuadro[detalhe::gFrameIndex], quadro);
        detalhe::gQuadroEscrito = true;
    }

    // ---- o objeto ----
    UniformeDoObjeto objeto = {};
    objeto.modelo = model;
    objeto.juntas = uint4(primeiraJunta, 0u, 0u, 0u);
    detalhe::escreverCb(detalhe::gCbDoObjeto[trecho], objeto);

    // ---- o material ----
    //
    // O FATOR e escrito no `loadMaterial`, e nao aqui: ele muda quando o
    // material muda, e nao quando um corpo e desenhado. Era essa a mistura de
    // cadencias que a task 18 desfez.
    const uint32_t slotDoMaterial = temMaterial ? (TabelaDeRecursos::vagaDe(material) + 1u) : 0u;

    Geometry* g = detalhe::gMalhas[vaga];
    cmdBindPipeline(detalhe::gCmd, detalhe::gPipelines[variante]);
    cmdBindDescriptorSet(detalhe::gCmd, detalhe::gFrameIndex, detalhe::gConjuntoDoQuadro);

    // Trocar o material de um objeto e trocar este indice -- **a geometria nao
    // volta a passar**, que e o criterio 4 da task 12.
    cmdBindDescriptorSet(detalhe::gCmd, slotDoMaterial, detalhe::gConjuntoDeMaterial);
    cmdBindDescriptorSet(detalhe::gCmd, trecho, detalhe::gConjuntoDoObjeto);

    cmdBindVertexBuffer(detalhe::gCmd, 1, &g->pVertexBuffers[0], g->mVertexStrides, NULL);
    cmdBindIndexBuffer(detalhe::gCmd, g->pIndexBuffer, g->mIndexType, 0);
    cmdDrawIndexed(detalhe::gCmd, g->mIndexCount, 0, 0);

    ++detalhe::gCurrent.draws;
}

} // namespace detalhe

/// Desenha uma malha com a matriz de modelo dada.
///
/// A unica conta por objeto que a CPU faz e escrever essa matriz. Comparar com o
/// Vigil, que fazia uma conta por VERTICE.
inline void draw(const Handle h, const mat4& model, const MaterialHandle material = kSemMaterial)
{
    detalhe::desenhar(h, model, material, NULL, 0);
}

/// Desenha uma malha deformada por um esqueleto (task 14).
///
/// **EXPERIMENTAL** (cengine, ADR 0004).
///
/// `juntas` sao as matrizes em espaco de MODELO, na ordem do esqueleto: o que o
/// `forgeanim::jointMatrices` devolve. Este modulo nao conhece o `forgeanim`;
/// quem produzir matrizes de outro jeito usa o mesmo caminho.
inline void drawSkinned(const Handle h, const mat4& model, const mat4* juntas, const uint32_t quantasJuntas,
                        const MaterialHandle material = kSemMaterial)
{
    // Um corpo na pose de repouso parece um personagem parado. Os dois jeitos de
    // cair nela sem querer tem de falar.
    const bool malhaSimples =
        detalhe::gVagasDeMalha.vale(h) && detalhe::gDadosDeSkin[TabelaDeRecursos::vagaDe(h)] == NULL;
    if (detalhe::gEnabled && (malhaSimples || juntas == NULL) && !detalhe::gSkinInvalidoLogado)
    {
        LOGF(eWARNING, "[forgemesh] drawSkinned %s - fica a pose de repouso",
             malhaSimples ? "com malha do loadMesh (use loadSkinnedMesh)" : "sem matrizes (o ator e valido?)");
        detalhe::gSkinInvalidoLogado = true;
    }
    detalhe::desenhar(h, model, material, juntas, quantasJuntas);
}

inline Stats lastFrameStats()
{
    // O teto e respondido na LEITURA, e nao acumulado: assim o primeiro quadro
    // ja devolve um teto valido em vez de zero. Mesma escolha do forgeline.
    Stats stats = detalhe::gLastFrame;
    stats.instanceCapacity = detalhe::gDesc.maxInstances;
    stats.malhas = detalhe::gVagasDeMalha.vivos();
    stats.materiais = detalhe::gVagasDeMaterial.vivos();
    stats.esperandoGpu = detalhe::gVagasDeMalha.esperando() + detalhe::gVagasDeMaterial.esperando();
    return stats;
}

} // namespace forgemesh
