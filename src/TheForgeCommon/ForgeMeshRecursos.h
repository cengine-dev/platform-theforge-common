#pragma once

// ForgeMeshRecursos — buffers, texturas, malhas e materiais do `forgemesh` (task 32).
//
// Peca INTERNA: quem desenha inclui so o `ForgeMesh.h`.

#include "ForgeMeshEstado.h"

namespace forgemesh {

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

/// Muda o uso de uma imagem. O `atual` e de quem a guarda; nada a fazer se ja esta assim.
inline void levarPara(RenderTarget* imagem, ResourceState& atual, const ResourceState estado)
{
    if (imagem != NULL && atual != estado)
    {
        RenderTargetBarrier barreira = { imagem, atual, estado };
        cmdResourceBarrier(gCmd, 0, NULL, 0, NULL, 1, &barreira);
        atual = estado;
    }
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

/// Os objetos do quadro num buffer SO, um trecho por objeto (task 17).
///
/// Ate a 0.30.0 era um buffer por objeto, e o D3D12 da no minimo 64 KB a cada um:
/// mil objetos eram 128 MB para guardar 160 KB.
inline Buffer** criarBuffersDeObjeto(const uint32_t quadros, const uint32_t objetos)
{
    // O descritor de um uniforme so comeca em multiplo disto (256 no D3D12).
    const uint32_t alinhamento = gRenderer->pGpu->mUniformBufferAlignment;
    gPassoDoObjeto = ((uint32_t)sizeof(UniformeDoObjeto) + alinhamento - 1u) / alinhamento * alinhamento;

    Buffer** buffers = (Buffer**)tf_calloc(quadros, sizeof(Buffer*));
    for (uint32_t i = 0; i < quadros; ++i)
    {
        BufferLoadDesc desc = {};
        desc.mDesc.mDescriptors = DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        desc.mDesc.mMemoryUsage = RESOURCE_MEMORY_USAGE_CPU_TO_GPU;
        // Sem o descritor do buffer INTEIRO, que passaria do maximo de um
        // uniforme (64 KB): cada trecho ganha o seu.
        desc.mDesc.mFlags = BUFFER_CREATION_FLAG_PERSISTENT_MAP_BIT | BUFFER_CREATION_FLAG_NO_DESCRIPTOR_VIEW_CREATION;
        desc.mDesc.mSize = (uint64_t)gPassoDoObjeto * (objetos > 0 ? objetos : 1u);
        desc.mDesc.pName = "ForgeMesh objetos";
        desc.ppBuffer = &buffers[i];
        addResource(&desc, NULL);
    }
    return buffers;
}

/// O conjunto PerFrame leva a camera da luz, e cada mapa de sombra tem a sua: com o de longe ha um
/// segundo conjunto por quadro, que so muda nisso.
inline uint32_t quadrosDoConjunto()
{
    return gDesc.frameCount * (gDesc.farShadowMapSize > 0 ? 2u : 1u);
}

/// Quantas matrizes o buffer de juntas tem. Com o skinning desligado sobra UMA:
/// o descritor existe nos dois shaders, e descritor sem recurso nao se liga.
inline uint32_t capacidadeDeJuntas()
{
    return (gDesc.skinning && gDesc.maxJuntas > 0) ? gDesc.maxJuntas : 1u;
}

/// Liga os mapas e o fator de um slot do descriptor set de material.
inline void ligarMaterial(const uint32_t slot, Texture* cor, Texture* normal)
{
    // Sem sombra o shader nem le o mapa; o branco so preenche o descritor.
    Texture* sombras[kMapasDeSombra] = {};
    for (uint32_t i = 0; i < kMapasDeSombra; ++i)
    {
        sombras[i] = gMapasDeSombra[i].alvo ? gMapasDeSombra[i].alvo->pTexture : gCorPadrao;
    }
    DescriptorData recursos[5] = {};
    recursos[0].mIndex = SRT_RES_IDX(MeshSrtData, PerBatch, gMaterial);
    recursos[0].ppBuffers = &gCbDoMaterial[slot];
    recursos[1].mIndex = SRT_RES_IDX(MeshSrtData, PerBatch, gMapaDeCor);
    recursos[1].ppTextures = &cor;
    recursos[2].mIndex = SRT_RES_IDX(MeshSrtData, PerBatch, gMapaDeNormal);
    recursos[2].ppTextures = &normal;
    recursos[3].mIndex = SRT_RES_IDX(MeshSrtData, PerBatch, gMapaDeSombra);
    recursos[3].ppTextures = &sombras[kPerto];
    recursos[4].mIndex = SRT_RES_IDX(MeshSrtData, PerBatch, gMapaDeSombraLonge);
    recursos[4].ppTextures = &sombras[kLonge];
    updateDescriptorSet(gRenderer, slot, gConjuntoDeMaterial, 5, recursos);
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

// --- carga de malha (chamada pela CENA, fora do quadro) ---

namespace detalhe {

/// O tamanho da malha, tirado da copia dos vertices que o carregador le do arquivo.
inline EsferasDaMalha medir(const GeometryData& dados)
{
    const GeometryData::ShadowData& v = *dados.pShadow;
    const auto coluna = [&v](const ShaderSemantic qual) {
        return ColunaDeVertices{ v.pAttributes[qual], v.mVertexStrides[qual], v.mAttributeCount[qual] };
    };
    return medirMalha(coluna(SEMANTIC_POSITION), coluna(SEMANTIC_JOINTS), coluna(SEMANTIC_WEIGHTS), dados.mJointCount);
}

/// **A copia dos vertices na CPU so vive durante a carga** (tasks 11 e 49): mede-se o tamanho da malha
/// e ela e solta. O carregador ja a le de qualquer jeito; a `GEOMETRY_LOAD_FLAG_SHADOWED` so adia a
/// hora de jogar fora.
inline Handle carregarMalha(const char* binPath, const Variante variante)
{
    if (!detalhe::gEnabled)
    {
        return kSemMalha;
    }
    if (!detalhe::gVagasDeMalha.temVaga())
    {
        ++detalhe::gFalhas;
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
    desc.ppGeometryData = &dados;
    desc.pFileName = binPath;
    desc.pVertexLayout = &layout;
    desc.ppGeometry = &geometria;
    desc.mFlags = GEOMETRY_LOAD_FLAG_SHADOWED;
    addResource(&desc, NULL);
    waitForAllResourceLoads();

    if (geometria == NULL)
    {
        ++detalhe::gFalhas;
        LOGF(eERROR, "[forgemesh] '%s' nao carregou", binPath);
        return kSemMalha;
    }
    EsferasDaMalha tamanho = {};
    if (dados != NULL && dados->pShadow != NULL)
    {
        tamanho = medir(*dados);
        removeGeometryShadowData(dados);
    }
    if (variante == kComEsqueleto && (dados == NULL || dados->mJointCount == 0))
    {
        // Sem este aviso os pesos chegariam zerados, todo vertice iria para a
        // origem e a malha sumiria.
        ++detalhe::gFalhas;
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
    detalhe::gNomesDeMalha[vaga] = binPath;
    forgetrava::placa().nomear(geometria->pVertexBuffers[0]->mDx.pResource, binPath);
    forgetrava::placa().nomear(geometria->pIndexBuffer->mDx.pResource, binPath);
    if (variante != kComEsqueleto && dados != NULL)
    {
        removeResource(dados);
        dados = NULL; // e por ele que o resto sabe se a malha dobra
    }
    detalhe::gDadosDeSkin[vaga] = dados;
    if (!std::isfinite(tamanho.repouso.radius) || (dados != NULL && tamanho.porJunta.empty()))
    {
        LOGF(eWARNING, "[forgemesh] '%s': vertices num formato que nao sei medir - ela vai a placa mesmo fora da vista", binPath);
    }
    detalhe::gEsferasDeMalha[vaga] = std::move(tamanho);

    // **O passo, CONFERIDO e nao so registrado.** Ele sai do LAYOUT pedido, e
    // nao do arquivo, entao ele nao detecta o desencontro descrito em
    // `kFormatoEmpacotado` -- mas ele detecta o layout ter mudado sem este
    // cabecalho ser relido, que e a outra metade do mesmo defeito.
    //
    // A pergunta que pega esta classe e sempre *"o que este numero DEVERIA
    // ser?"*, e ela so protege se alguem a fizer.
    if (geometria->mVertexStrides[0] != passoDe(variante))
    {
        ++detalhe::gFalhas;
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
/// Exige `mesh.skinning` na desc. O handle
/// serve tambem ao `draw` comum, que o mostra na pose de repouso.
[[nodiscard]] inline Handle loadSkinnedMesh(const char* binPath)
{
    if (detalhe::gEnabled && !detalhe::gDesc.skinning)
    {
        ++detalhe::gFalhas;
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
        ++detalhe::gFalhas;
        LOGF(eERROR, "[forgemesh] loadMaterial antes do load() do casco - carregue material no onEnter da cena");
        return kSemMaterial;
    }
    if (!detalhe::gVagasDeMaterial.temVaga())
    {
        ++detalhe::gFalhas;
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
            ++detalhe::gFalhas;
            LOGF(eERROR, "[forgemesh] textura '%s' nao carregou - fica o mapa padrao", caminho);
        }
        else
        {
            forgetrava::placa().nomear(textura->mDx.pResource, caminho);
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
                                material.baseColorFactor[2], material.opacity);
    detalhe::gMaterialTransparente[vaga] = material.opacity < 1.0f;
    detalhe::escreverCb(detalhe::gCbDoMaterial[vaga + 1u], uniforme);

    detalhe::ligarMaterial(vaga + 1u, cor ? cor : detalhe::gCorPadrao, normal ? normal : detalhe::gNormalPadrao);

    LOGF(eINFO, "[forgemesh] material %u: cor='%s'%s normal='%s'%s", vaga,
         material.baseColorPath ? material.baseColorPath : "(padrao)", material.baseColorPath && !cor ? " [FALTOU]" : "",
         material.normalPath ? material.normalPath : "(padrao)", material.normalPath && !normal ? " [FALTOU]" : "");
    return h;
}

/// Um material de uma cor so, sem mapas. Abaixo de 1, `opacity` o faz transparente.
[[nodiscard]] inline MaterialHandle loadColor(const float r, const float g, const float b, const float opacity = 1.0f)
{
    return loadMaterial({ .baseColorFactor = { r, g, b }, .opacity = opacity });
}

/// Libera uma malha.
///
/// Sem ela, um jogo com fases acumula memoria de video ate o fim. Quem troca de fase
/// chega aqui pelo `PacoteDeRecursos`.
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

} // namespace forgemesh
