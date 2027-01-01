# janela-e-2d

Gerado por `tools/api.js` da cengine: não edite. Só as assinaturas; o porquê e os casos de borda estão no cabeçalho.

## src/TheForgeCommon/TheForgeWindowManager.h

TheForgeWindowManager — o The-Forge como BIBLIOTECA atras do port
IWindowManager da cengine (receita validada no 8puzzle fase 2 e no
spaceinvaders; extraida para este repo na task 01). A cengine e dona do
loop (EngineManager::owned(...).start()); este window manager encapsula
TUDO de janela/GPU no par update()/present() da cengine >= 0.5.0:

```cpp
/// Profundidade do quadro (task 10).
struct TheForgeDepthDesc {
    bool enabled = false;
    /// Valor de limpeza do depth buffer a cada quadro.
    float clearDepth = 1.0f;
};
/// Configuracao do casco — montada pelo composition root do jogo.
struct TheForgeWindowDesc {
    /// Nome do app (initRenderer, titulo da janela).
    const char* appName = "Game";
    /// Tamanho INICIAL do client area; a janela e redimensionavel (WM_SIZE recria o swapchain no update()).
    int32_t width = 1280;
    int32_t height = 720;
    /// Fonte do fontstash, relativa ao RD_FONTS do PathStatement do jogo (ex.: "TitilliumText/TitilliumText-Bold.otf").
    const char* fontPath = "TitilliumText/TitilliumText-Bold.otf";
    /// Batcher de sprites: atlasPath nulo desliga (jogo so de texto).
    forgesprite::SpriteBatcherDesc sprites = {};
    /// Batcher de linhas (wireframe vetorial): enabled=false desliga.
    forgeline::LineBatcherDesc lines = {};
    /// Profundidade: enabled=false desliga (o default; ver TheForgeDepthDesc).
    TheForgeDepthDesc depth = {};
    /// Ponte 3D (malha do AssetPipelineCmd): enabled=false desliga.
    forgemesh::MeshBatcherDesc mesh = {};
    /// O ESQUELETO visivel (task 14): enabled=false desliga.
    forgeskeleton::SkeletonBatcherDesc skeleton = {};
    /// Se a placa de video parar de responder, o log diz em que desenho (ver `RegistroDaTrava.h`).
    bool registroDaTrava = false;
    /// O Direct3D confere cada comando, e o log diz o que esta errado (ver `ForgeConferencia.h`).
    bool conferirComandos = false;
    /// Cada quadro espera a vez da tela.
    bool esperarATela = true;
    /// Cor de clear do swapchain (RGBA 0..1).
    float clearColor[4] = { 0.02f, 0.02f, 0.05f, 1.0f };
};
class TheForgeWindowManager final : public cengine::core::IWindowManager {
    explicit TheForgeWindowManager(const TheForgeWindowDesc& desc);
    void init() override;
    void update() override;
    void present() override;
    /// O usuario fechou a janela (X, alt-F4).
    bool shouldClose() const override;
    void cleanup() override;
};
```

## src/TheForgeCommon/ForgeSubsistemas.h

ForgeSubsistemas — memoria, arquivos e log do The-Forge, na ordem certa (task 36).

```cpp
/// Do IMemory.h, que redefine `new` e `malloc` e por isso teria de ser o ultimo include de quem incluisse este.
/// O The-Forge apaga o registro ao abrir, e o de uma partida que travou sumia na seguinte.
inline void guardarRegistros(const char* nome);
class SubsistemasDoForge {
    /// O log cai ao lado do executavel, com este nome.
    explicit SubsistemasDoForge(const char* nome);
    ~SubsistemasDoForge();
    bool abriu() const;
};
```

## src/TheForgeCommon/ForgeUi.h

Ponte entre o casco da plataforma The-Forge (TheForgeWindowManager) e as
cenas do jogo (extraida dos jogos de estudo — task 01 deste repo): o casco
publica aqui o snapshot de input de cada update e o alvo de desenho de cada
quadro; as cenas consomem via readKey()/isHeld()/drawText*() sem conhecer o
casco. Teclado em fila (no maximo um evento consumido por input()) e
desenho em modo imediato.

