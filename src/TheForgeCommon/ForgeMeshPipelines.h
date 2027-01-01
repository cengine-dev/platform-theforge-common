#pragma once

// ForgeMeshPipelines — shaders, conjuntos e pipelines do `forgemesh`: o `load` e o `unload`
// (task 32).
//
// Peca INTERNA: quem desenha inclui so o `ForgeMesh.h`.

#include "ForgeMeshRecursos.h"
#include "ForgeMeshSombra.h"
#include "ForgeMeshTom.h"

namespace forgemesh {

namespace detalhe {

inline void criarShaders()
{
    ShaderLoadDesc shaderDesc = {};
    shaderDesc.mVert.pFileName = "mesh.vert";
    shaderDesc.mFrag.pFileName = "mesh.frag";
    addShader(gRenderer, &shaderDesc, &gShaders[kSimples]);
    if (gDesc.skinning)
    {
        shaderDesc.mVert.pFileName = "mesh_skin.vert"; // o fragment e o mesmo
        addShader(gRenderer, &shaderDesc, &gShaders[kComEsqueleto]);
    }
    if (gDesc.shadowMapSize > 0 || gDesc.farShadowMapSize > 0)
    {
        ShaderLoadDesc sombraDesc = {};
        sombraDesc.mVert.pFileName = "mesh_sombra.vert";
        sombraDesc.mFrag.pFileName = "mesh_sombra.frag"; // so a profundidade se grava, mas sem ele a placa travava (task 50)
        addShader(gRenderer, &sombraDesc, &gShadersDeSombra[kSimples]);
        if (gDesc.skinning)
        {
            sombraDesc.mVert.pFileName = "mesh_skin_sombra.vert";
            addShader(gRenderer, &sombraDesc, &gShadersDeSombra[kComEsqueleto]);
        }
    }
}

/// PerFrame: camera, luz, os objetos e as juntas de todos os corpos.
inline void criarConjuntoDoQuadro()
{
    // Um por quadro em voo, ou dois com o mapa de sombra de longe: ver `quadrosDoConjunto`.
    //
    // Eram `frameCount x maxInstances` ate a 0.22.1, porque a camera e a luz
    // viajavam dentro do buffer de cada objeto. Com o default sao 2 em vez
    // de 128.
    DescriptorSetDesc quadroDesc = SRT_SET_DESC(MeshSrtData, PerFrame, quadrosDoConjunto(), 0);
    addDescriptorSet(gRenderer, &quadroDesc, &gConjuntoDoQuadro);
    gCbDoQuadro =
        criarConstantBuffers(quadrosDoConjunto(), sizeof(UniformeDoQuadro), "ForgeMesh CB quadro");

    gBufDeJuntas = criarBuffersDoQuadro(DESCRIPTOR_TYPE_BUFFER, capacidadeDeJuntas() * 4u, sizeof(vec4), "ForgeMesh juntas");
    gBufDeObjetos = criarBuffersDoQuadro(DESCRIPTOR_TYPE_BUFFER, capacidadeDeObjetos(), sizeof(DadosDoObjeto), "ForgeMesh objetos");
    // Cada corpo aparece no maximo uma vez em cada mapa de sombra, e uma na tela.
    gBufDaOrdem = criarBuffersDoQuadro(DESCRIPTOR_TYPE_VERTEX_BUFFER, capacidadeDeObjetos() * (kMapasDeSombra + 1u), sizeof(uint32_t), "ForgeMesh ordem");
    waitForAllResourceLoads();

    for (uint32_t i = 0; i < quadrosDoConjunto(); ++i)
    {
        DescriptorData p[3] = {};
        p[0].mIndex = SRT_RES_IDX(MeshSrtData, PerFrame, gQuadro);
        p[0].ppBuffers = &gCbDoQuadro[i];
        p[1].mIndex = SRT_RES_IDX(MeshSrtData, PerFrame, gJuntas);
        p[1].ppBuffers = &gBufDeJuntas[i % gDesc.frameCount];
        p[2].mIndex = SRT_RES_IDX(MeshSrtData, PerFrame, gObjetos);
        p[2].ppBuffers = &gBufDeObjetos[i % gDesc.frameCount];
        updateDescriptorSet(gRenderer, i, gConjuntoDoQuadro, 3, p);
    }
}

/// PerBatch: os materiais (task 12). `+1` porque o slot 0 e o padrao.
inline void criarConjuntoDosMateriais()
{
    const uint32_t materiais = gDesc.maxMaterials + 1u;

    DescriptorSetDesc materialDesc = SRT_SET_DESC(MeshSrtData, PerBatch, materiais, 0);
    addDescriptorSet(gRenderer, &materialDesc, &gConjuntoDeMaterial);
    gCbDoMaterial =
        criarConstantBuffers(materiais, sizeof(UniformeDoMaterial), "ForgeMesh CB material");
    waitForAllResourceLoads();

    // Branco 1x1 e normal plana 1x1. A normal plana e `(0,0,1)` codificada
    // no swizzle `{x,x,x,y}` da `-pt --normalmap`: X e Y no meio da faixa
    // (128) e Z reconstruido como 1.
    gCorPadrao = criarTextura1x1(255, 255, 255, 255, "ForgeMesh cor padrao");
    gNormalPadrao = criarTextura1x1(128, 128, 128, 128, "ForgeMesh normal padrao");
    // O material PADRAO: fator branco, mapas neutros.
    UniformeDoMaterial padrao = {};
    padrao.baseColor = float4(1.0f, 1.0f, 1.0f, 1.0f);
    escreverCb(gCbDoMaterial[0], padrao);
    ligarMaterial(0, gCorPadrao, gNormalPadrao);

    // Os materiais que ja tinham sido carregados voltam a ser ligados: o
    // `load` roda de novo em reload de shader, e o descriptor set e novo.
    //
    // **O fallback para os padroes tem de estar AQUI tambem.** Um material
    // sem mapa guarda `NULL` em `gTexturas` (e o caso legitimo do "so
    // fator"), e ligar `NULL` no descriptor set nao e o mesmo que ligar o
    // padrao. A primeira versao deste laco nao fazia o fallback: era codigo
    // errado que nunca tinha rodado, porque hoje o `load` acontece antes de
    // qualquer `loadMaterial` e o laco fica vazio.
    for (uint32_t i = 0; i < gVagasDeMaterial.capacidade(); ++i)
    {
        Texture* cor = gTexturas[i * 2u];
        Texture* normal = gTexturas[i * 2u + 1u];
        ligarMaterial(i + 1u, cor ? cor : gCorPadrao, normal ? normal : gNormalPadrao);
    }
}

/// O transparente: mistura, e nao escreve profundidade. Se escrevesse, um vidro
/// esconderia o que fosse desenhado atras dele.
///
/// `desc` e a do opaco, por COPIA: o que muda aqui nao volta para ela.
inline void criarPipelineTransparente(PipelineDesc desc, const uint32_t variante)
{
    BlendStateDesc blend = forgemistura::porCima();
    DepthStateDesc soLeitura = *desc.mGraphicsDesc.pDepthState;
    soLeitura.mDepthWrite = false;
    desc.mGraphicsDesc.pBlendState = &blend;
    desc.mGraphicsDesc.pDepthState = &soLeitura;
    addPipeline(gRenderer, &desc, &gTransparentes[variante]);
}

inline void criarPipelines(const forgeframe::Target& alvo)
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
    // Os conjuntos, cada um na sua cadencia (task 18). O primeiro
    // argumento (`Persistent`) segue NULL: o modulo nao tem recurso que
    // viva o programa inteiro.
    PIPELINE_LAYOUT_DESC(desc, NULL, SRT_LAYOUT_DESC(MeshSrtData, PerFrame),
                         SRT_LAYOUT_DESC(MeshSrtData, PerBatch),
                         NULL);
    GraphicsPipelineDesc& grafico = desc.mGraphicsDesc;
    grafico.mPrimitiveTopo = PRIMITIVE_TOPO_TRI_LIST;
    grafico.mRenderTargetCount = 1;
    grafico.pColorFormats = (TinyImageFormat*)&alvo.colorFormat;
    grafico.mSampleCount = alvo.sampleCount;
    grafico.mSampleQuality = alvo.sampleQuality;
    grafico.mDepthStencilFormat = alvo.depthFormat;
    grafico.pRasterizerState = &rasterizador;
    grafico.pDepthState = &profundidade;
    for (uint32_t v = 0; v < kVariantes; ++v)
    {
        if (gShaders[v] == NULL)
        {
            continue; // skinning desligado
        }
        // Sem `const`: o `GraphicsPipelineDesc::pVertexLayout` e um ponteiro
        // NAO-const, ao contrario do da carga.
        VertexLayout layout = layoutDoPipeline(v);
        grafico.pVertexLayout = &layout;
        grafico.pShaderProgram = gShaders[v];
        addPipeline(gRenderer, &desc, &gPipelines[v]);
        criarPipelineTransparente(desc, v);
        if (haMapaDeSombra())
        {
            criarPipelineDeSombra(desc, v);
        }
    }
}

} // namespace detalhe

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

    if (reloadDesc->mType & RELOAD_TYPE_SHADER)
    {
        detalhe::criarShaders();
        detalhe::criarMapasDeSombra(); // antes dos materiais, que o ligam
        detalhe::criarConjuntoDoQuadro();
        detalhe::criarConjuntoDosMateriais();
        if (detalhe::gDesc.hdr)
        {
            detalhe::criarShaderDoTom();
        }
    }
    // Onde as malhas se desenham: a imagem da cena, ou a tela.
    const TinyImageFormat daCena = detalhe::gDesc.hdr ? detalhe::formatoDaCena() : colorFormat;
    if (reloadDesc->mType & (RELOAD_TYPE_SHADER | RELOAD_TYPE_RENDERTARGET))
    {
        if (detalhe::gDesc.hdr)
        {
            detalhe::criarPipelineDoTom(colorFormat, sampleCount, sampleQuality);
        }
        detalhe::criarPipelines({ .colorFormat = daCena,
                                  .depthFormat = depthFormat,
                                  .sampleCount = sampleCount,
                                  .sampleQuality = sampleQuality });
    }
    forgebillboard::carregar(detalhe::gRenderer, reloadDesc, daCena, sampleCount, sampleQuality, depthFormat);
}

