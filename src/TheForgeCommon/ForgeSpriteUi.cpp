#include "ForgeSpriteUi.h"

#include "ForgeLote.h"

#include <string>

#include "Common_3/Utilities/Interfaces/IFileSystem.h"

// fsl + SRT do sprite (mesmo header dos .fsl — ver Shaders/FSL/sprite.srt.h)
#include "Common_3/Graphics/FSL/defaults.h"
#include "Shaders/FSL/sprite.srt.h"

namespace {

// Vertice do batcher: posicao ja em NDC, UV no atlas e tint RGBA8 —
// R8G8B8A8_UNORM no vertex layout, o input assembler entrega float4 ao
// shader. 20 bytes/vertice, 6 vertices/sprite (2 triangulos, sem indices).
struct SpriteVertex
{
    float2   position;
    float2   uv;
    uint32_t color; // ABGR na memoria = R,G,B,A em bytes little-endian
};

constexpr uint32_t kVertsPerSprite = 6;

bool        gEnabled = false; // desc.atlasPath nulo, ou sem o arquivo => tudo no-op
std::string gAtlasPath;

Renderer*      gRenderer = NULL;
Texture*       gAtlasTexture = NULL;
Sampler*       gSampler = NULL;
Shader*        gShader = NULL;
Pipeline*      gPipeline = NULL;
DescriptorSet* gDescriptorSet = NULL;

forgelote::Lote<SpriteVertex> gLote;

forgesprite::Stats gCurrent = {};
forgesprite::Stats gLastFrame = {};

float gAtlasW = 1.0f;
float gAtlasH = 1.0f;

/// NULL, com log, quando nao ha arquivo ou ele nao e uma textura.
Texture* carregarAtlas(const char* caminho)
{
    // Conferir antes de pedir: em Debug, o loader do The-Forge para num ASSERT
    // quando o arquivo nao existe.
    FileStream arquivo = {};
    if (!fsOpenStreamFromPath(RD_TEXTURES, caminho, FM_READ, &arquivo))
    {
        LOGF(eERROR, "[forgesprite] atlas '%s' nao encontrado em RD_TEXTURES - os sprites ficam desligados", caminho);
        return NULL;
    }
    fsCloseStream(&arquivo);

    Texture*        textura = NULL;
    TextureLoadDesc desc = {};
    desc.pFileName = caminho;
    desc.ppTexture = &textura;
    addResource(&desc, NULL);
    // Quem carrega e outra thread: sem esperar, o tamanho seria lido de um ponteiro
    // que ainda pode estar nulo.
    waitForAllResourceLoads();
    if (textura == NULL)
    {
        LOGF(eERROR, "[forgesprite] atlas '%s' nao carregou - os sprites ficam desligados", caminho);
    }
    return textura;
}

} // namespace

