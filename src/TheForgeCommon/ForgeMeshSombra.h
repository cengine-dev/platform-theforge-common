#pragma once

// ForgeMeshSombra — o mapa de sombra do `forgemesh` (task 32).
//
// Peca INTERNA: quem desenha inclui so o `ForgeMesh.h`.

#include "ForgeMeshEstado.h"

namespace forgemesh {

namespace detalhe {

/// Sem `shadowMapSize` nao ha mapa, e e pelo NULL dele que o resto sabe.
inline void criarMapaDeSombra()
{
    if (gDesc.shadowMapSize == 0)
    {
        return;
    }
    RenderTargetDesc mapa = {};
    mapa.mWidth = gDesc.shadowMapSize;
    mapa.mHeight = gDesc.shadowMapSize;
    mapa.mDepth = 1;
    mapa.mArraySize = 1;
    mapa.mMipLevels = 1;
    mapa.mSampleCount = SAMPLE_COUNT_1;
    mapa.mFormat = TinyImageFormat_D32_SFLOAT;
    mapa.mClearValue.depth = 1.0f; // Z padrao, como o resto do casco
    // O `addRenderTarget` SOMA o DEPTH_WRITE ao que vier aqui, e escrita
    // com leitura e um estado que nao existe. Quem poe para leitura e a
    // `levarMapaPara`.
    mapa.mStartState = RESOURCE_STATE_DEPTH_WRITE;
    gEstadoDoMapa = RESOURCE_STATE_DEPTH_WRITE;
    mapa.mDescriptors = DESCRIPTOR_TYPE_TEXTURE;
    mapa.pName = "ForgeMesh mapa de sombra";
    addRenderTarget(gRenderer, &mapa, &gMapaDeSombraRT);
    if (gMapaDeSombraRT == NULL)
    {
        LOGF(eERROR, "[forgemesh] mapa de sombra %ux%u falhou - a cena fica sem sombra", mapa.mWidth,
             mapa.mHeight);
    }
}

/// So profundidade, sem cor. O corpo alem do volume e grampeado, e nao recortado,
/// para que um mais alto que a area ainda faca sombra.
///
/// `desc` e a do opaco, por COPIA.
inline void criarPipelineDeSombra(PipelineDesc desc, const uint32_t variante)
{
    GraphicsPipelineDesc& sombra = desc.mGraphicsDesc;
    RasterizerStateDesc   daLuz = *sombra.pRasterizerState;
    daLuz.mSlopeScaledDepthBias = 1.5f;
    daLuz.mDepthClampEnable = true;
    sombra.mRenderTargetCount = 0;
    sombra.pColorFormats = NULL;
    sombra.mSampleCount = SAMPLE_COUNT_1;
    sombra.mSampleQuality = 0;
    sombra.mDepthStencilFormat = TinyImageFormat_D32_SFLOAT;
    sombra.pRasterizerState = &daLuz;
    sombra.pShaderProgram = gShadersDeSombra[variante];
    addPipeline(gRenderer, &desc, &gPipelinesDeSombra[variante]);
}

/// Deixa o mapa de sombra pronto para escrever ou para ler. Nada a fazer se ja esta.
inline void levarMapaPara(const ResourceState estado)
{
    if (gMapaDeSombraRT != NULL && gEstadoDoMapa != estado)
    {
        RenderTargetBarrier barreira = { gMapaDeSombraRT, gEstadoDoMapa, estado };
        cmdResourceBarrier(gCmd, 0, NULL, 0, NULL, 1, &barreira);
        gEstadoDoMapa = estado;
    }
}

/// Troca o alvo do quadro pelo mapa, limpo. O par e o `fecharMapaDeSombra`.
inline void abrirMapaDeSombra()
{
    cmdBindRenderTargets(gCmd, NULL);
    levarMapaPara(RESOURCE_STATE_DEPTH_WRITE);

    BindRenderTargetsDesc alvo = {};
    alvo.mDepthStencil = { gMapaDeSombraRT, LOAD_ACTION_CLEAR };
    cmdBindRenderTargets(gCmd, &alvo);
    cmdSetViewport(gCmd, 0.0f, 0.0f, (float)gDesc.shadowMapSize, (float)gDesc.shadowMapSize, 0.0f, 1.0f);
    cmdSetScissor(gCmd, 0, 0, gDesc.shadowMapSize, gDesc.shadowMapSize);
}

/// Poe o mapa para leitura e volta a cena, se ainda nao estava assim.
///
/// Chamado tambem no quadro SEM sombra: o mapa fica ligado ao material.
inline void fecharMapaDeSombra()
{
    if (gMapaDeSombraRT != NULL && gEstadoDoMapa != RESOURCE_STATE_SHADER_RESOURCE)
    {
        cmdBindRenderTargets(gCmd, NULL);
        levarMapaPara(RESOURCE_STATE_SHADER_RESOURCE);
        forgeframe::returnToScene();
    }
}

} // namespace detalhe

} // namespace forgemesh
