#pragma once

// ForgeMeshPipelines — shaders, conjuntos e pipelines do `forgemesh`: o `load` e o `unload`
// (task 32).
//
// Peca INTERNA: quem desenha inclui so o `ForgeMesh.h`.

#include "ForgeMeshRecursos.h"

namespace forgemesh {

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
        if (detalhe::gDesc.shadowMapSize > 0)
        {
            ShaderLoadDesc sombraDesc = {}; // sem fragment: so a profundidade
            sombraDesc.mVert.pFileName = "mesh_sombra.vert";
            addShader(detalhe::gRenderer, &sombraDesc, &detalhe::gShadersDeSombra[kSimples]);
            if (detalhe::gDesc.skinning)
            {
                sombraDesc.mVert.pFileName = "mesh_skin_sombra.vert";
                addShader(detalhe::gRenderer, &sombraDesc, &detalhe::gShadersDeSombra[kComEsqueleto]);
            }

            RenderTargetDesc mapa = {};
            mapa.mWidth = detalhe::gDesc.shadowMapSize;
            mapa.mHeight = detalhe::gDesc.shadowMapSize;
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
            detalhe::gEstadoDoMapa = RESOURCE_STATE_DEPTH_WRITE;
            mapa.mDescriptors = DESCRIPTOR_TYPE_TEXTURE;
            mapa.pName = "ForgeMesh mapa de sombra";
            addRenderTarget(detalhe::gRenderer, &mapa, &detalhe::gMapaDeSombraRT);
            if (detalhe::gMapaDeSombraRT == NULL)
            {
                LOGF(eERROR, "[forgemesh] mapa de sombra %ux%u falhou - a cena fica sem sombra", mapa.mWidth,
                     mapa.mHeight);
            }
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
        detalhe::gCbDoObjeto = detalhe::criarBuffersDeObjeto(quadros, detalhe::gDesc.maxInstances);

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
            DescriptorDataRange trecho = {};
            trecho.mOffset = (i % detalhe::gDesc.maxInstances) * detalhe::gPassoDoObjeto;
            trecho.mSize = (uint32_t)sizeof(UniformeDoObjeto);
            DescriptorData p = {};
            p.mIndex = SRT_RES_IDX(MeshSrtData, PerDraw, gObjeto);
            p.ppBuffers = &detalhe::gCbDoObjeto[i / detalhe::gDesc.maxInstances];
            p.pRanges = &trecho;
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

            // O transparente: mistura, e nao escreve profundidade. Se
            // escrevesse, um vidro esconderia o que fosse desenhado atras dele.
            BlendStateDesc blend = {};
            blend.mSrcFactors[0] = BC_SRC_ALPHA;
            blend.mDstFactors[0] = BC_ONE_MINUS_SRC_ALPHA;
            blend.mSrcAlphaFactors[0] = BC_ZERO;
            blend.mDstAlphaFactors[0] = BC_ONE;
            blend.mBlendModes[0] = BM_ADD;
            blend.mBlendAlphaModes[0] = BM_ADD;
            blend.mColorWriteMasks[0] = COLOR_MASK_ALL;
            blend.mRenderTargetMask = BLEND_STATE_TARGET_0;
            DepthStateDesc soLeitura = profundidade;
            soLeitura.mDepthWrite = false;
            grafico.pBlendState = &blend;
            grafico.pDepthState = &soLeitura;
            addPipeline(detalhe::gRenderer, &desc, &detalhe::gTransparentes[v]);
            grafico.pBlendState = NULL;
            grafico.pDepthState = &profundidade;

            if (detalhe::gMapaDeSombraRT == NULL)
            {
                continue;
            }
            // A sombra: sem cor. O corpo alem do volume e grampeado, e nao
            // recortado, para que um mais alto que a area ainda faca sombra.
            RasterizerStateDesc daLuz = rasterizador;
            daLuz.mSlopeScaledDepthBias = 1.5f;
            daLuz.mDepthClampEnable = true;
            PipelineDesc sombraDesc = desc;
            GraphicsPipelineDesc& sombra = sombraDesc.mGraphicsDesc;
            sombra.mRenderTargetCount = 0;
            sombra.pColorFormats = NULL;
            sombra.mSampleCount = SAMPLE_COUNT_1;
            sombra.mSampleQuality = 0;
            sombra.mDepthStencilFormat = TinyImageFormat_D32_SFLOAT;
            sombra.pRasterizerState = &daLuz;
            sombra.pShaderProgram = detalhe::gShadersDeSombra[v];
            addPipeline(detalhe::gRenderer, &sombraDesc, &detalhe::gPipelinesDeSombra[v]);
        }
    }

    forgebillboard::carregar(detalhe::gRenderer, reloadDesc, colorFormat, sampleCount, sampleQuality, depthFormat);
}

inline void unload(const ReloadDesc* reloadDesc)
{
    if (!detalhe::gEnabled)
    {
        return;
    }

    if (reloadDesc->mType & (RELOAD_TYPE_SHADER | RELOAD_TYPE_RENDERTARGET))
    {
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
        detalhe::liberarConstantBuffers(detalhe::gCbDoQuadro, detalhe::gDesc.frameCount);
        detalhe::liberarConstantBuffers(detalhe::gBufDeJuntas, detalhe::gDesc.frameCount);
        detalhe::liberarConstantBuffers(detalhe::gCbDoObjeto, detalhe::gDesc.frameCount);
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
        if (detalhe::gMapaDeSombraRT)
        {
            removeRenderTarget(detalhe::gRenderer, detalhe::gMapaDeSombraRT);
            detalhe::gMapaDeSombraRT = NULL;
        }
    }
}

} // namespace forgemesh