```cpp
/// Space so aparece no estado SEGURADO (isHeld): na fila de edges o espaco chega como Key::Char com character ' ' (via WM_CHAR), como sempre foi.
/// O teclado da cengine por tras da fachada global — exposto para quem quiser falar com a porta direto (uma cena que receba `cengine::input::Keyboard&` em vez de chamar as funcoes globais).
cengine::input::Keyboard& keyboard();
/// O ponteiro por tras da fachada global, para quem quiser falar com a porta direto (uma cena que receba `cengine::input::Mouse&` em vez de chamar as funcoes globais).
cengine::input::Mouse& mouse();
inline constexpr uint32_t kTitle = 0xffffb300; // ciano
inline constexpr uint32_t kAccent = 0xff00b3ff; // ambar
inline constexpr uint32_t kValue = 0xff00d7ff; // dourado (valores/stats)
inline constexpr uint32_t kSuccess = 0xff00c800; // verde
inline constexpr uint32_t kText = 0xffffffff;
inline constexpr uint32_t kDim = 0xff9a9a9a;
inline constexpr uint32_t kFaint = 0xff5a5a5a;
/// Enfileira um evento de tecla vindo do WndProc do casco (WM_KEYDOWN/ WM_CHAR): edges, um evento por aperto fisico.
void pushKey(KeyEvent event);
/// Publica o estado segurado de UMA tecla (WM_KEYDOWN/WM_KEYUP rastreados pelo WndProc do casco).
void pushHeldKey(Key key, bool held);
/// Solta todas as teclas seguradas (perda de foco: o WM_KEYUP nunca chegara).
void clearHeldKeys();
/// Publica a posicao do ponteiro (WM_MOUSEMOVE do casco), em pixels da area util.
void pushMousePosition(float x, float y);
/// Enfileira um clique (WM_LBUTTONDOWN/WM_RBUTTONDOWN): edges, um evento por aperto — mesma promessa da fila de teclas.
void pushMouseClick(MouseClick click);
/// Comeca um gesto de arrastar (WM_LBUTTONDOWN do casco).
void pushMouseDown(float x, float y);
/// Termina o gesto e enfileira o `Drop` (WM_LBUTTONUP do casco).
void pushMouseUp(float x, float y);
/// Cancela o gesto em andamento sem gerar `Drop`: a janela perdeu o foco, e o WM_LBUTTONUP pode nunca chegar.
void cancelDrag();
/// Publica o alvo de desenho do quadro (chamado no update do casco, antes das fases do jogo).
void beginDraw(Cmd* cmd, float width, float height, uint32_t fontID);
/// Consome no maximo um evento de tecla por chamada (fila esvazia 1/quadro).
KeyEvent readKey();
/// Estado continuo (teclas SEGURADAS): a fila de edges acima nao serve para movimento — mover uma nave exige saber se a tecla esta pressionada AGORA, todo quadro.
bool isHeld(Key key);
/// Conveniencia para eixos: -1 quando so `negative` esta segurada, +1 quando so `positive`, 0 nos demais casos.
float heldAxis(Key negative, Key positive);
/// Onde o ponteiro esta AGORA, em pixels da area util.
float mouseX();
float mouseY();
/// Consome no maximo um clique por chamada (fila esvazia 1/quadro), igual ao `readKey`.
MouseClick readMouseClick();
/// O gesto em andamento (estado continuo): serve para desenhar o que esta sendo arrastado, todo quadro.
DragState drag();
/// Consome no maximo um `Drop` por chamada.
Drop readDrop();
float screenWidth();
float screenHeight();
float textWidth(const std::string& text, float fontSize);
/// DOIS LIMITES medidos no Delve (2026-07-25, task 02 daquele repo), que custaram dois rascunhos errados e um bug que PARECIA certo.
void drawText(const std::string& text, float x, float y, float fontSize, uint32_t colorAbgr);
/// Quantas chamadas de texto o QUADRO ANTERIOR fez.
uint32_t lastFrameTextCalls();
void drawTextCentered(const std::string& text, float y, float fontSize, uint32_t colorAbgr);
/// Rodape padrao com as dicas de tecla da cena.
void drawHints(const std::string& text);
```

## src/TheForgeCommon/ForgeSpriteUi.h

