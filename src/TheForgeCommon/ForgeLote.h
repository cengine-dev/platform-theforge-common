#pragma once

// ForgeLote — o que o `forgeline` e o `forgesprite` tem em comum: juntar vertices em
// pixels de tela e desenha-los por cima da cena.
//
// Peca INTERNA. Cada ponte fica com o vertice, o shader e os pipelines dela; o
// buffer, o teto, os avisos e a conta de pixel moram aqui. Ate a 0.31 eram dois
// arquivos quase iguais, e quatro consertos foram feitos uma vez em cada um.
//
// So cabecalho: os projetos antigos listam os `.cpp` do casco a mao, e um novo os
// quebraria (ver `test/projeto-antigo.ps1`).

#include <cstdint>
#include <cstring>
#include <vector>

#include "Common_3/Graphics/Interfaces/IGraphics.h"
#include "Common_3/Resources/ResourceLoader/Interfaces/IResourceLoader.h"
#include "Common_3/Utilities/Interfaces/ILog.h"
#include "Common_3/Utilities/Math/MathTypes.h"

#include "ForgeFrame.h"
#include "LoteDoQuadro.h"

namespace forgelote {

template <typename Vertice>
class Lote
{
public:
    /// `ponte` aparece nos avisos e no nome do buffer: um literal.
    void iniciar(const char* ponte, const uint32_t verticesPorQuadro, const uint32_t quadros)
    {
        m_ponte = ponte;
        m_conta.iniciar(verticesPorQuadro);
        m_vertices.resize(verticesPorQuadro);

        // Um buffer so, com um trecho por quadro em voo: escrever no trecho do
        // quadro N e seguro porque a fence garante que a GPU ja o consumiu.
        BufferLoadDesc desc = {};
        desc.mDesc.mDescriptors = DESCRIPTOR_TYPE_VERTEX_BUFFER;
        desc.mDesc.mMemoryUsage = RESOURCE_MEMORY_USAGE_CPU_TO_GPU;
        desc.mDesc.mFlags = BUFFER_CREATION_FLAG_PERSISTENT_MAP_BIT;
        desc.mDesc.mSize = (uint64_t)verticesPorQuadro * quadros * sizeof(Vertice);
        desc.mDesc.pName = ponte;
        desc.ppBuffer = &m_buffer;
        addResource(&desc, NULL);
    }

    void sair()
    {
        removeResource(m_buffer);
        m_buffer = NULL;
        m_cmd = NULL;
    }

    void abrir(Cmd* cmd, const float largura, const float altura, const uint32_t emVoo)
    {
        m_cmd = cmd;
        m_largura = largura;
        m_altura = altura;
        m_conta.abrir(emVoo);
    }

    /// Onde escrever `quantos` vertices, ou NULL: fora do quadro, ou lote cheio.
    ///
    /// Os avisos saem uma vez por EXECUCAO: por quadro seriam 60 linhas por segundo
    /// no log, justo quando o jogo ja esta em apuros. Quem responde "esta acontecendo
    /// agora?" e o `descartes`.
    [[nodiscard]] Vertice* reservar(const uint32_t quantos)
    {
        // Antes do primeiro `abrir` a largura e zero, e a conta de NDC daria `inf`.
        if (m_cmd == NULL || m_largura <= 0.0f || m_altura <= 0.0f)
        {
            if (!m_avisouFora)
            {
                LOGF(eWARNING, "[%s] desenho fora do quadro - desenhe no draw() da cena, nao na carga", m_ponte);
                m_avisouFora = true;
            }
            return NULL;
        }
        const uint32_t onde = m_conta.reservar(quantos);
        if (onde == LoteDoQuadro::kNaoCabe)
        {
            if (!m_avisouCheio)
            {
                LOGF(eWARNING, "[%s] lote cheio (%u vertices por quadro) - desenho descartado", m_ponte, m_conta.teto());
                m_avisouCheio = true;
            }
            return NULL;
        }
        return &m_vertices[onde];
    }