namespace forgesprite {

void init(Renderer* renderer, const SpriteBatcherDesc& desc)
{
    gEnabled = desc.atlasPath != NULL;
    if (!gEnabled)
    {
        return;
    }

    gAtlasPath = desc.atlasPath;
    gAtlasTexture = carregarAtlas(gAtlasPath.c_str());
    if (gAtlasTexture == NULL)
    {
        gEnabled = false;
        return;
    }
    gRenderer = renderer;
    // dimensoes reais do atlas para converter regioes px -> UV
    gAtlasW = (float)gAtlasTexture->mWidth;
    gAtlasH = (float)gAtlasTexture->mHeight;

    SamplerDesc samplerDesc = { FILTER_NEAREST,
                                FILTER_NEAREST,
                                MIPMAP_MODE_NEAREST,
                                ADDRESS_MODE_CLAMP_TO_EDGE,
                                ADDRESS_MODE_CLAMP_TO_EDGE,
                                ADDRESS_MODE_CLAMP_TO_EDGE };
    addSampler(gRenderer, &samplerDesc, &gSampler);

    gLote.iniciar("forgesprite", desc.maxSprites * kVertsPerSprite, desc.frameCount);
}

void exit()
{
    if (!gEnabled)
    {
        return;
    }
    gLote.sair();
    removeResource(gAtlasTexture);
    gAtlasTexture = NULL;
    removeSampler(gRenderer, gSampler);
    gRenderer = NULL;
    gEnabled = false;
}

void load(const ReloadDesc* reloadDesc, TinyImageFormat colorFormat, SampleCount sampleCount, uint32_t sampleQuality)
{
    if (!gEnabled)
    {
        return;
    }

    if (reloadDesc->mType & RELOAD_TYPE_SHADER)
    {
        ShaderLoadDesc shaderDesc = {};
        shaderDesc.mVert.pFileName = "sprite.vert";
        shaderDesc.mFrag.pFileName = "sprite.frag";
        addShader(gRenderer, &shaderDesc, &gShader);

        DescriptorSetDesc setDesc = SRT_SET_DESC(SpriteSrtData, Persistent, 1, 0);
        addDescriptorSet(gRenderer, &setDesc, &gDescriptorSet);
    }

    if (reloadDesc->mType & (RELOAD_TYPE_SHADER | RELOAD_TYPE_RENDERTARGET))
    {
        VertexLayout vertexLayout = {};
        vertexLayout.mBindingCount = 1;
        vertexLayout.mBindings[0].mStride = sizeof(SpriteVertex);
        vertexLayout.mAttribCount = 3;
        vertexLayout.mAttribs[0].mSemantic = SEMANTIC_POSITION;
        vertexLayout.mAttribs[0].mFormat = TinyImageFormat_R32G32_SFLOAT;
        vertexLayout.mAttribs[0].mBinding = 0;
        vertexLayout.mAttribs[0].mLocation = 0;
        vertexLayout.mAttribs[0].mOffset = 0;
        vertexLayout.mAttribs[1].mSemantic = SEMANTIC_TEXCOORD0;
        vertexLayout.mAttribs[1].mFormat = TinyImageFormat_R32G32_SFLOAT;
        vertexLayout.mAttribs[1].mBinding = 0;
        vertexLayout.mAttribs[1].mLocation = 1;
        vertexLayout.mAttribs[1].mOffset = sizeof(float2);
        vertexLayout.mAttribs[2].mSemantic = SEMANTIC_TEXCOORD1;
        vertexLayout.mAttribs[2].mFormat = TinyImageFormat_R8G8B8A8_UNORM;
        vertexLayout.mAttribs[2].mBinding = 0;
        vertexLayout.mAttribs[2].mLocation = 2;
        vertexLayout.mAttribs[2].mOffset = sizeof(float2) * 2;

        PipelineDesc desc = {};
        PIPELINE_LAYOUT_DESC(desc, SRT_LAYOUT_DESC(SpriteSrtData, Persistent), NULL, NULL, NULL);
        forgelote::criarPipeline(gRenderer, desc, gShader, vertexLayout, PRIMITIVE_TOPO_TRI_LIST, colorFormat,
                                 sampleCount, sampleQuality, &gPipeline);
    }

    // escreve textura+sampler no set (apos os adds, como no 01_Transformations)
    DescriptorData params[2] = {};
    params[0].mIndex = SRT_RES_IDX(SpriteSrtData, Persistent, gSpriteTexture);
    params[0].ppTextures = &gAtlasTexture;
    params[1].mIndex = SRT_RES_IDX(SpriteSrtData, Persistent, gSpriteSampler);
    params[1].ppSamplers = &gSampler;
    updateDescriptorSet(gRenderer, 0, gDescriptorSet, TF_ARRAY_COUNT(params), params);
}

void unload(const ReloadDesc* reloadDesc)
{
    if (!gEnabled)
    {
        return;
    }

    if (reloadDesc->mType & (RELOAD_TYPE_SHADER | RELOAD_TYPE_RENDERTARGET))
    {
        forgelote::soltar(gRenderer, gPipeline);
    }
    if (reloadDesc->mType & RELOAD_TYPE_SHADER)
    {
        forgelote::soltar(gRenderer, gShader);
        if (gDescriptorSet)
        {
            removeDescriptorSet(gRenderer, gDescriptorSet);
            gDescriptorSet = NULL;
        }
    }
}

void begin(Cmd* cmd, const float width, const float height, const uint32_t frameIndex)
{
    if (!gEnabled)
    {
        return;
    }

    gLastFrame = gCurrent;
    gLastFrame.dropped = gLote.descartes();
    gCurrent = {};
    gLote.abrir(cmd, width, height, frameIndex);
}

void drawSprite(const SpriteRegion& region, const float x, const float y, const float scale, const uint32_t colorAbgr)
{
    drawSpriteRect(region, x, y, region.w * scale, region.h * scale, colorAbgr);
}

void drawSpriteRect(const SpriteRegion& region, const float x, const float y, const float w, const float h,
                    const uint32_t colorAbgr)
{
    if (!gEnabled)
    {
        return;
    }

    SpriteVertex* v = gLote.reservar(kVertsPerSprite);
    if (v == NULL)
    {
        return;
    }

    const float2 p0 = gLote.paraNdc(x, y);
    const float2 p1 = gLote.paraNdc(x + w, y + h);
    const float  x0 = p0.x, y0 = p0.y;
    const float  x1 = p1.x, y1 = p1.y;

    const float u0 = region.x / gAtlasW;
    const float u1 = (region.x + region.w) / gAtlasW;
    const float v0 = region.y / gAtlasH;
    const float v1 = (region.y + region.h) / gAtlasH;

    v[0] = { { x0, y0 }, { u0, v0 }, colorAbgr };
    v[1] = { { x1, y0 }, { u1, v0 }, colorAbgr };
    v[2] = { { x1, y1 }, { u1, v1 }, colorAbgr };
    v[3] = { { x0, y0 }, { u0, v0 }, colorAbgr };
    v[4] = { { x1, y1 }, { u1, v1 }, colorAbgr };
    v[5] = { { x0, y1 }, { u0, v1 }, colorAbgr };

    ++gCurrent.sprites;
}

void flush()
{
    if (gEnabled && gLote.desenhar(gPipeline, gDescriptorSet))
    {
        ++gCurrent.drawCalls;
    }
}

Stats lastFrameStats()
{
    // O teto e respondido na LEITURA: ver o `forgeline`. **Zero diz que os sprites
    // estao desligados**, por escolha ou por falta do atlas.
    Stats stats = gLastFrame;
    stats.spriteCapacity = gLote.teto() / kVertsPerSprite;
    return stats;
}

} // namespace forgesprite
