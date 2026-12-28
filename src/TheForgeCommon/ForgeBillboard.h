#pragma once

// ForgeBillboard — circulos macios virados para a camera (task 26).
//
// Peca INTERNA do `forgemesh`: quem desenha
// chama `forgemesh::drawBillboard`. Mora separado porque tem shader, pipeline e
// buffer proprios, e nenhum deles e de malha.
//
// Um lote so por quadro, montado na CPU. A cor vai pre-multiplicada, e por isso
// faisca (soma luz) e poeira (cobre) saem no MESMO desenho, em ordem.
//
// **Parecido com o `ForgeLote.h`, e nao o usa de proposito.** La os vertices saem na
// ordem em que foram pedidos, varias vezes por quadro, por cima da cena. Aqui se
// guardam os pedidos, ordena-se por profundidade e desenha-se uma vez, DENTRO da cena.
// Um conserto no teto ou nos avisos de um nao se aplica ao outro.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "Common_3/Graphics/Interfaces/IGraphics.h"
#include "Common_3/Resources/ResourceLoader/Interfaces/IResourceLoader.h"
#include "Common_3/Utilities/Interfaces/ILog.h"
#include "Common_3/Utilities/Math/MathTypes.h"

#include "ForgeMeshDesc.h"

#include "Common_3/Graphics/FSL/defaults.h"

#include "Shaders/FSL/mesh.srt.h"