inline void unload(const ReloadDesc* reloadDesc)
{
    if (!detalhe::gEnabled)
    {
        return;
    }

    if (reloadDesc->mType & (RELOAD_TYPE_SHADER | RELOAD_TYPE_RENDERTARGET))
    {
        detalhe::soltarPipelineDoTom();
        for (auto* grupo : { &detalhe::gPipelines, &detalhe::gTransparentes, &detalhe::gPipelinesDeSombra })
        {
            for (Pipeline*& pipeline : *grupo)
            {
                if (pipeline)
                {
                    removePipeline(detalhe::gRenderer, pipeline);
                    pipeline = NULL;
                }
            }
        }
    }
    forgebillboard::descarregar(detalhe::gRenderer, reloadDesc);

    if (reloadDesc->mType & RELOAD_TYPE_SHADER)
    {
        detalhe::soltarShaderDoTom();
        detalhe::liberarConstantBuffers(detalhe::gCbDoQuadro, detalhe::quadrosDoConjunto());
        detalhe::liberarConstantBuffers(detalhe::gBufDeJuntas, detalhe::gDesc.frameCount);
        detalhe::liberarConstantBuffers(detalhe::gBufDeObjetos, detalhe::gDesc.frameCount);
        detalhe::liberarConstantBuffers(detalhe::gBufDaOrdem, detalhe::gDesc.frameCount);
        detalhe::liberarConstantBuffers(detalhe::gCbDoMaterial, detalhe::gDesc.maxMaterials + 1u);

        for (DescriptorSet** conjunto : { &detalhe::gConjuntoDoQuadro, &detalhe::gConjuntoDeMaterial })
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
        for (auto* grupo : { &detalhe::gShaders, &detalhe::gShadersDeSombra })
        {
            for (Shader*& shader : *grupo)
            {
                if (shader)
                {
                    removeShader(detalhe::gRenderer, shader);
                    shader = NULL;
                }
            }
        }
        detalhe::soltarMapasDeSombra();
    }
}

} // namespace forgemesh
