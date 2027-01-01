#pragma once

// TheForgeWindowManager — o The-Forge como BIBLIOTECA atras do port
// IWindowManager da cengine (receita validada no 8puzzle fase 2 e no
// spaceinvaders; extraida para este repo na task 01). A cengine e dona do
// loop (EngineManager::owned(...).start()); este window manager encapsula
// TUDO de janela/GPU no par update()/present() da cengine >= 0.5.0:
//
//   init()     janela Win32 propria + cola do fontstash + renderer + fontes
//              + batcher de sprites (forgesprite, opcional) + swapchain
//   update()   pump de mensagens (WndProc alimenta a fila de teclado E o
//              estado segurado do forgeui), resize pendente (recria
//              swapchain), acquire da imagem, beginCmd + barriers +
//              forgesprite::begin + forgeui::beginDraw
//   present()  forgesprite::flush (cauda do lote), fecha o command buffer,
//              submit e queuePresent
//   cleanup()  teardown na ordem inversa
//
// As cenas nao conhecem esta classe: desenham/leem teclado via forgeui e
// forgesprite. O que era suposicao de jogo (fonte, atlas, cor de fundo,
// tamanho) chega pela TheForgeWindowDesc do composition root.

#include <cstdint>

#include <cengine/core/IWindowManager.hpp>

#include "ForgeLineUi.h"
#include "ForgeMeshDesc.h"
#include "ForgeSkeletonDesc.h"
#include "ForgeSpriteUi.h"

/// Profundidade do quadro (task 10). **Nasce DESLIGADA**, e isso e regra da
/// casa: o casco e um checkout IRMAO em disco, sem pinagem de versao — todo jogo
/// compila contra o que estiver la. Porta nova que nasce ligada muda o insumo de
/// build de 8+ consumidores sem que ninguem tenha pedido.
///
/// Desligada, nenhum render target de profundidade e alocado e o
/// `mDepthStencil` do quadro segue NULL — byte por byte o comportamento
/// anterior. Mesmo espirito do `atlasPath` nulo do forgesprite.
struct TheForgeDepthDesc
{
    bool enabled = false;

    /// Valor de limpeza do depth buffer a cada quadro.
    ///
    /// **Este campo e METADE de uma decisao; a outra metade esta no
    /// `DepthStateDesc` do pipeline do consumidor, e as duas TEM de combinar:**
    ///
    /// | convencao | clearDepth | mDepthFunc | projecao |
    /// |---|---|---|---|
    /// | Z padrao (default daqui) | `1.0f` | `CMP_LEQUAL` | `mat4::perspectiveLH` |
    /// | Z invertido (samples do The-Forge) | `0.0f` | `CMP_GEQUAL` | `perspectiveLH_ReverseZ` |
    ///
    /// Combinar errado nao da erro: da **tudo desenhando** ou **nada
    /// desenhando**, que sao dois sintomas em que ninguem suspeita do clear.
    float clearDepth = 1.0f;
};

// Configuracao do casco — montada pelo composition root do jogo. Os const
// char* devem apontar para literais/strings vivos durante toda a execucao.
struct TheForgeWindowDesc
{
    // Nome do app (initRenderer, titulo da janela).
    const char* appName = "Game";

    // Tamanho INICIAL do client area; a janela e redimensionavel (WM_SIZE
    // recria o swapchain no update()).
    int32_t width = 1280;
    int32_t height = 720;

    // Fonte do fontstash, relativa ao RD_FONTS do PathStatement do jogo
    // (ex.: "TitilliumText/TitilliumText-Bold.otf").
    const char* fontPath = "TitilliumText/TitilliumText-Bold.otf";

    // Batcher de sprites: atlasPath nulo desliga (jogo so de texto).
    // O frameCount e preenchido pelo casco (frames in flight).
    forgesprite::SpriteBatcherDesc sprites = {};

    // Batcher de linhas (wireframe vetorial): enabled=false desliga.
    // O frameCount tambem e preenchido pelo casco.
    forgeline::LineBatcherDesc lines = {};

    // Profundidade: enabled=false desliga (o default; ver TheForgeDepthDesc).
    TheForgeDepthDesc depth = {};

    // Ponte 3D (malha do AssetPipelineCmd): enabled=false desliga. Exige
    // `TheForgeCommon3D` no .vcxproj.
    // **Exige `depth.enabled = true`** — malha sem profundidade e ordem do
    // pintor, e o forgemesh recusa em vez de desenhar algo plausivel e errado.
    // O frameCount tambem e preenchido pelo casco.
    forgemesh::MeshBatcherDesc mesh = {};

    // O ESQUELETO visivel (task 14): enabled=false desliga.
    //
    // **Nao exige `depth.enabled`**, ao contrario da ponte 3D: ele desenha em
    // OVERLAY, sem teste de profundidade, e o `ForgeSkeleton.h` da as tres
    // razoes. A mais curta: um esqueleto mora DENTRO da malha, e com teste de
    // profundidade nao aparece um pixel dele.
    //
    // Ligar isto acrescenta `ozz_base.lib` e `ozz_animation.lib` ao link — o
    // `TheForgeCommon.props` cuida disso quando `TheForgeCommonSkeleton` esta
    // ligado. O frameCount e preenchido pelo casco.
    forgeskeleton::SkeletonBatcherDesc skeleton = {};

    // Se a placa de video parar de responder, o log diz em que desenho (ver `RegistroDaTrava.h`).
    // Custa cerca de 0,0015 ms da placa por desenho.
    bool registroDaTrava = false;

    // O Direct3D confere cada comando, e o log diz o que esta errado (ver `ForgeConferencia.h`).
    // Da mais trabalho ao processador: so para procurar defeito. O titulo da janela avisa.
    bool conferirComandos = false;

    // Cada quadro espera a vez da tela. Desligar so serve para MEDIR: o quadro passa a custar o que custa, e a
    // placa trabalha sem folga.
    bool esperarATela = true;

    // Cor de clear do swapchain (RGBA 0..1).
    float clearColor[4] = { 0.02f, 0.02f, 0.05f, 1.0f };
};

class TheForgeWindowManager final : public cengine::core::IWindowManager
{
public:
    explicit TheForgeWindowManager(const TheForgeWindowDesc& desc);

    void init() override;
    void update() override;
    void present() override;
    /// O usuario fechou a janela (X, alt-F4). A cengine consulta isto no fim
    /// de cada quadro e encerra o loop — ver `IWindowManager::shouldClose`
    /// (0.13.0). Ate a 0.7.1 o X era traduzido para um `Escape` na fila de
    /// teclas, o que levava ao MENU nos jogos em que ESC significa "voltar".
    [[nodiscard]] bool shouldClose() const override;

    void cleanup() override;

private:
    bool initGraphics();
    void applyPendingResize();

    TheForgeWindowDesc m_desc;
    int32_t            m_width;
    int32_t            m_height;
};
