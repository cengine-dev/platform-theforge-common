#pragma once

// ForgeMeshTom — a imagem em que a cena 3D se desenha quando a luz pode passar de 1, e a ida dela
// para a tela (task 43).
//
// Peca INTERNA: quem desenha inclui so o `ForgeMesh.h`. Sem `mesh.hdr` nada disto existe, e a
// cena se desenha direto na tela.

#include "ForgeMeshRecursos.h"
#include "RelogioDaPlaca.h"

#include "Shaders/FSL/tom.srt.h"

namespace forgemesh {

namespace detalhe {

/// 16 bits por canal. O de 11 pesa metade, e tem menos passos que a tela nos tons claros.
inline constexpr TinyImageFormat kFormatoDaCena = TinyImageFormat_R16G16B16A16_SFLOAT;

inline RenderTarget*  gCenaRT = NULL;
inline ResourceState  gEstadoDaCena = RESOURCE_STATE_RENDER_TARGET;
inline Shader*        gShaderDoTom = NULL;
inline Pipeline*      gPipelineDoTom = NULL;
inline DescriptorSet* gConjuntoDoTom = NULL; // frameCount
inline Buffer**       gCbDoTom = NULL;       // frameCount

/// A imagem e recriada com a janela, e o conjunto e criado no `load`: quem vier depois liga.
inline void ligarCenaAoTom()
{
    if (gConjuntoDoTom == NULL || gCenaRT == NULL)
    {
        return;
    }
    for (uint32_t i = 0; i < gDesc.frameCount; ++i)
    {
        DescriptorData p[2] = {};
        p[0].mIndex = SRT_RES_IDX(TomSrtData, PerFrame, gTom);
        p[0].ppBuffers = &gCbDoTom[i];
        p[1].mIndex = SRT_RES_IDX(TomSrtData, PerFrame, gCena);
        p[1].ppTextures = &gCenaRT->pTexture;
        updateDescriptorSet(gRenderer, i, gConjuntoDoTom, 2, p);
    }
}

inline void soltarCena()
{
    if (gCenaRT != NULL)
    {
        removeRenderTarget(gRenderer, gCenaRT);
        gCenaRT = NULL;
    }
}

inline void levarCenaPara(const ResourceState estado)
{
    if (gEstadoDaCena != estado)
    {
        RenderTargetBarrier barreira = { gCenaRT, gEstadoDaCena, estado };
        cmdResourceBarrier(gCmd, 0, NULL, 0, NULL, 1, &barreira);
        gEstadoDaCena = estado;
    }
}

inline void criarShaderDoTom()
{
    ShaderLoadDesc shader = {};
    shader.mVert.pFileName = "tom.vert";
    shader.mFrag.pFileName = "tom.frag";
    addShader(gRenderer, &shader, &gShaderDoTom);

    DescriptorSetDesc conjunto = SRT_SET_DESC(TomSrtData, PerFrame, gDesc.frameCount, 0);
    addDescriptorSet(gRenderer, &conjunto, &gConjuntoDoTom);
    gCbDoTom = criarConstantBuffers(gDesc.frameCount, sizeof(UniformeDoTom), "ForgeMesh CB tom");
    waitForAllResourceLoads();
    ligarCenaAoTom();
}

/// `tela` e o formato da imagem da tela, e nao o da cena.
inline void criarPipelineDoTom(TinyImageFormat tela, const SampleCount amostras, const uint32_t qualidade)
{
    RasterizerStateDesc rasterizador = {};
    rasterizador.mCullMode = CULL_MODE_NONE;

    PipelineDesc desc = {};
    desc.mType = PIPELINE_TYPE_GRAPHICS;
    PIPELINE_LAYOUT_DESC(desc, NULL, SRT_LAYOUT_DESC(TomSrtData, PerFrame), NULL, NULL);
    GraphicsPipelineDesc& g = desc.mGraphicsDesc;
    g.mPrimitiveTopo = PRIMITIVE_TOPO_TRI_LIST;
    g.mRenderTargetCount = 1;
    g.pColorFormats = &tela;
    g.mSampleCount = amostras;
    g.mSampleQuality = qualidade;
    g.mDepthStencilFormat = TinyImageFormat_UNDEFINED;
    g.pRasterizerState = &rasterizador;
    g.pShaderProgram = gShaderDoTom;
    addPipeline(gRenderer, &desc, &gPipelineDoTom);
}

inline void soltarPipelineDoTom()
{
    if (gPipelineDoTom)
    {
        removePipeline(gRenderer, gPipelineDoTom);
        gPipelineDoTom = NULL;
    }
}

inline void soltarShaderDoTom()
{
    if (gCbDoTom)
    {
        liberarConstantBuffers(gCbDoTom, gDesc.frameCount);
    }
    if (gConjuntoDoTom)
    {
        removeDescriptorSet(gRenderer, gConjuntoDoTom);
        gConjuntoDoTom = NULL;
    }
    if (gShaderDoTom)
    {
        removeShader(gRenderer, gShaderDoTom);
        gShaderDoTom = NULL;
    }
}

/// O `forgeframe` chama isto uma vez por quadro, com a tela ja escolhida como alvo: depois da
/// ultima malha e antes do primeiro texto, que por isso nao passa pela curva.
inline void levarParaATela()
{
    forgetempo::placa().comecar(gCmd, forgetempo::Trecho::Tela);
    cmdBindRenderTargets(gCmd, NULL);
    levarCenaPara(RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    forgeframe::detalhe::ligarAlvos(NULL);

    // A normal como cor tem de chegar a tela como e: quem a le confere numeros.
    const Tone    tom = gModo.usarMaterial ? gTom : Tone{ .exposure = 1.0f, .knee = 1.0f };
    UniformeDoTom uniforme = {};
    uniforme.ajuste = float4(tom.exposure, tom.knee, 0.0f, 0.0f);
    escreverCb(gCbDoTom[gFrameIndex], uniforme);

    cmdBindPipeline(gCmd, gPipelineDoTom);
    cmdBindDescriptorSet(gCmd, gFrameIndex, gConjuntoDoTom);
    cmdDraw(gCmd, 3, 0);
    forgetempo::placa().acabar(gCmd, forgetempo::Trecho::Tela);
}

} // namespace detalhe

/// Cria a imagem da cena no tamanho da janela, ou a refaz. Chamado pelo casco, com a placa parada.
/// Sem `mesh.hdr`, nada a fazer. False se faltou memoria.
inline bool resizeScene(const uint32_t largura, const uint32_t altura, const float (&fundo)[4])
{
    if (!detalhe::gEnabled || !detalhe::gDesc.hdr)
    {
        return true;
    }
    detalhe::soltarCena();

    RenderTargetDesc cena = {};
    cena.mWidth = largura;
    cena.mHeight = altura;
    cena.mDepth = 1;
    cena.mArraySize = 1;
    cena.mMipLevels = 1;
    cena.mSampleCount = SAMPLE_COUNT_1;
    cena.mFormat = detalhe::kFormatoDaCena;
    cena.mClearValue = { { fundo[0], fundo[1], fundo[2], fundo[3] } };
    cena.mStartState = RESOURCE_STATE_RENDER_TARGET;
    cena.mDescriptors = DESCRIPTOR_TYPE_TEXTURE;
    cena.pName = "ForgeMesh cena";
    addRenderTarget(detalhe::gRenderer, &cena, &detalhe::gCenaRT);
    detalhe::gEstadoDaCena = RESOURCE_STATE_RENDER_TARGET;
    detalhe::ligarCenaAoTom();
    return detalhe::gCenaRT != NULL;
}

/// O alvo da cena neste quadro, pronto para receber desenho. NULL sem `mesh.hdr`.
inline RenderTarget* openScene(Cmd* cmd)
{
    if (!detalhe::gEnabled || detalhe::gCenaRT == NULL)
    {
        return NULL;
    }
    detalhe::gCmd = cmd;
    detalhe::levarCenaPara(RESOURCE_STATE_RENDER_TARGET);
    return detalhe::gCenaRT;
}

} // namespace forgemesh