namespace forgebillboard {

struct Vertice
{
    float posicao[3];
    float uv[2];
    float cor[4];
};

namespace detalhe {

inline uint32_t  gTeto = 0; // por quadro; zero desliga
inline uint32_t  gQuadros = 0;
inline Shader*   gShader = NULL;
inline Pipeline* gPipeline = NULL;
inline std::vector<Buffer*>              gBuffers; // um por quadro em voo
inline std::vector<forgemesh::Billboard> gFila;

} // namespace detalhe

inline void iniciar(const uint32_t teto, const uint32_t quadros)
{
    detalhe::gTeto = teto;
    detalhe::gQuadros = quadros;
    detalhe::gFila.reserve(teto);
}

inline void carregar(Renderer* renderer, const ReloadDesc* reloadDesc, const TinyImageFormat cor,
                     const SampleCount amostras, const uint32_t qualidade, const TinyImageFormat profundidade)
{
    if (detalhe::gTeto == 0)
    {
        return;
    }
    if (reloadDesc->mType & RELOAD_TYPE_SHADER)
    {
        ShaderLoadDesc shader = {};
        shader.mVert.pFileName = "billboard.vert";
        shader.mFrag.pFileName = "billboard.frag";
        addShader(renderer, &shader, &detalhe::gShader);

        detalhe::gBuffers.assign(detalhe::gQuadros, NULL);
        for (Buffer*& buffer : detalhe::gBuffers)
        {
            BufferLoadDesc desc = {};
            desc.mDesc.mDescriptors = DESCRIPTOR_TYPE_VERTEX_BUFFER;
            desc.mDesc.mMemoryUsage = RESOURCE_MEMORY_USAGE_CPU_TO_GPU;
            desc.mDesc.mFlags = BUFFER_CREATION_FLAG_PERSISTENT_MAP_BIT;
            desc.mDesc.mSize = (uint64_t)detalhe::gTeto * 6u * sizeof(Vertice);
            desc.mDesc.pName = "ForgeBillboard VB";
            desc.ppBuffer = &buffer;
            addResource(&desc, NULL);
        }
        waitForAllResourceLoads();
    }
    if (reloadDesc->mType & (RELOAD_TYPE_SHADER | RELOAD_TYPE_RENDERTARGET))
    {
        VertexLayout layout = {};
        layout.mBindingCount = 1;
        layout.mBindings[0].mStride = sizeof(Vertice);
        layout.mAttribCount = 3;
        layout.mAttribs[0].mSemantic = SEMANTIC_POSITION;
        layout.mAttribs[0].mFormat = TinyImageFormat_R32G32B32_SFLOAT;
        layout.mAttribs[0].mLocation = 0;
        layout.mAttribs[0].mOffset = offsetof(Vertice, posicao);
        layout.mAttribs[1].mSemantic = SEMANTIC_TEXCOORD0;
        layout.mAttribs[1].mFormat = TinyImageFormat_R32G32_SFLOAT;
        layout.mAttribs[1].mLocation = 1;
        layout.mAttribs[1].mOffset = offsetof(Vertice, uv);
        layout.mAttribs[2].mSemantic = SEMANTIC_COLOR;
        layout.mAttribs[2].mFormat = TinyImageFormat_R32G32B32A32_SFLOAT;
        layout.mAttribs[2].mLocation = 2;
        layout.mAttribs[2].mOffset = offsetof(Vertice, cor);

        RasterizerStateDesc rasterizador = {};
        rasterizador.mCullMode = CULL_MODE_NONE;

        // Testa a profundidade (uma parede na frente esconde) e nao escreve: um
        // circulo macio nao pode recortar o que vem atras dele.
        DepthStateDesc z = {};
        z.mDepthTest = true;
        z.mDepthWrite = false;
        z.mDepthFunc = CMP_LEQUAL;

        BlendStateDesc blend = {};
        blend.mSrcFactors[0] = BC_ONE; // a cor ja vem multiplicada
        blend.mDstFactors[0] = BC_ONE_MINUS_SRC_ALPHA;
        blend.mSrcAlphaFactors[0] = BC_ZERO;
        blend.mDstAlphaFactors[0] = BC_ONE;
        blend.mBlendModes[0] = BM_ADD;
        blend.mBlendAlphaModes[0] = BM_ADD;
        blend.mColorWriteMasks[0] = COLOR_MASK_ALL;
        blend.mRenderTargetMask = BLEND_STATE_TARGET_0;

        PipelineDesc desc = {};
        desc.mType = PIPELINE_TYPE_GRAPHICS;
        PIPELINE_LAYOUT_DESC(desc, NULL, SRT_LAYOUT_DESC(MeshSrtData, PerFrame),
                             SRT_LAYOUT_DESC(MeshSrtData, PerBatch), SRT_LAYOUT_DESC(MeshSrtData, PerDraw));
        TinyImageFormat       formato = cor;
        GraphicsPipelineDesc& g = desc.mGraphicsDesc;
        g.mPrimitiveTopo = PRIMITIVE_TOPO_TRI_LIST;
        g.mRenderTargetCount = 1;
        g.pColorFormats = &formato;
        g.mSampleCount = amostras;
        g.mSampleQuality = qualidade;
        g.mDepthStencilFormat = profundidade;
        g.pRasterizerState = &rasterizador;
        g.pDepthState = &z;
        g.pBlendState = &blend;
        g.pVertexLayout = &layout;
        g.pShaderProgram = detalhe::gShader;
        addPipeline(renderer, &desc, &detalhe::gPipeline);
    }
}

inline void descarregar(Renderer* renderer, const ReloadDesc* reloadDesc)
{
    if ((reloadDesc->mType & (RELOAD_TYPE_SHADER | RELOAD_TYPE_RENDERTARGET)) && detalhe::gPipeline)
    {
        removePipeline(renderer, detalhe::gPipeline);
        detalhe::gPipeline = NULL;
    }
    if (reloadDesc->mType & RELOAD_TYPE_SHADER)
    {
        for (Buffer* buffer : detalhe::gBuffers)
        {
            if (buffer)
            {
                removeResource(buffer);
            }
        }
        detalhe::gBuffers.clear();
        if (detalhe::gShader)
        {
            removeShader(renderer, detalhe::gShader);
            detalhe::gShader = NULL;
        }
    }
}

/// False quando nao coube.
inline bool enfileirar(const forgemesh::Billboard& b)
{
    if (detalhe::gFila.size() >= detalhe::gTeto)
    {
        return false;
    }
    detalhe::gFila.push_back(b);
    return true;
}

/// Desenha a fila e a esvazia. O conjunto PerFrame e o do `forgemesh`.
inline void desenharFila(Cmd* cmd, const uint32_t quadro, const mat4& viewProj, DescriptorSet* conjuntoDoQuadro)
{
    if (detalhe::gFila.empty() || detalhe::gPipeline == NULL)
    {
        detalhe::gFila.clear();
        return;
    }

    // As linhas da matriz da camera dizem para onde ficam a direita, o alto e o
    // fundo da tela, em perspectiva ou ortografica.
    const vec4 lx = viewProj.getRow(0);
    const vec4 ly = viewProj.getRow(1);
    const vec4 lz = viewProj.getRow(2);
    const float longe[3] = { lz.getX(), lz.getY(), lz.getZ() };
    const vec3 direita = normalize(vec3(lx.getX(), lx.getY(), lx.getZ()));
    const vec3 cima = normalize(vec3(ly.getX(), ly.getY(), ly.getZ()));
    const auto fundo = [&longe](const forgemesh::Billboard& b)
    { return longe[0] * b.position[0] + longe[1] * b.position[1] + longe[2] * b.position[2]; };
    std::stable_sort(detalhe::gFila.begin(), detalhe::gFila.end(),
                     [&fundo](const forgemesh::Billboard& a, const forgemesh::Billboard& b)
                     { return fundo(a) > fundo(b); }); // o mais longe primeiro

    static constexpr float kCantos[6][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, -1 }, { 1, 1 }, { -1, 1 } };
    Buffer*                vb = detalhe::gBuffers[quadro];
    Vertice*               v = (Vertice*)vb->pCpuMappedAddress;
    for (const forgemesh::Billboard& b : detalhe::gFila)
    {
        const float a = b.color[3];
        for (const auto& canto : kCantos)
        {
            const vec3 p = vec3(b.position[0], b.position[1], b.position[2]) + direita * (canto[0] * b.radius) +
                           cima * (canto[1] * b.radius);
            *v++ = { { p.getX(), p.getY(), p.getZ() },
                     { canto[0], canto[1] },
                     { b.color[0] * a, b.color[1] * a, b.color[2] * a, a * (1.0f - b.glow) } };
        }
    }

    const uint32_t passo = sizeof(Vertice);
    cmdBindPipeline(cmd, detalhe::gPipeline);
    cmdBindDescriptorSet(cmd, quadro, conjuntoDoQuadro);
    cmdBindVertexBuffer(cmd, 1, &vb, &passo, NULL);
    cmdDraw(cmd, (uint32_t)detalhe::gFila.size() * 6u, 0);
    detalhe::gFila.clear();
}

} // namespace forgebillboard