    /// Desenha o pendente. False quando nao havia nada. O `conjunto` e opcional.
    bool desenhar(Pipeline* pipeline, DescriptorSet* conjunto = NULL)
    {
        if (m_cmd == NULL || m_conta.pendentes() == 0)
        {
            return false;
        }

        // Ponte 2D = OVERLAY: com profundidade ligada, e aqui que o quadro troca para
        // o passe sem ela. Sem profundidade, e uma comparacao e volta.
        forgeframe::enterOverlay();

        const LoteDoQuadro::Trecho t = m_conta.fechar();
        BufferUpdateDesc escrita = { m_buffer, (uint64_t)t.noBuffer * sizeof(Vertice),
                                     (uint64_t)t.quantos * sizeof(Vertice) };
        beginUpdateResource(&escrita);
        memcpy(escrita.pMappedData, &m_vertices[t.noQuadro], t.quantos * sizeof(Vertice));
        endUpdateResource(&escrita);

        const uint32_t passo = sizeof(Vertice);
        cmdBindPipeline(m_cmd, pipeline);
        if (conjunto != NULL)
        {
            cmdBindDescriptorSet(m_cmd, 0, conjunto);
        }
        cmdBindVertexBuffer(m_cmd, 1, &m_buffer, &passo, NULL);
        cmdDraw(m_cmd, t.quantos, t.noBuffer);
        return true;
    }

    /// Pixel (origem no alto, a esquerda) para NDC.
    [[nodiscard]] float2 paraNdc(const float x, const float y) const
    {
        return { x / m_largura * 2.0f - 1.0f, 1.0f - y / m_altura * 2.0f };
    }

    [[nodiscard]] uint32_t pendentes() const { return m_conta.pendentes(); }
    [[nodiscard]] uint32_t descartes() const { return m_conta.descartes(); }
    [[nodiscard]] uint32_t teto() const { return m_conta.teto(); }

private:
    const char*          m_ponte = "";
    LoteDoQuadro         m_conta;
    std::vector<Vertice> m_vertices; // o quadro inteiro, na CPU
    Buffer*              m_buffer = NULL;
    Cmd*                 m_cmd = NULL;
    float                m_largura = 0.0f;
    float                m_altura = 0.0f;
    bool                 m_avisouFora = false;
    bool                 m_avisouCheio = false;
};

/// Um pipeline de tela: mistura por alfa, sem profundidade (camada e ordem de
/// desenho) e sem descarte de face. A `desc` chega so com o `PIPELINE_LAYOUT_DESC`.
inline void criarPipeline(Renderer* renderer, PipelineDesc desc, Shader* shader, const VertexLayout& layout,
                          const PrimitiveTopology topologia, const TinyImageFormat cor, const SampleCount amostras,
                          const uint32_t qualidade, Pipeline** saida)
{
    RasterizerStateDesc rasterizador = {};
    rasterizador.mCullMode = CULL_MODE_NONE;

    BlendStateDesc mistura = {};
    mistura.mSrcFactors[0] = BC_SRC_ALPHA;
    mistura.mDstFactors[0] = BC_ONE_MINUS_SRC_ALPHA;
    mistura.mSrcAlphaFactors[0] = BC_SRC_ALPHA;
    mistura.mDstAlphaFactors[0] = BC_ONE_MINUS_SRC_ALPHA;
    mistura.mColorWriteMasks[0] = COLOR_MASK_ALL;
    mistura.mRenderTargetMask = BLEND_STATE_TARGET_ALL;
    mistura.mIndependentBlend = false;

    TinyImageFormat formato = cor;
    VertexLayout    vertices = layout;
    desc.mType = PIPELINE_TYPE_GRAPHICS;
    GraphicsPipelineDesc& g = desc.mGraphicsDesc;
    g.mPrimitiveTopo = topologia;
    g.mRenderTargetCount = 1;
    g.pDepthState = NULL;
    g.pBlendState = &mistura;
    g.pColorFormats = &formato;
    g.mSampleCount = amostras;
    g.mSampleQuality = qualidade;
    g.pShaderProgram = shader;
    g.pVertexLayout = &vertices;
    g.pRasterizerState = &rasterizador;
    addPipeline(renderer, &desc, saida);
}

/// Zera depois de remover: dois `unload` seguidos passariam o mesmo ponteiro duas vezes.
inline void soltar(Renderer* renderer, Pipeline*& pipeline)
{
    if (pipeline)
    {
        removePipeline(renderer, pipeline);
        pipeline = NULL;
    }
}

inline void soltar(Renderer* renderer, Shader*& shader)
{
    if (shader)
    {
        removeShader(renderer, shader);
        shader = NULL;
    }
}

} // namespace forgelote
