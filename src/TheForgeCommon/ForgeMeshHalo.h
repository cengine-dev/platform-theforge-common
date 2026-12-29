#pragma once

// ForgeMeshHalo — o que passa do limite se espalha em volta (task 44).
//
// Peca INTERNA: quem desenha inclui so o `ForgeMesh.h`. Sem `mesh.halo` nada disto existe.
//
// A sobra desce por imagens cada vez menores e volta somando. Borrar numa imagem pequena e o que
// faz um halo largo custar pouco.

#include "ForgeMeshRecursos.h"
#include "RelogioDaPlaca.h"

#include "Shaders/FSL/halo.srt.h"

namespace forgemesh {

namespace detalhe {

/// 16 bits por canal. O de 11 pesa metade, e tem menos passos que a tela nos tons claros.
inline constexpr TinyImageFormat kFormatoDaCena = TinyImageFormat_R16G16B16A16_SFLOAT;

/// O primeiro tem metade da janela, e cada um, metade do anterior.
inline constexpr uint32_t kDegrausDoHalo = 5;
/// Descer todos, e subir de volta ao primeiro.
inline constexpr uint32_t kPassadasDoHalo = 2 * kDegrausDoHalo - 1;

enum ShaderDoHalo : uint32_t
{
    kHaloPassa,
    kHaloDesce,
    kHaloSobe,
    kShadersDoHalo
};

inline RenderTarget*  gHaloRT[kDegrausDoHalo] = {};
inline ResourceState  gEstadoDoHalo[kDegrausDoHalo] = {};
inline Shader*        gShaderDoHalo[kShadersDoHalo] = {};
inline Pipeline*      gPipelineDoHalo[kShadersDoHalo] = {};
inline DescriptorSet* gConjuntoDoHalo = NULL; // frameCount x kPassadasDoHalo
inline Buffer**       gCbDoHalo = NULL;       // frameCount

/// Um triangulo que cobre a tela, sem vertices nem profundidade. O `desc` ja traz o layout.
inline void criarPipelineDeTelaCheia(PipelineDesc& desc, Shader* shader, TinyImageFormat alvo, const SampleCount amostras,
                                     const uint32_t qualidade, BlendStateDesc* mistura, Pipeline** pronto)
{
    RasterizerStateDesc rasterizador = {};
    rasterizador.mCullMode = CULL_MODE_NONE;

    desc.mType = PIPELINE_TYPE_GRAPHICS;
    GraphicsPipelineDesc& g = desc.mGraphicsDesc;
    g.mPrimitiveTopo = PRIMITIVE_TOPO_TRI_LIST;
    g.mRenderTargetCount = 1;
    g.pColorFormats = &alvo;
    g.mSampleCount = amostras;
    g.mSampleQuality = qualidade;
    g.mDepthStencilFormat = TinyImageFormat_UNDEFINED;
    g.pRasterizerState = &rasterizador;
    g.pBlendState = mistura;
    g.pShaderProgram = shader;
    addPipeline(gRenderer, &desc, pronto);
}

/// Uma imagem com luz acima de 1, que se desenha e depois se le.
inline RenderTarget* criarImagemDeLuz(const uint32_t largura, const uint32_t altura, const ClearValue& fundo, const char* nome)
{
    RenderTargetDesc desc = {};
    desc.mWidth = largura;
    desc.mHeight = altura;
    desc.mDepth = 1;
    desc.mArraySize = 1;
    desc.mMipLevels = 1;
    desc.mSampleCount = SAMPLE_COUNT_1;
    desc.mFormat = kFormatoDaCena;
    desc.mClearValue = fundo;
    desc.mStartState = RESOURCE_STATE_RENDER_TARGET;
    desc.mDescriptors = DESCRIPTOR_TYPE_TEXTURE;
    desc.pName = nome;
    RenderTarget* rt = NULL;
    addRenderTarget(gRenderer, &desc, &rt);
    return rt;
}

/// As imagens sao recriadas com a janela, e o conjunto e criado no `load`: quem vier depois liga.
inline void ligarHalo(RenderTarget* cena)
{
    if (gConjuntoDoHalo == NULL || cena == NULL || gHaloRT[0] == NULL)
    {
        return;
    }
    for (uint32_t i = 0; i < gDesc.frameCount * kPassadasDoHalo; ++i)
    {
        // Descendo, le o degrau anterior; subindo, o seguinte.
        const uint32_t passada = i % kPassadasDoHalo;
        RenderTarget*  fonte = passada == 0               ? cena
                               : passada < kDegrausDoHalo ? gHaloRT[passada - 1]
                                                          : gHaloRT[kPassadasDoHalo - passada];
        DescriptorData p[2] = {};
        p[0].mIndex = SRT_RES_IDX(HaloSrtData, PerFrame, gAjusteDoHalo);
        p[0].ppBuffers = &gCbDoHalo[i / kPassadasDoHalo];
        p[1].mIndex = SRT_RES_IDX(HaloSrtData, PerFrame, gFonte);
        p[1].ppTextures = &fonte->pTexture;
        updateDescriptorSet(gRenderer, i, gConjuntoDoHalo, 2, p);
    }
}

inline void soltarImagensDoHalo()
{
    for (RenderTarget*& rt : gHaloRT)
    {
        if (rt != NULL)
        {
            removeRenderTarget(gRenderer, rt);
            rt = NULL;
        }
    }
}

/// False se faltou memoria.
inline bool criarImagensDoHalo(uint32_t largura, uint32_t altura)
{
    for (uint32_t i = 0; i < kDegrausDoHalo; ++i)
    {
        largura = largura > 1u ? largura / 2u : 1u;
        altura = altura > 1u ? altura / 2u : 1u;
        gHaloRT[i] = criarImagemDeLuz(largura, altura, {}, "ForgeMesh halo");
        gEstadoDoHalo[i] = RESOURCE_STATE_RENDER_TARGET;
        if (gHaloRT[i] == NULL)
        {
            return false;
        }
    }
    return true;
}

inline void criarShadersDoHalo()
{
    static constexpr const char* kArquivos[kShadersDoHalo] = { "halo_passa.frag", "halo_desce.frag", "halo_sobe.frag" };
    for (uint32_t i = 0; i < kShadersDoHalo; ++i)
    {
        ShaderLoadDesc shader = {};
        shader.mVert.pFileName = "tom.vert";
        shader.mFrag.pFileName = kArquivos[i];
        addShader(gRenderer, &shader, &gShaderDoHalo[i]);
    }
    DescriptorSetDesc conjunto = SRT_SET_DESC(HaloSrtData, PerFrame, gDesc.frameCount * kPassadasDoHalo, 0);
    addDescriptorSet(gRenderer, &conjunto, &gConjuntoDoHalo);
    gCbDoHalo = criarConstantBuffers(gDesc.frameCount, sizeof(UniformeDoHalo), "ForgeMesh CB halo");
}

inline void criarPipelinesDoHalo()
{
    BlendStateDesc mistura = {};
    mistura.mSrcFactors[0] = BC_SRC_ALPHA;
    mistura.mDstFactors[0] = BC_ONE_MINUS_SRC_ALPHA;
    mistura.mSrcAlphaFactors[0] = BC_ZERO;
    mistura.mDstAlphaFactors[0] = BC_ONE;
    mistura.mBlendModes[0] = BM_ADD;
    mistura.mBlendAlphaModes[0] = BM_ADD;
    mistura.mColorWriteMasks[0] = COLOR_MASK_ALL;
    mistura.mRenderTargetMask = BLEND_STATE_TARGET_0;
    for (uint32_t i = 0; i < kShadersDoHalo; ++i)
    {
        PipelineDesc desc = {};
        PIPELINE_LAYOUT_DESC(desc, NULL, SRT_LAYOUT_DESC(HaloSrtData, PerFrame), NULL, NULL);
        criarPipelineDeTelaCheia(desc, gShaderDoHalo[i], kFormatoDaCena, SAMPLE_COUNT_1, 0,
                                 i == kHaloSobe ? &mistura : NULL, &gPipelineDoHalo[i]);
    }
}

inline void soltarPipelinesDoHalo()
{
    for (Pipeline*& p : gPipelineDoHalo)
    {
        if (p)
        {
            removePipeline(gRenderer, p);
            p = NULL;
        }
    }
}

inline void soltarShadersDoHalo()
{
    if (gCbDoHalo)
    {
        liberarConstantBuffers(gCbDoHalo, gDesc.frameCount);
    }
    if (gConjuntoDoHalo)
    {
        removeDescriptorSet(gRenderer, gConjuntoDoHalo);
        gConjuntoDoHalo = NULL;
    }
    for (Shader*& s : gShaderDoHalo)
    {
        if (s)
        {
            removeShader(gRenderer, s);
            s = NULL;
        }
    }
}

/// Uma passada: le a fonte do conjunto dela, e escreve no degrau.
inline void passarHalo(const uint32_t passada, const uint32_t degrau, const ShaderDoHalo qual)
{
    RenderTarget* alvo = gHaloRT[degrau];
    cmdBindRenderTargets(gCmd, NULL);
    levarPara(alvo, gEstadoDoHalo[degrau], RESOURCE_STATE_RENDER_TARGET);

    BindRenderTargetsDesc bind = {};
    bind.mRenderTargetCount = 1;
    bind.mRenderTargets[0] = { alvo, qual == kHaloSobe ? LOAD_ACTION_LOAD : LOAD_ACTION_DONTCARE };
    cmdBindRenderTargets(gCmd, &bind);
    cmdSetViewport(gCmd, 0.0f, 0.0f, (float)alvo->mWidth, (float)alvo->mHeight, 0.0f, 1.0f);
    cmdSetScissor(gCmd, 0, 0, alvo->mWidth, alvo->mHeight);
    cmdBindPipeline(gCmd, gPipelineDoHalo[qual]);
    cmdBindDescriptorSet(gCmd, gFrameIndex * kPassadasDoHalo + passada, gConjuntoDoHalo);
    cmdDraw(gCmd, 3, 0);

    cmdBindRenderTargets(gCmd, NULL);
    levarPara(alvo, gEstadoDoHalo[degrau], RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

/// Com a cena ja pronta para leitura. Deixa o halo inteiro no primeiro degrau, e nenhum alvo ligado.
inline void espalharHalo(const float exposicao)
{
    forgetempo::placa().comecar(gCmd, forgetempo::Trecho::Halo);
    UniformeDoHalo uniforme = {};
    uniforme.ajuste = float4(exposicao, gHalo.threshold, gHalo.size, 0.0f);
    escreverCb(gCbDoHalo[gFrameIndex], uniforme);

    for (uint32_t i = 0; i < kDegrausDoHalo; ++i)
    {
        passarHalo(i, i, i == 0 ? kHaloPassa : kHaloDesce);
    }
    for (uint32_t i = kDegrausDoHalo; i < kPassadasDoHalo; ++i)
    {
        passarHalo(i, kPassadasDoHalo - 1u - i, kHaloSobe);
    }
    forgetempo::placa().acabar(gCmd, forgetempo::Trecho::Halo);
}

} // namespace detalhe

} // namespace forgemesh