O irmao do ForgeUi para sprites: as cenas desenham via drawSprite() em modo
imediato, e o batcher acumula os quads num vertex buffer dinamico (um trecho
por frame in flight) e emite UM draw call por lote. O ciclo de vida
(init/load/begin/flush) e do casco da plataforma (TheForgeWindowManager ou
IApp); as cenas so enxergam drawSprite + as regioes de atlas DO JOGO.

```cpp
/// Regiao do atlas em PIXELS (origem no canto superior esquerdo da textura).
struct SpriteRegion {
    float x;
    float y;
    float w;
    float h;
};
/// Configuracao do batcher — fornecida pelo jogo na montagem do casco.
struct SpriteBatcherDesc {
    /// Caminho da textura de atlas no resource loader (ex.: "atlas.dds"). nullptr DESLIGA o batcher: todas as funcoes viram no-op (jogo so de texto nao paga pelo pipeline de sprites).
    const char* atlasPath = nullptr;
    /// Capacidade do lote por quadro; estourou, dropa o sprite e loga uma vez.
    uint32_t maxSprites = 2048;
    /// Frames in flight do casco (trechos do vertex buffer dinamico).
    uint32_t frameCount = 2;
};
/// Contadores do quadro ANTERIOR (fechados no begin() seguinte) — e o que a cena mostra na tela sem depender da ordem draw-sprites/draw-texto.
struct Stats {
    uint32_t sprites = 0;
    uint32_t drawCalls = 0;
    /// **O que foi DESCARTADO por lote cheio, e o teto contra o qual medir.** Os dois campos ja existiam no `forgeline` e no `forgemesh`; este batcher -- o mais usado dos tres -- era o unico que ainda dropava sprite com um `LOGF` e mais nada.
    uint32_t dropped = 0;
    uint32_t spriteCapacity = 0;
};
/// Init do app: cria textura do atlas + sampler + vertex buffer dinamico (desc.frameCount trechos).
void init(Renderer* renderer, const SpriteBatcherDesc& desc);
void exit();
/// Load/Unload do app: shader + descriptor set (RELOAD_TYPE_SHADER) e pipeline (SHADER|RENDERTARGET), como os recursos proprios do casco.
void load(const ReloadDesc* reloadDesc, TinyImageFormat colorFormat, SampleCount sampleCount, uint32_t sampleQuality);
void unload(const ReloadDesc* reloadDesc);
/// Abre o lote do quadro: publica cmd + dimensoes, avanca o trecho do vertex buffer (frameIndex) e fecha os contadores do quadro anterior.
void begin(Cmd* cmd, float width, float height, uint32_t frameIndex);
/// Desenha o lote acumulado (1 draw call) e reinicia a acumulacao.
void flush();
/// Enfileira um sprite: regiao do atlas, canto superior esquerdo em pixels, escala (multiplica o tamanho nativo da regiao) e tint ABGR (mesmo formato do forgeui::color; com atlas branco, o tint E a cor).
void drawSprite(const SpriteRegion& region, float x, float y, float scale, uint32_t colorAbgr);
/// Enfileira um sprite num RETANGULO DE DESTINO arbitrario (x, y, w, h em pixels): a regiao e esticada para caber, sem preservar a proporcao.
void drawSpriteRect(const SpriteRegion& region, float x, float y, float w, float h, uint32_t colorAbgr);
Stats lastFrameStats();
```

## src/TheForgeCommon/ForgeLineUi.h

O terceiro irmao das pontes de desenho (ForgeUi = texto, ForgeSpriteUi =
quads texturizados): um batcher de LINHAS 2D.

