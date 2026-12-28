#include "ForgeLineUi.h"

#include "ForgeLote.h"

#include "Common_3/Graphics/FSL/defaults.h"

namespace {

// Vertice do batcher: posicao ja em NDC e cor RGBA8 (R8G8B8A8_UNORM no vertex
// layout; o input assembler entrega float4 ao shader). 12 bytes/vertice, 2
// vertices por segmento — sem textura, sem UV: e a economia de desenhar a linha.
struct LineVertex
{
    float2   position;
    uint32_t color; // ABGR na memoria = R,G,B,A em bytes little-endian
};

constexpr uint32_t kVertsPerLine = 2;
constexpr uint32_t kVertsPerTriangle = 3;
constexpr uint32_t kVertsPerRect = 6;

bool gEnabled = false;

Renderer* gRenderer = NULL;
Shader*   gShader = NULL;
Pipeline* gPipeline = NULL;
Pipeline* gTrianglePipeline = NULL;

forgelote::Lote<LineVertex> gLote;

// **O lote pendente e de UMA topologia so.** Ele nao pode ser desenhado por dois
// pipelines, entao trocar de forma esvazia o que estava acumulado.
bool gPendingIsTriangle = false;

forgeline::Stats gCurrent = {};
forgeline::Stats gLastFrame = {};

LineVertex* reservar(const uint32_t quantos, const bool triangulo)
{
    if (triangulo != gPendingIsTriangle && gLote.pendentes() > 0)
    {
        forgeline::flush();
    }
    gPendingIsTriangle = triangulo;

    LineVertex* v = gLote.reservar(quantos);
    if (v != NULL)
    {
        gCurrent.vertices += quantos;
    }
    return v;
}

LineVertex vertice(const forgeline::Point p, const uint32_t cor) { return { gLote.paraNdc(p.x, p.y), cor }; }

} // namespace

