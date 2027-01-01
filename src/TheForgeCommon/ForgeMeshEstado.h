#pragma once

// ForgeMeshEstado — o layout de vertice e o estado do `forgemesh` (task 32).
//
// Peca INTERNA: quem desenha inclui so o `ForgeMesh.h`.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <tuple>
#include <vector>

// The-Forge (o include path do projeto aponta para a raiz do The-Forge).
#include "Common_3/Graphics/Interfaces/IGraphics.h"
#include "Common_3/Resources/ResourceLoader/Interfaces/IResourceLoader.h"
#include "Common_3/Utilities/Interfaces/ILog.h"
#include "Common_3/Utilities/Math/MathTypes.h"

#include "EsferasDaMalha.h"
#include "ForgeBillboard.h"
#include "ForgeFrame.h"
#include "ForgeMatriz.h"
#include "ForgeMeshCena.h"
#include "ForgeMeshDesc.h"
#include "ForgeTrava.h"
#include "LuzesPontuais.h"
#include "SombraDirecional.h"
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

/// O arranjo do vertice mais um numero por CORPO: qual dos `gObjetos` e o dele. So o pipeline o usa, porque
/// o arquivo da malha nao o tem.
[[nodiscard]] inline VertexLayout layoutDoPipeline(const uint32_t variante)
{
    VertexLayout layout = layoutDe(variante);
    layout.mBindingCount = 2;
    layout.mBindings[1].mStride = sizeof(uint32_t);
    layout.mBindings[1].mRate = VERTEX_BINDING_RATE_INSTANCE;
    VertexAttrib& objeto = layout.mAttribs[layout.mAttribCount];
    objeto.mSemantic = SEMANTIC_TEXCOORD1;
    objeto.mFormat = TinyImageFormat_R32_UINT;
    objeto.mBinding = 1;
    objeto.mLocation = layout.mAttribCount;
    objeto.mOffset = 0;
    ++layout.mAttribCount;
    return layout;
}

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
inline Pipeline* gTransparentes[kVariantes] = {}; // o mesmo shader, com mistura (task 25)

// A sombra (task 24). Tudo NULL com `shadowMapSize` zero.
inline Shader*       gShadersDeSombra[kVariantes] = {};
inline Pipeline*     gPipelinesDeSombra[kVariantes] = {};

/// Um mapa de sombra e o lugar que ele cobre. `alvo` NULL: a cena nao o pediu.
struct MapaDeSombra
{
    RenderTarget* alvo = NULL;
    ResourceState estado = RESOURCE_STATE_DEPTH_WRITE;
    uint32_t      lado = 0;
    AreaDeSombra  area = {};
};
inline constexpr uint32_t kPerto = 0;
inline constexpr uint32_t kLonge = 1; // task 48
inline constexpr uint32_t kMapasDeSombra = 2;
inline MapaDeSombra       gMapasDeSombra[kMapasDeSombra] = {};

/// Um desenho pedido pela cena, a espera do fim dela.
struct Pedido
{
    uint32_t malha = 0;    // a vaga em `gMalhas`
    uint32_t objeto = 0;   // o indice em `gObjetos`
    uint32_t material = 0; // o indice no conjunto PerBatch
    Variante variante = kSimples;
    cengine::math3d::Vec3 origem = {};
    cengine::math3d::Sphere tamanho = {}; // no mundo
    float longe = 0.0f; // de quem olha, para a ordem do quadro
};
inline std::vector<Pedido> gOpacosDoQuadro;
inline std::vector<Pedido> gTransparentesDoQuadro;
inline std::vector<const Pedido*> gOrdem; // a de um passe, com os iguais lado a lado
inline bool                gFilaExecutada = false;

// **Um conjunto por FREQUENCIA** (task 18). Ate a 0.22.1 havia um so, chamado
// `PerFrame` e ligado por DESENHO, carregando as tres cadencias juntas.
inline DescriptorSet* gConjuntoDoQuadro = NULL;  // camera + luz: ver `quadrosDoConjunto`
inline DescriptorSet* gConjuntoDeMaterial = NULL; // material: maxMaterials + 1

inline Buffer** gCbDoQuadro = NULL;    // o mesmo
inline Buffer** gCbDoMaterial = NULL;  // maxMaterials + 1
inline Buffer** gBufDeObjetos = NULL;  // frameCount, com maxInstances `DadosDoObjeto` cada
inline Buffer** gBufDaOrdem = NULL;    // frameCount: que objeto e cada corpo dos comandos, um passe atras do outro
inline uint32_t gOrdemUsada = 0;       // neste quadro
inline Buffer** gBufDeJuntas = NULL;   // frameCount, com maxJuntas matrizes cada
inline uint32_t gJuntasUsadas = 0;     // neste quadro

inline Geometry** gMalhas = NULL;
inline std::vector<std::string> gNomesDeMalha; // o arquivo de cada uma, para o registro da trava
// So nas malhas animadas: a pose de repouso inversa e o mapa "junta da malha ->
// junta do esqueleto". NULL numa malha simples, e e assim que se distingue.
inline GeometryData** gDadosDeSkin = NULL;
inline std::vector<EsferasDaMalha> gEsferasDeMalha; // task 49
inline TabelaDeRecursos gVagasDeMalha; // o handle publico -> indice em `gMalhas`

// Os materiais. O indice 0 do descriptor set e sempre o PADRAO (mapa de cor
// branco 1x1, mapa de normal plano 1x1); os carregados vem depois. Por isso o
// material da vaga `v` mora no slot `v + 1`.
inline Texture** gTexturas = NULL; // 2 por material carregado
inline Texture*       gCorPadrao = NULL;
inline Texture*       gNormalPadrao = NULL;
inline TabelaDeRecursos gVagasDeMaterial;
inline std::vector<bool> gMaterialTransparente; // por vaga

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
inline bool gBillboardEstouradoLogado = false;
inline bool gSombraDesligadaLogado = false;
inline bool gForaDaCenaLogado = false;

// A luz do quadro. Vale ate a proxima chamada de `setLight`/`setAmbient`, como
// a camera -- e, como ela, e estado de CENA e nao de objeto: dois corpos no
// mesmo quadro reagem a mesma luz sem cada um carregar o seu rig (criterio 3 da
// task 13).
inline DirectionalLight  gLuz = {};
inline Ambient           gCeu = {};
inline Ambient           gChao = {}; // igual ao ceu em quem usa uma cor so
inline ModoDeConferencia gModo = {};
inline Tone              gTom = {};
inline Halo              gHalo = {};

static_assert(kMaxLuzesPontuais == FORGEMESH_MAX_LUZES, "o teto de luzes do shader e o do C++ divergiram");
inline std::vector<PointLight> gLuzesPontuais; // as do quadro

inline Stats gCurrent = {};
inline Stats gLastFrame = {};
inline uint32_t gFalhas = 0; // ver `Stats::falhas`

} // namespace detalhe

} // namespace forgemesh