```cpp
/// Ponto em PIXELS de tela (origem no canto superior esquerdo) — a mesma convencao do forgeui::drawText.
struct Point {
    float x = 0.0f;
    float y = 0.0f;
};
/// Configuracao do batcher — fornecida pelo jogo na montagem do casco.
struct LineBatcherDesc {
    /// false DESLIGA o batcher: todas as funcoes viram no-op (jogo que nao desenha linha nao paga pelo pipeline).
    bool enabled = false;
    /// Capacidade do lote por quadro; estourou, dropa a linha e loga uma vez.
    uint32_t maxLines = 4096;
    /// Frames in flight do casco (trechos do vertex buffer dinamico).
    uint32_t frameCount = 2;
};
/// Contadores do quadro ANTERIOR (fechados no begin() seguinte).
struct Stats {
    uint32_t triangles = 0;
    uint32_t lines = 0;
    uint32_t drawCalls = 0;
    /// **O que foi DESCARTADO por lote cheio, e o teto contra o qual medir.** Eles entraram com o Vigil em malha (degrau 24), e o motivo e um defeito de categoria: o estouro sempre existiu, mas so se manifestava como um `LOGF` uma vez por quadro.
    uint32_t dropped = 0;
    uint32_t vertices = 0;
    uint32_t vertexCapacity = 0;
};
void init(Renderer* renderer, const LineBatcherDesc& desc);
void exit();
void load(const ReloadDesc* reloadDesc, TinyImageFormat colorFormat, SampleCount sampleCount, uint32_t sampleQuality);
void unload(const ReloadDesc* reloadDesc);
void begin(Cmd* cmd, float width, float height, uint32_t frameIndex);
/// Desenha o lote acumulado (1 draw call) e reinicia a acumulacao.
void flush();
/// Um segmento, em pixels, na cor ABGR (mesmo formato do forgeui::color).
void drawLine(Point from, Point to, uint32_t colorAbgr);
/// Uma sequencia de pontos ligados.
void drawPolyline(const Point* points, uint32_t count, bool closed, uint32_t colorAbgr);
/// **UM TRIANGULO CHEIO, no mesmo lote das linhas.** Ele entrou com o Vigil (degrau 24), e a razao nao e acabamento: wireframe e TRANSPARENTE.
void drawTriangle(Point a, Point b, Point c, uint32_t colorAbgr);
/// **O mesmo triangulo, com UMA COR POR VERTICE.** O vertice do batcher sempre carregou cor propria -- a versao de uma cor so a repetia tres vezes.
void drawTriangle(Point a, Point b, Point c, uint32_t colorA, uint32_t colorB, uint32_t colorC);
/// Um retangulo cheio, do canto superior esquerdo, em pixels: a barra de vida, a faixa atras de um texto.
void drawRect(Point corner, float width, float height, uint32_t colorAbgr);
Stats lastFrameStats();
```

## src/TheForgeCommon/ForgeFrame.h

ForgeFrame — o casco deixa de ser opaco (task 09).

```cpp
/// O alvo do quadro, para quem precisa MONTAR um pipeline (o `addPipeline` quer formato e amostragem) e para quem precisa da area util em pixels.
struct Target {
    TinyImageFormat colorFormat = TinyImageFormat_UNDEFINED;
    TinyImageFormat depthFormat = TinyImageFormat_UNDEFINED;
    SampleCount sampleCount = SAMPLE_COUNT_1;
    uint32_t sampleQuality = 0;
    uint32_t width = 0;
    uint32_t height = 0;
};
/// O renderer do casco.
Renderer* renderer();
/// O command buffer do quadro em andamento.
Cmd* cmd();
/// O alvo do quadro.
const Target& target();
/// Qual dos `frameCount()` trechos usar neste quadro.
uint32_t frameIndex();
/// Quantos quadros em voo o casco mantem.
uint32_t frameCount();
/// A cor de fundo do PROXIMO quadro: o deste ja foi limpo quando a cena desenha.
void setClearColor(float r, float g, float b);
/// Bytes de memoria de video em uso pelo programa.
uint64_t gpuMemoryUsed();
/// Fecha o passe 3D e abre o passe de overlay.
void enterOverlay();
/// Volta a ligar os alvos da cena (cor e profundidade), **sem limpar**.
void returnToScene();
/// A cena se desenha numa imagem a parte, e nao na tela.
void drawSceneApart(RenderTarget* tela, void (*levar)());
/// true enquanto a cena deste quadro ainda nao chegou a tela.
bool sceneIsApart();
/// true depois que o quadro trocou para o passe de overlay.
bool inOverlay();
/// Publica o renderer e o numero de quadros em voo (fim do `init()` do casco).
void publish(Renderer* renderer, uint32_t frameCount);
/// Abre o quadro.
void beginFrame(Cmd* cmd, const Target& target, uint32_t frameIndex, RenderTarget* color, RenderTarget* depth);
/// Fecha o quadro.
void endFrame();
/// Entrega a cor pedida e a esquece.
bool takeClearColor(ClearValue& cor);
/// Esquece o renderer (teardown do casco).
void unpublish();
```
