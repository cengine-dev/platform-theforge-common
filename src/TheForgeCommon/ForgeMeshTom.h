#pragma once

// ForgeMeshTom — a imagem em que a cena 3D se desenha quando a luz pode passar de 1, e a ida dela
// para a tela (task 43).
//
// Peca INTERNA: quem desenha inclui so o `ForgeMesh.h`. Sem `mesh.hdr` nada disto existe, e a
// cena se desenha direto na tela.

#include "ForgeMeshHalo.h"

#include "Shaders/FSL/tom.srt.h"

namespace forgemesh {

namespace detalhe {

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
        // Sem halo o shader nem o le; o branco so preenche o descritor.
        Texture*       halo = gHaloRT[0] ? gHaloRT[0]->pTexture : gCorPadrao;
        DescriptorData p[3] = {};
        p[0].mIndex = SRT_RES_IDX(TomSrtData, PerFrame, gTom);
        p[0].ppBuffers = &gCbDoTom[i];
        p[1].mIndex = SRT_RES_IDX(TomSrtData, PerFrame, gCena);
        p[1].ppTextures = &gCenaRT->pTexture;
        p[2].mIndex = SRT_RES_IDX(TomSrtData, PerFrame, gHaloPronto);
        p[2].ppTextures = &halo;
        updateDescriptorSet(gRenderer, i, gConjuntoDoTom, 3, p);
    }
    ligarHalo(gCenaRT);
}

inline void soltarCena()
{
    soltarImagensDoHalo();
    if (gCenaRT != NULL)
    {
        removeRenderTarget(gRenderer, gCenaRT);
        gCenaRT = NULL;
    }
}

inline void levarCenaPara(const ResourceState estado)
{
    levarPara(gCenaRT, gEstadoDaCena, estado);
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
    if (gDesc.halo)
    {
        criarShadersDoHalo();
    }
    waitForAllResourceLoads();
    ligarCenaAoTom();
}

/// `tela` e o formato da imagem da tela, e nao o da cena.
inline void criarPipelineDoTom(const TinyImageFormat tela, const SampleCount amostras, const uint32_t qualidade)
{
    PipelineDesc desc = {};
    PIPELINE_LAYOUT_DESC(desc, NULL, SRT_LAYOUT_DESC(TomSrtData, PerFrame), NULL, NULL);
    criarPipelineDeTelaCheia(desc, gShaderDoTom, tela, amostras, qualidade, NULL, &gPipelineDoTom);
    if (gDesc.halo)
    {
        criarPipelinesDoHalo();
    }
}

inline void soltarPipelineDoTom()
{
    soltarPipelinesDoHalo();
    if (gPipelineDoTom)
    {
        removePipeline(gRenderer, gPipelineDoTom);
        gPipelineDoTom = NULL;
    }
}

inline void soltarShaderDoTom()
{
    soltarShadersDoHalo();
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
    // A normal como cor tem de chegar a tela como e: quem a le confere numeros.
    const Tone  tom = gModo.usarMaterial ? gTom : Tone{ .exposure = 1.0f, .knee = 1.0f };
    const float halo = gDesc.halo && gModo.usarMaterial ? gHalo.strength : 0.0f;

    cmdBindRenderTargets(gCmd, NULL);
    levarCenaPara(RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    if (halo > 0.0f)
    {
        espalharHalo(tom.exposure);
    }
    forgetempo::placa().comecar(gCmd, forgetempo::Trecho::Tela);
    forgetrava::placa().trecho("cena para a tela");
    forgeframe::detalhe::ligarAlvos(NULL);

    UniformeDoTom uniforme = {};
    uniforme.ajuste = float4(tom.exposure, tom.knee, halo, 0.0f);
    escreverCb(gCbDoTom[gFrameIndex], uniforme);

    cmdBindPipeline(gCmd, gPipelineDoTom);
    cmdBindDescriptorSet(gCmd, gFrameIndex, gConjuntoDoTom);
    cmdDraw(gCmd, 3, 0);
    forgetempo::placa().acabar(gCmd, forgetempo::Trecho::Tela);
    forgetrava::placa().trecho("textos e linhas");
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

    detalhe::gCenaRT = detalhe::criarImagemDeLuz(largura, altura, { { fundo[0], fundo[1], fundo[2], fundo[3] } }, "ForgeMesh cena");
    detalhe::gEstadoDaCena = RESOURCE_STATE_RENDER_TARGET;
    const bool halo = !detalhe::gDesc.halo || detalhe::criarImagensDoHalo(largura, altura);
    if (detalhe::gCenaRT == NULL || !halo)
    {
        return false;
    }
    detalhe::ligarCenaAoTom();
    return true;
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