namespace forgeline {

void init(Renderer* renderer, const LineBatcherDesc& desc)
{
    gEnabled = desc.enabled;
    if (!gEnabled)
    {
        return;
    }

    gRenderer = renderer;
    gLote.iniciar("forgeline", desc.maxLines * kVertsPerLine, desc.frameCount);
}

void exit()
{
    if (!gEnabled)
    {
        return;
    }

    gLote.sair();
    gRenderer = NULL;
    gEnabled = false;
}

void load(const ReloadDesc* reloadDesc, const TinyImageFormat colorFormat, const SampleCount sampleCount,
          const uint32_t sampleQuality)
{
    if (!gEnabled)
    {
        return;
    }

    if (reloadDesc->mType & RELOAD_TYPE_SHADER)
    {
        ShaderLoadDesc shaderDesc = {};
        shaderDesc.mVert.pFileName = "line.vert";
        shaderDesc.mFrag.pFileName = "line.frag";
        addShader(gRenderer, &shaderDesc, &gShader);
    }

    if (reloadDesc->mType & (RELOAD_TYPE_SHADER | RELOAD_TYPE_RENDERTARGET))
    {
        VertexLayout vertexLayout = {};
        vertexLayout.mBindingCount = 1;
        vertexLayout.mBindings[0].mStride = sizeof(LineVertex);
        vertexLayout.mAttribCount = 2;
        vertexLayout.mAttribs[0].mSemantic = SEMANTIC_POSITION;
        vertexLayout.mAttribs[0].mFormat = TinyImageFormat_R32G32_SFLOAT;
        vertexLayout.mAttribs[0].mBinding = 0;
        vertexLayout.mAttribs[0].mLocation = 0;
        vertexLayout.mAttribs[0].mOffset = 0;
        vertexLayout.mAttribs[1].mSemantic = SEMANTIC_TEXCOORD0;
        vertexLayout.mAttribs[1].mFormat = TinyImageFormat_R8G8B8A8_UNORM;
        vertexLayout.mAttribs[1].mBinding = 0;
        vertexLayout.mAttribs[1].mLocation = 1;
        vertexLayout.mAttribs[1].mOffset = sizeof(float2);

        PipelineDesc desc = {};
        // Sem SRT: o shader nao le recurso nenhum (a cor vem no vertice).
        PIPELINE_LAYOUT_DESC(desc, NULL, NULL, NULL, NULL);
        forgelote::criarPipeline(gRenderer, desc, gShader, vertexLayout, PRIMITIVE_TOPO_LINE_LIST, colorFormat,
                                 sampleCount, sampleQuality, &gPipeline);
        // O irmao de triangulo: tudo igual, menos a topologia.
        forgelote::criarPipeline(gRenderer, desc, gShader, vertexLayout, PRIMITIVE_TOPO_TRI_LIST, colorFormat,
                                 sampleCount, sampleQuality, &gTrianglePipeline);
    }
}

void unload(const ReloadDesc* reloadDesc)
{
    if (!gEnabled)
    {
        return;
    }

    if (reloadDesc->mType & (RELOAD_TYPE_SHADER | RELOAD_TYPE_RENDERTARGET))
    {
        forgelote::soltar(gRenderer, gTrianglePipeline);
        forgelote::soltar(gRenderer, gPipeline);
    }
    if (reloadDesc->mType & RELOAD_TYPE_SHADER)
    {
        forgelote::soltar(gRenderer, gShader);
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

    gPendingIsTriangle = false;
    gLote.abrir(cmd, width, height, frameIndex);
}

void drawLine(const Point from, const Point to, const uint32_t colorAbgr)
{
    if (!gEnabled)
    {
        return;
    }
    if (LineVertex* v = reservar(kVertsPerLine, false))
    {
        v[0] = vertice(from, colorAbgr);
        v[1] = vertice(to, colorAbgr);
        ++gCurrent.lines;
    }
}

void drawPolyline(const Point* points, const uint32_t count, const bool closed, const uint32_t colorAbgr)
{
    if (!gEnabled || points == NULL || count < 2)
    {
        return;
    }

    for (uint32_t i = 0; i + 1 < count; ++i)
    {
        drawLine(points[i], points[i + 1], colorAbgr);
    }

    if (closed)
    {
        drawLine(points[count - 1], points[0], colorAbgr);
    }
}

void drawTriangle(const Point a, const Point b, const Point c, const uint32_t colorAbgr)
{
    drawTriangle(a, b, c, colorAbgr, colorAbgr, colorAbgr);
}

void drawTriangle(const Point a, const Point b, const Point c, const uint32_t colorA, const uint32_t colorB,
                  const uint32_t colorC)
{
    if (!gEnabled)
    {
        return;
    }
    if (LineVertex* v = reservar(kVertsPerTriangle, true))
    {
        v[0] = vertice(a, colorA);
        v[1] = vertice(b, colorB);
        v[2] = vertice(c, colorC);
        ++gCurrent.triangles;
    }
}

void drawRect(const Point corner, const float width, const float height, const uint32_t colorAbgr)
{
    if (!gEnabled)
    {
        return;
    }
    // Os seis de uma vez: ou cabe o retangulo, ou nada. Metade seria um triangulo solto.
    if (LineVertex* v = reservar(kVertsPerRect, true))
    {
        const Point outro = { corner.x + width, corner.y + height };
        v[0] = v[3] = vertice(corner, colorAbgr);
        v[1] = vertice({ outro.x, corner.y }, colorAbgr);
        v[2] = v[4] = vertice(outro, colorAbgr);
        v[5] = vertice({ corner.x, outro.y }, colorAbgr);
        gCurrent.triangles += 2;
    }
}

void flush()
{
    if (gEnabled && gLote.desenhar(gPendingIsTriangle ? gTrianglePipeline : gPipeline))
    {
        ++gCurrent.drawCalls;
    }
}

Stats lastFrameStats()
{
    // O teto e respondido na LEITURA: ele nao muda, e assim o primeiro quadro ja
    // devolve um valor valido em vez de zero.
    Stats stats = gLastFrame;
    stats.vertexCapacity = gLote.teto();
    return stats;
}

} // namespace forgeline
