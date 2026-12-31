#pragma once

// ForgeMeshSombra — o mapa de sombra do `forgemesh` (task 32).
//
// Peca INTERNA: quem desenha inclui so o `ForgeMesh.h`.

#include "ForgeMeshRecursos.h"

namespace forgemesh {

namespace detalhe {

/// Com lado zero nao ha mapa, e e pelo NULL dele que o resto sabe.
inline void criarMapaDeSombra(MapaDeSombra& novo, const uint32_t lado, const char* nome)
{
    novo = { .lado = lado };
    if (lado == 0)
    {
        return;
    }
    RenderTargetDesc mapa = {};
    mapa.mWidth = lado;
    mapa.mHeight = lado;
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
    mapa.mDescriptors = DESCRIPTOR_TYPE_TEXTURE;
    mapa.pName = nome;
    addRenderTarget(gRenderer, &mapa, &novo.alvo);
    if (novo.alvo == NULL)
    {
        LOGF(eERROR, "[forgemesh] %s de %u pontos falhou - falta sombra na cena", nome, lado);
    }
}

inline void criarMapasDeSombra()
{
    criarMapaDeSombra(gMapasDeSombra[kPerto], gDesc.shadowMapSize, "ForgeMesh mapa de sombra");
    criarMapaDeSombra(gMapasDeSombra[kLonge], gDesc.farShadowMapSize, "ForgeMesh mapa de sombra de longe");
}

inline void soltarMapasDeSombra()
{
    for (MapaDeSombra& mapa : gMapasDeSombra)
    {
        if (mapa.alvo)
        {
            removeRenderTarget(gRenderer, mapa.alvo);
            mapa.alvo = NULL;
        }
    }
}

[[nodiscard]] inline bool haMapaDeSombra() { return gMapasDeSombra[kPerto].alvo != NULL || gMapasDeSombra[kLonge].alvo != NULL; }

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

/// Troca o alvo do quadro pelo mapa, limpo. O par e o `fecharMapasDeSombra`.
inline void abrirMapaDeSombra(MapaDeSombra& mapa)
{
    cmdBindRenderTargets(gCmd, NULL);
    levarPara(mapa.alvo, mapa.estado, RESOURCE_STATE_DEPTH_WRITE);

    BindRenderTargetsDesc alvo = {};
    alvo.mDepthStencil = { mapa.alvo, LOAD_ACTION_CLEAR };
    cmdBindRenderTargets(gCmd, &alvo);
    cmdSetViewport(gCmd, 0.0f, 0.0f, (float)mapa.lado, (float)mapa.lado, 0.0f, 1.0f);
    cmdSetScissor(gCmd, 0, 0, mapa.lado, mapa.lado);
}

/// Poe os mapas para leitura e volta a cena, se ainda nao estavam assim.
///
/// Chamado tambem no quadro SEM sombra: os mapas ficam ligados ao material.
inline void fecharMapasDeSombra()
{
    bool mudou = false;
    for (MapaDeSombra& mapa : gMapasDeSombra)
    {
        if (mapa.alvo != NULL && mapa.estado != RESOURCE_STATE_SHADER_RESOURCE)
        {
            cmdBindRenderTargets(gCmd, NULL);
            levarPara(mapa.alvo, mapa.estado, RESOURCE_STATE_SHADER_RESOURCE);
            mudou = true;
        }
    }
    if (mudou)
    {
        forgeframe::returnToScene();
    }
}

} // namespace detalhe

} // namespace forgemesh
