#include "TheForgeWindowManager.h"

#include "Common_3/Application/Interfaces/IFont.h"
#include "Common_3/Graphics/Interfaces/IGraphics.h"
#include "Common_3/OS/Interfaces/IOperatingSystem.h"
#include "Common_3/Resources/ResourceLoader/Interfaces/IResourceLoader.h"
#include "Common_3/Utilities/Interfaces/ILog.h"

#include "Common_3/Utilities/RingBuffer.h"

// fsl (INIT_RS_DESC)
#include "Common_3/Graphics/FSL/defaults.h"

// pontes: fila de teclado/estado segurado + batcher — o WndProc publica,
// as cenas consomem
#include "ForgeFrame.h"
#include "ForgeSkeletonDesc.h"
#include "ForgeSpriteUi.h"
#include "PonteiroPreso.h"
#include "ForgeConferencia.h"
#include "ForgeTrava.h"
#include "ForgeUi.h"
#include <cengine/core/Profiler.hpp>

#include "RelogioDaPlaca.h"
#include "RelogioDoQuadro.h"

// A ponte 3D so existe para quem ligou `TheForgeCommon3D` (0.33.0): ela usa a
// `cengine::math3d`, que os projetos 2D nao tem no caminho.
#if defined(THEFORGE_COMMON_3D)
#include "ForgeMesh.h"
#else
namespace forgemesh {
static void init(Renderer*, const MeshBatcherDesc& desc)
{
    if (desc.enabled)
    {
        LOGF(eERROR, "[forgemesh] mesh.enabled sem <TheForgeCommon3D>true</...> no .vcxproj");
    }
}
static void load(const ReloadDesc*, TinyImageFormat, SampleCount, uint32_t, TinyImageFormat) {}
static void begin(Cmd*, uint32_t) {}
static void end() {}
static void unload(const ReloadDesc*) {}
static void exit() {}
static bool resizeScene(uint32_t, uint32_t, const float (&)[4]) { return true; }
static RenderTarget* openScene(Cmd*) { return NULL; }
namespace detalhe {
static void levarParaATela() {}
} // namespace detalhe
} // namespace forgemesh
#endif

// O esqueleto e a animacao so existem para quem ligou `TheForgeCommonSkeleton`:
// os dois arrastam as libs do ozz, e na 0.24.0 um consumidor 2D deixava de
// LINKAR por causa delas sem nunca ter pedido um esqueleto.
#if defined(THEFORGE_COMMON_SKELETON)
#include "ForgeAnimation.h"
#include "ForgeSkeleton.h"
#else
namespace forgeskeleton {
static void init(Renderer*, const SkeletonBatcherDesc& desc)
{
    if (desc.enabled)
    {
        LOGF(eERROR, "[forgeskeleton] skeleton.enabled sem <TheForgeCommonSkeleton>true</...> no .vcxproj");
    }
}
static void load(const ReloadDesc*, TinyImageFormat, SampleCount, uint32_t) {}
static void begin(Cmd*, uint32_t) {}
static void end() {}
static void unload(const ReloadDesc*) {}
static void exit() {}
} // namespace forgeskeleton
namespace forgeanim {
static void exit() {}
} // namespace forgeanim
#endif

#include <cstdlib>

// GET_X_LPARAM / GET_Y_LPARAM do WM_MOUSEMOVE e dos cliques. Vem depois dos
// headers do The-Forge (que ja puxam windows.h) porque este so acrescenta as
// macros de extracao — e elas fazem o sinal certo em telas multiplas, coisa
// que o LOWORD/HIWORD cru erra em coordenada negativa.
#include <windowsx.h>

#include "Common_3/Utilities/Interfaces/IMemory.h" // deve ser o ultimo include

// Cola minima do sistema de fontes (aprendizado da fase 2 do 8puzzle):
// simbolos do OS.lib fora dos headers de interface, declarados como o
// WindowsBase faz.
extern bool        initWindowSystem();       // WindowsWindow.cpp: classe + monitores
extern void        exitWindowSystem();       // WindowsWindow.cpp: libera monitores
extern WindowDesc* gWindow;                  // WindowsWindow.cpp: lido por getActiveMonitorIdx
extern bool        platformInitFontSystem(); // FontSystem.cpp: cria o contexto fontstash
extern void        platformExitFontSystem(); // FontSystem.cpp

namespace {

constexpr uint32_t kDataBufferCount = 2;
constexpr wchar_t  kWindowClass[] = L"TheForgeWindowManagerClass";

// Estado de janela/GPU em escopo de arquivo, como no WindowsBase do proprio
// The-Forge: UMA janela por processo (o WndProc e estatico e o fontstash ja
// depende do global gWindow — nao ha o que instanciar duas vezes).
HWND       gHwnd = NULL;
WindowDesc gWindowDesc = {}; // alvo do global gWindow (cola do fontstash)

Renderer*  pRenderer = NULL;
Queue*     pGraphicsQueue = NULL;
GpuCmdRing gGraphicsCmdRing = {};
SwapChain* pSwapChain = NULL;
Semaphore* pImageAcquiredSemaphore = NULL;

// Profundidade (task 10). NULL quando `desc.depth.enabled` e false, que e o
// default e o caso de todos os jogos 2D.
RenderTarget* pDepthBuffer = NULL;
bool          gDepthEnabled = false;
bool          gEsperarATela = true;
float         gClearDepth = 1.0f;
uint32_t   gFontID = 0;

// quadro em andamento (aberto no update(), fechado no present())
Cmd*              gFrameCmd = NULL;
GpuCmdRingElement gFrameElem = {};
uint32_t          gFrameImageIndex = 0;
uint32_t          gFrameIndex = 0; // trecho do VB do batcher (frames in flight)

// resize pendente (escrito pelo WndProc, consumido no update())
bool    gResizePending = false;
int32_t gResizeWidth = 0;
int32_t gResizeHeight = 0;

// O usuario pediu para fechar a janela (X, alt-F4). Lido pelo
// `shouldClose()`, que a cengine consulta no fim de cada quadro.
bool gCloseRequested = false;

// cor de clear do swapchain (vinda da desc; lida pelo addGameSwapChain)
float gClearColor[4] = { 0.0f, 0.0f, 0.0f, 1.0f };

// Fila de edges: um evento por aperto fisico (Space NAO entra aqui — o
// espaco chega como Key::Char via WM_CHAR, mantendo a semantica da fila).
Key vkToKey(const WPARAM vk)
{
    switch (vk)
    {
    case VK_UP:
        return Key::Up;
    case VK_DOWN:
        return Key::Down;
    case VK_LEFT:
        return Key::Left;
    case VK_RIGHT:
        return Key::Right;
    case VK_RETURN:
        return Key::Enter;
    case VK_ESCAPE:
        return Key::Escape;
    case VK_BACK:
        return Key::Backspace;
    default:
        return Key::None;
    }
}

// Estado SEGURADO: setas + espaco (movimento continuo de qualquer jogo 2D —
// cada jogo compoe seu esquema via forgeui::isHeld/heldAxis).
Key vkToHeldKey(const WPARAM vk)
{
    switch (vk)
    {
    case VK_UP:
        return Key::Up;
    case VK_DOWN:
        return Key::Down;
    case VK_LEFT:
        return Key::Left;
    case VK_RIGHT:
        return Key::Right;
    case VK_SPACE:
        return Key::Space;
    default:
        return Key::None;
    }
}

// O mouse preso (task 47). A decisao mora no `PonteiroPreso.h`; daqui para baixo so se obedece.
forgeponteiro::PonteiroPreso gPonteiro;
bool                         gPonteiroEscondido = false;

void aplicarPonteiro(const bool preso)
{
    if (preso)
    {
        // Todo quadro: a janela pode ter mudado de tamanho, e outro programa pode ter tirado a cerca.
        RECT area = {};
        GetClientRect(gHwnd, &area);
        MapWindowPoints(gHwnd, NULL, (POINT*)&area, 2);
        ClipCursor(&area);
        if (!gPonteiroEscondido)
        {
            // No meio, para nenhum clique cair na borda da janela.
            SetCursorPos((area.left + area.right) / 2, (area.top + area.bottom) / 2);
        }
    }
    else if (gPonteiroEscondido)
    {
        ClipCursor(NULL);
    }
    if (preso != gPonteiroEscondido)
    {
        ShowCursor(preso ? FALSE : TRUE); // conta as chamadas: uma de cada, sempre
        gPonteiroEscondido = preso;
        forgeui::mouse().pushCaptured(preso);
    }
}

/// `true` se ele estava preso.
bool soltarPonteiro()
{
    const bool estava = gPonteiro.soltar();
    aplicarPonteiro(false);
    return estava;
}

void lerMovimento(const HRAWINPUT de)
{
    RAWINPUT lido = {};
    UINT     tamanho = sizeof(lido);
    if (GetRawInputData(de, RID_INPUT, &lido, &tamanho, sizeof(RAWINPUTHEADER)) == (UINT)-1 || lido.header.dwType != RIM_TYPEMOUSE)
    {
        return;
    }
    if ((lido.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) == 0) // o da area de trabalho remota da posicao, e nao movimento
    {
        forgeui::mouse().pushMotion((float)lido.data.mouse.lLastX, (float)lido.data.mouse.lLastY);
    }
}

/// As setas e o espaco, as letras e os numeros. O codigo de uma letra, no Windows, e ela maiuscula.
void segurar(const WPARAM vk, const bool segurada)
{
    const Key key = vkToHeldKey(vk);
    if (key != Key::None)
    {
        forgeui::pushHeldKey(key, segurada);
    }
    else if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9'))
    {
        forgeui::keyboard().pushHeldKey((char)vk, segurada);
    }
}

LRESULT CALLBACK wmWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_KEYDOWN:
    {
        segurar(wParam, true);
        // fila de edges: ignora o auto-repeat do teclado (bit 30 = tecla ja
        // estava pressionada) — um evento por aperto fisico
        if ((lParam & (1 << 30)) == 0)
        {
            const Key key = vkToKey(wParam);
            // O primeiro ESC so solta o mouse, e nao chega ao jogo.
            if (key != Key::None && !(key == Key::Escape && soltarPonteiro()))
            {
                forgeui::pushKey({ key, '\0' });
            }
        }
        return 0;
    }
    case WM_KEYUP:
        segurar(wParam, false);
        return 0;
    case WM_SYSKEYUP: // solta com o ALT apertado: sem isto ela ficaria segurada para sempre
        segurar(wParam, false);
        break;
    case WM_INPUT:
        lerMovimento((HRAWINPUT)lParam);
        break; // o Windows pede o DefWindowProc, para recolher a mensagem
    case WM_ENTERMENULOOP: // o menu e o arrasto da janela param o laco do jogo
    case WM_ENTERSIZEMOVE:
        soltarPonteiro();
        break;
    case WM_KILLFOCUS:
        // alt-tab com tecla presa: solta tudo (o WM_KEYUP nunca chegara)
        soltarPonteiro();
        forgeui::clearHeldKeys();
        forgeui::cancelDrag(); // e o WM_LBUTTONUP tambem nao chegara
        return 0;
    case WM_MOUSEMOVE:
        // Coordenadas da area util, o MESMO espaco em que o jogo desenha —
        // e por isso que traduzir para o mundo dele e trabalho dele.
        forgeui::pushMousePosition((float)GET_X_LPARAM(lParam), (float)GET_Y_LPARAM(lParam));
        return 0;
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
        if (gPonteiro.clicou())
        {
            return 0; // foi para prender o mouse de novo, e nao para o jogo
        }
        // O clique carrega a posicao DO MOMENTO: o ponteiro pode andar entre
        // o aperto e o quadro em que a cena o consome.
        forgeui::pushMouseClick({ msg == WM_LBUTTONDOWN ? forgeui::MouseButton::Left : forgeui::MouseButton::Right,
                                  (float)GET_X_LPARAM(lParam), (float)GET_Y_LPARAM(lParam) });

        if (msg == WM_LBUTTONDOWN)
        {
            // O MESMO aperto abre duas leituras: ele e um clique (evento) e o
            // comeco de um arrasto (ciclo de vida). Nao da para saber qual dos
            // dois o jogador quis ate ele soltar — e e por isso que arrastar
            // nao cabe na fila de cliques.
            forgeui::pushMouseDown((float)GET_X_LPARAM(lParam), (float)GET_Y_LPARAM(lParam));

            // CAPTURA DO PONTEIRO: sem isto, soltar o botao FORA da janela nao
            // gera WM_LBUTTONUP nenhum, e o gesto ficaria pendurado para
            // sempre — a carta grudada no cursor. E o primeiro lugar em que o
            // arrastar cobra algo que o clique nunca cobrou.
            SetCapture(hwnd);
        }
        return 0;
    case WM_LBUTTONUP:
        // A ORDEM DESTAS DUAS LINHAS E A REGRA, e nao estilo.
        //
        // `ReleaseCapture` manda `WM_CAPTURECHANGED` DE FORMA SINCRONA — ela
        // reentra neste WndProc antes de retornar. Com a ordem trocada, o
        // `cancelDrag()` de la zerava o gesto e o `pushMouseUp` seguinte
        // encontrava `active == false`: nenhum `Drop` era enfileirado, e o
        // jogo via o arrasto acontecer e nunca terminar.
        //
        // Terminar o gesto PRIMEIRO deixa o cancelamento como no-op inofensivo.
        forgeui::pushMouseUp((float)GET_X_LPARAM(lParam), (float)GET_Y_LPARAM(lParam));
        ReleaseCapture();
        return 0;
    case WM_CAPTURECHANGED:
        // Alguem tomou a captura (alt-tab, um dialogo do sistema): o UP nao
        // vem mais. Cancelar e melhor que soltar num destino que o jogador
        // nao escolheu.
        forgeui::cancelDrag();
        return 0;
    case WM_CHAR:
        // Caracteres imprimiveis (o WM_CHAR ja aplica shift/layout do teclado).
        //
        // O MESMO filtro de auto-repeat do WM_KEYDOWN, e pelo mesmo motivo: a
        // fila promete UM EVENTO POR APERTO FISICO. Sem ele as duas metades da
        // fila tinham semanticas diferentes — segurar uma seta mandava um
        // evento, segurar uma letra mandava um por quadro. Ninguem tinha
        // batido nisso porque, dos nove jogos, o Bulwark foi o primeiro a
        // consumir Key::Char por esta ponte (os outros usam so setas, Enter e
        // ESC); no jogo dele, segurar espaco soltava um inimigo por quadro.
        if ((lParam & (1 << 30)) == 0 && wParam >= 32 && wParam < 127)
        {
            forgeui::pushKey({ Key::Char, (char)wParam });
        }
        return 0;
    case WM_SIZE:
        // Minimizar chega como 0x0 — nunca redimensionar o swapchain para 0.
        if (wParam != SIZE_MINIMIZED && LOWORD(lParam) != 0 && HIWORD(lParam) != 0)
        {
            gResizeWidth = (int32_t)LOWORD(lParam);
            gResizeHeight = (int32_t)HIWORD(lParam);
            gResizePending = true;
        }
        return 0;
    case WM_CLOSE:
        // Fechar a janela e um FATO DA PLATAFORMA, e desde a cengine 0.13.0
        // ele tem canal proprio: `IWindowManager::shouldClose()`. O loop para
        // no fim do quadro e o `cleanup()` roda normalmente.
        //
        // Ate a 0.7.1 isto empurrava um `Escape` FALSO na fila de teclas, para
        // a cena rotear para a saida. Funcionava por sorte: num jogo em que
        // ESC significa "voltar ao menu" — o caso do Delve e do Bulwark —
        // clicar no X levava ao menu em vez de fechar. "O jogador pediu para
        // sair" e "o sistema mandou fechar" nao sao a mesma coisa e nao podem
        // dividir o mesmo canal.
        gCloseRequested = true;
        return 0;
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

/// O que o Direct3D achou de errado desde a ultima vez. Nada, se `conferirComandos` esta desligado.
void anotarConferencia()
{
    for (const std::string& frase : forgeconferencia::placa().novidades())
    {
        LOGF(eERROR, "[conferir] %s", frase.c_str());
    }
}

/// A placa de video parou de responder e o Windows reiniciou o driver: tudo o que
/// estava nela se perdeu, e o casco nao sabe recriar. Avisa e fecha (task 36).
///
/// Continuar, como ate a 0.37.0, repetia o erro a cada quadro e acabava em acesso
/// invalido, na primeira carga.
void fecharSeAPlacaCaiu(const char* nomeDoJogo)
{
    anotarConferencia(); // antes de tudo: um comando errado pode ser o que a derrubou
    const HRESULT motivo = pRenderer->mDx.pDevice->GetDeviceRemovedReason();
    if (SUCCEEDED(motivo))
    {
        return;
    }
    LOGF(eERROR, "[wm] a placa de video parou de responder (0x%08X): o jogo vai fechar", (uint32_t)motivo);
    for (const std::string& frase : forgetrava::placa().ler(pRenderer->mDx.pDevice))
    {
        LOGF(eERROR, "[trava] %s", frase.c_str());
    }

    soltarPonteiro(); // sem ele nao ha como fechar a mensagem
    wchar_t titulo[128] = {};
    MultiByteToWideChar(CP_UTF8, 0, nomeDoJogo, -1, titulo, 127);
    MessageBoxW(gHwnd,
                L"A placa de v\u00EDdeo parou de responder, e o jogo precisa fechar.\n\n"
                L"Se isso tamb\u00E9m acontece em outros programas, a causa costuma ser o driver, a BIOS ou a "
                L"pr\u00F3pria placa.",
                titulo, MB_OK | MB_ICONERROR);

    // Sem destrutores: eles pediriam coisas a uma placa que nao responde. O Windows
    // recolhe tudo.
    std::_Exit(EXIT_FAILURE);
}

void pumpMessages()
{
    MSG msg;
    while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

double agoraEmMs()
{
    static const double porMs = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return (double)f.QuadPart / 1000.0;
    }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart / porMs;
}

/// Quanto esta thread ja rodou de verdade.
double processadorEmMs()
{
    FILETIME criada, saiu, nucleo, usuario;
    if (!GetThreadTimes(GetCurrentThread(), &criada, &saiu, &nucleo, &usuario))
    {
        return 0.0;
    }
    const auto ms = [](const FILETIME& t) {
        return (double)(((uint64_t)t.dwHighDateTime << 32) | t.dwLowDateTime) / 10000.0;
    };
    return ms(nucleo) + ms(usuario);
}

void acabou(const forgetempo::Parte parte) { forgetempo::relogio().acabou(parte, agoraEmMs()); }

/// Ver `RelogioDoQuadro.h`. Com teto: numa maquina lenta, escrever no log a cada quadro
/// seria mais um motivo de lentidao.
void anotarSeLento(const forgetempo::Quadro& q)
{
    static uint32_t anotados = 0;
    constexpr uint32_t kMaxAnotados = 100;
    if (q.total <= forgetempo::kLento || anotados >= kMaxAnotados)
    {
        return;
    }
    ++anotados;
    LOGF(eINFO,
         "[wm] quadro %u lento: %.1f ms (janela %.1f, placa %.1f, jogo %.1f, envio %.1f, tela %.1f), processador %.0f ms%s%s",
         q.numero, q.total, q.partes[0], q.partes[1], q.partes[2], q.partes[3], q.partes[4], q.processador,
         GetForegroundWindow() == gHwnd ? "" : ", janela sem foco",
         anotados == kMaxAnotados ? " - os proximos nao serao anotados" : "");
}

void addGameSwapChain(const int32_t width, const int32_t height)
{
    WindowHandle handle = {};
    handle.type = WINDOW_HANDLE_TYPE_WIN32;
    handle.window = gHwnd;

    SwapChainDesc swapChainDesc = {};
    swapChainDesc.mWindowHandle = handle;
    swapChainDesc.mPresentQueueCount = 1;
    swapChainDesc.ppPresentQueues = &pGraphicsQueue;
    swapChainDesc.mWidth = (uint32_t)width;
    swapChainDesc.mHeight = (uint32_t)height;
    swapChainDesc.mImageCount = getRecommendedSwapchainImageCount(pRenderer, &handle);
    swapChainDesc.mColorFormat = getSupportedSwapchainFormat(pRenderer, &swapChainDesc, COLOR_SPACE_SDR_SRGB);
    swapChainDesc.mColorSpace = COLOR_SPACE_SDR_SRGB;
    swapChainDesc.mColorClearValue = { { gClearColor[0], gClearColor[1], gClearColor[2], gClearColor[3] } };
    // Medindo, nao se espera: o quadro daria sempre 16,7 ms. So aqui se sabe, porque a medida comeca depois do construtor.
    swapChainDesc.mEnableVsync = gEsperarATela && !cengine::core::profiler().on(); // aprendizado dos jogos: OFF e desperdicio de iGPU
    addSwapChain(pRenderer, &swapChainDesc, &pSwapChain);
}

// Criado junto com o swapchain e recriado junto com ele: um resize que refizesse
// so o swapchain deixaria a profundidade no tamanho velho, e o sintoma seria
// oclusao errada so depois de mexer na janela — defeito silencioso classico.
void addGameDepthBuffer(const int32_t width, const int32_t height)
{
    if (!gDepthEnabled)
    {
        return;
    }

    RenderTargetDesc depthRT = {};
    depthRT.mArraySize = 1;
    depthRT.mDepth = 1;
    depthRT.mClearValue.depth = gClearDepth;
    depthRT.mClearValue.stencil = 0;
    depthRT.mFormat = TinyImageFormat_D32_SFLOAT;
    // DEPTH_WRITE ja no nascimento, e nada mais o tira dali — por isso NAO ha
    // barreira de profundidade no `update()`, ao contrario do que a task 10
    // previa. E o que o 01_Transformations do The-Forge faz: ele so barreira o
    // render target de cor.
    depthRT.mStartState = RESOURCE_STATE_DEPTH_WRITE;
    depthRT.mWidth = (uint32_t)width;
    depthRT.mHeight = (uint32_t)height;
    depthRT.mSampleCount = SAMPLE_COUNT_1;
    depthRT.mSampleQuality = 0;
    // ON_TILE: o conteudo nao precisa sobreviver ao quadro (limpa todo quadro,
    // ninguem le depois) — em GPU tiled isso evita a escrita para a memoria.
    depthRT.mFlags = TEXTURE_CREATION_FLAG_ON_TILE;
    depthRT.pName = "Depth Buffer";
    addRenderTarget(pRenderer, &depthRT, &pDepthBuffer);
}

void removeGameDepthBuffer()
{
    if (pDepthBuffer)
    {
        removeRenderTarget(pRenderer, pDepthBuffer);
        pDepthBuffer = NULL;
    }
}

void loadGameFontSystem(const int32_t width, const int32_t height, const ReloadType loadType)
{
    FontSystemLoadDesc fontLoad = {};
    fontLoad.mColorFormat = pSwapChain->ppRenderTargets[0]->mFormat;
    fontLoad.mWidth = (uint32_t)width;
    fontLoad.mHeight = (uint32_t)height;
    fontLoad.mLoadType = loadType;
    loadFontSystem(&fontLoad);
}

} // namespace

TheForgeWindowManager::TheForgeWindowManager(const TheForgeWindowDesc& desc):
    m_desc(desc), m_width(desc.width), m_height(desc.height)
{
    // Frames in flight sao do CASCO, nao do jogo: o desc do consumidor nao tem
    // como saber quantos, entao o casco preenche.
    m_desc.sprites.frameCount = kDataBufferCount;
    m_desc.lines.frameCount = kDataBufferCount;
    m_desc.mesh.frameCount = kDataBufferCount;
    m_desc.skeleton.frameCount = kDataBufferCount;
    gDepthEnabled = m_desc.depth.enabled;
    gEsperarATela = m_desc.esperarATela;
    gClearDepth = m_desc.depth.clearDepth;
    gClearColor[0] = m_desc.clearColor[0];
    gClearColor[1] = m_desc.clearColor[1];
    gClearColor[2] = m_desc.clearColor[2];
    gClearColor[3] = m_desc.clearColor[3];
}

void TheForgeWindowManager::init()
{
    // IWindowManager::init() nao tem canal de erro; numa falha de plataforma
    // (sem GPU, sem janela) o processo loga e encerra — escopo dos jogos de
    // estudo.
    const HINSTANCE instance = GetModuleHandleW(NULL);

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = wmWndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = kWindowClass;
    if (!RegisterClassExW(&wc))
    {
        LOGF(eERROR, "[wm] RegisterClassEx falhou");
        exit(EXIT_FAILURE);
    }

    const DWORD style = WS_OVERLAPPEDWINDOW; // redimensionavel
    RECT        rect = { 0, 0, m_width, m_height };
    AdjustWindowRect(&rect, style, FALSE);

    wchar_t title[128] = {};
    MultiByteToWideChar(CP_UTF8, 0, m_desc.appName, -1, title, 127);
    gHwnd = CreateWindowExW(0, kWindowClass, title, style, CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left,
                            rect.bottom - rect.top, NULL, NULL, instance, NULL);
    if (!gHwnd)
    {
        LOGF(eERROR, "[wm] CreateWindowEx falhou");
        exit(EXIT_FAILURE);
    }

    // Cola do fontstash: monitores enumerados + gWindow apontando para o
    // nosso HWND ANTES do platformInitFontSystem (que le o DPI dali).
    if (!initWindowSystem())
    {
        LOGF(eERROR, "[wm] initWindowSystem falhou");
        exit(EXIT_FAILURE);
    }
    gWindowDesc.handle.type = WINDOW_HANDLE_TYPE_WIN32;
    gWindowDesc.handle.window = gHwnd;
    gWindow = &gWindowDesc;

    if (!platformInitFontSystem())
    {
        LOGF(eERROR, "[wm] platformInitFontSystem falhou");
        exit(EXIT_FAILURE);
    }

    if (!initGraphics())
    {
        exit(EXIT_FAILURE);
    }

    LOGF(eINFO, "[wm] The-Forge como biblioteca atras do IWindowManager (platform-theforge-common)");
    ShowWindow(gHwnd, SW_SHOW);

    // O movimento do mouse direto do aparelho, sem a aceleracao do Windows. So conta com ele preso.
    const RAWINPUTDEVICE rato = { 0x01, 0x02, 0, gHwnd };
    if (!RegisterRawInputDevices(&rato, 1, sizeof(rato)))
    {
        LOGF(eWARNING, "[wm] sem o movimento direto do mouse (erro %u): nao da para olhar em volta", (uint32_t)GetLastError());
    }
}

bool TheForgeWindowManager::initGraphics()
{
    RendererDesc settings;
    memset(&settings, 0, sizeof(settings));
    initGPUConfiguration(settings.pExtendedSettings);
    if (m_desc.registroDaTrava)
    {
        forgetrava::placa().ligar();
    }
    if (m_desc.conferirComandos && !forgeconferencia::placa().pedir())
    {
        LOGF(eWARNING, "[conferir] o Windows nao tem as 'Ferramentas graficas': nada sera conferido");
    }
    initRenderer(m_desc.appName, &settings, &pRenderer);
    if (!pRenderer)
    {
        LOGF(eERROR, "[wm] GPU sem suporte: %s", getUnsupportedGPUMsg());
        return false;
    }
    setupGPUConfigurationPlatformParameters(pRenderer, settings.pExtendedSettings);
    if (m_desc.conferirComandos)
    {
        const bool ligou = forgeconferencia::placa().iniciar(pRenderer->mDx.pDevice);
        LOGF(ligou ? eINFO : eWARNING, "[conferir] %s", ligou ? "ligado: cada comando sera conferido" : "a placa abriu sem a conferencia");
        if (ligou)
        {
            SetWindowTextW(gHwnd, L"CONFERINDO OS COMANDOS");
        }
    }
    if (!forgetrava::placa().iniciar(pRenderer->mDx.pDevice, kDataBufferCount))
    {
        LOGF(eWARNING, "[trava] a placa nao aceita anotar: se ela parar, nao se sabera onde");
    }

    QueueDesc queueDesc = {};
    queueDesc.mType = QUEUE_TYPE_GRAPHICS;
    initQueue(pRenderer, &queueDesc, &pGraphicsQueue);

    GpuCmdRingDesc cmdRingDesc = {};
    cmdRingDesc.pQueue = pGraphicsQueue;
    cmdRingDesc.mPoolCount = kDataBufferCount;
    cmdRingDesc.mCmdPerPoolCount = 1;
    cmdRingDesc.mAddSyncPrimitives = true;
    initGpuCmdRing(pRenderer, &cmdRingDesc, &gGraphicsCmdRing);

    initSemaphore(pRenderer, &pImageAcquiredSemaphore);

    initResourceLoaderInterface(pRenderer);

    // rootsigs por-app compilados pelo passo FSL (mesma receita de sempre)
    RootSignatureDesc rootDesc = {};
    INIT_RS_DESC(rootDesc, "default.rootsig", "compute.rootsig");
    initRootSignature(pRenderer, &rootDesc);

    // batchers: sprites (atlas + sampler + VB) e linhas (so VB) — ambos no-op
    // quando desligados na desc
    // O quadro deixa de ser opaco (task 09): o renderer passa a ser alcancavel
    // por quem precise montar pipeline proprio. Antes dos batchers so por
    // arrumacao — nenhum deles le o forgeframe.
    forgeframe::publish(pRenderer, kDataBufferCount);

    forgesprite::init(pRenderer, m_desc.sprites);
    forgeline::init(pRenderer, m_desc.lines);
    forgemesh::init(pRenderer, m_desc.mesh);
    forgeskeleton::init(pRenderer, m_desc.skeleton);
    if (m_desc.mesh.enabled)
    {
        forgetempo::placa().iniciar(pRenderer, pGraphicsQueue, kDataBufferCount);
    }

    // fontes: o contexto fontstash ja existe (platformInitFontSystem no
    // init()); aqui entram a fonte e os recursos de GPU do sistema
    FontDesc font = {};
    font.pFontPath = m_desc.fontPath;
    fntDefineFonts(&font, 1, &gFontID);

    FontSystemDesc fontRenderDesc = {};
    fontRenderDesc.pRenderer = pRenderer;
    if (!initFontSystem(&fontRenderDesc))
    {
        LOGF(eERROR, "[wm] initFontSystem falhou");
        return false;
    }

    addGameSwapChain(m_width, m_height);
    if (!pSwapChain)
    {
        return false;
    }
    addGameDepthBuffer(m_width, m_height);
    if (gDepthEnabled && !pDepthBuffer)
    {
        LOGF(eERROR, "[wm] depth buffer %dx%d falhou", m_width, m_height);
        return false;
    }
    if (!forgemesh::resizeScene((uint32_t)m_width, (uint32_t)m_height, gClearColor))
    {
        LOGF(eERROR, "[wm] imagem da cena %dx%d falhou", m_width, m_height);
        return false;
    }

    loadGameFontSystem(m_width, m_height, RELOAD_TYPE_ALL);

    // shader + descriptor set + pipeline dos batchers (ALL = tudo)
    ReloadDesc reloadAll = { RELOAD_TYPE_ALL };
    forgesprite::load(&reloadAll, pSwapChain->ppRenderTargets[0]->mFormat, pSwapChain->ppRenderTargets[0]->mSampleCount,
                      pSwapChain->ppRenderTargets[0]->mSampleQuality);
    forgeline::load(&reloadAll, pSwapChain->ppRenderTargets[0]->mFormat, pSwapChain->ppRenderTargets[0]->mSampleCount,
                    pSwapChain->ppRenderTargets[0]->mSampleQuality);
    // A ponte 3D recebe tambem o formato de profundidade: o pipeline dela tem
    // `pDepthState`, e sem depth target ela se desliga em vez de desenhar nada.
    forgemesh::load(&reloadAll, pSwapChain->ppRenderTargets[0]->mFormat, pSwapChain->ppRenderTargets[0]->mSampleCount,
                    pSwapChain->ppRenderTargets[0]->mSampleQuality,
                    pDepthBuffer ? pDepthBuffer->mFormat : TinyImageFormat_UNDEFINED);
    // O esqueleto NAO recebe o formato de profundidade, e a ausencia e o
    // ponto: ele desenha em overlay (ver `ForgeSkeleton.h`). Aqui ele so
    // guarda o alvo -- quem cria o pipeline dele e o `loadSkeleton` da cena,
    // porque a geometria dos ossos depende de quantas juntas o rig tem.
    forgeskeleton::load(&reloadAll, pSwapChain->ppRenderTargets[0]->mFormat,
                        pSwapChain->ppRenderTargets[0]->mSampleCount,
                        pSwapChain->ppRenderTargets[0]->mSampleQuality);

    waitForAllResourceLoads();
    return true;
}

void TheForgeWindowManager::applyPendingResize()
{
    if (!gResizePending)
    {
        return;
    }
    gResizePending = false;
    if (gResizeWidth == m_width && gResizeHeight == m_height)
    {
        return;
    }
    m_width = gResizeWidth;
    m_height = gResizeHeight;

    // Recria o swapchain no novo tamanho e recarrega a parte dependente de
    // render target — mesmo protocolo do RELOAD_TYPE_RESIZE dos apps IApp.
    // O batcher nao depende do tamanho (projecao px->NDC e por quadro) nem
    // do formato (inalterado), entao fica intocado.
    waitQueueIdle(pGraphicsQueue);
    unloadFontSystem(RELOAD_TYPE_RESIZE);
    removeSwapChain(pRenderer, pSwapChain);
    pSwapChain = NULL;
    removeGameDepthBuffer();

    addGameSwapChain(m_width, m_height);
    if (!pSwapChain)
    {
        LOGF(eERROR, "[wm] recriar swapchain %dx%d falhou", m_width, m_height);
        exit(EXIT_FAILURE);
    }
    addGameDepthBuffer(m_width, m_height);
    if (gDepthEnabled && !pDepthBuffer)
    {
        LOGF(eERROR, "[wm] recriar depth buffer %dx%d falhou", m_width, m_height);
        exit(EXIT_FAILURE);
    }
    if (!forgemesh::resizeScene((uint32_t)m_width, (uint32_t)m_height, gClearColor))
    {
        LOGF(eERROR, "[wm] recriar imagem da cena %dx%d falhou", m_width, m_height);
        exit(EXIT_FAILURE);
    }
    loadGameFontSystem(m_width, m_height, RELOAD_TYPE_RESIZE);
    waitForAllResourceLoads();

    LOGF(eINFO, "[wm] swapchain recriado: %dx%d", m_width, m_height);
}

void TheForgeWindowManager::update()
{
    // Inicio do quadro (contrato do IWindowManager >= 0.5.0): eventos de SO
    // (o WndProc alimenta a fila E o estado segurado do forgeui), resize
    // pendente e preparo do desenho — o command buffer fica ABERTO para as
    // fases do jogo desenharem via forgeui/forgesprite.
    if (const auto anterior = forgetempo::relogio().comecar(agoraEmMs(), processadorEmMs()))
    {
        anotarSeLento(*anterior);
    }
    pumpMessages();
    aplicarPonteiro(gPonteiro.decidir(forgeui::mouse().wantsCapture(), GetForegroundWindow() == gHwnd && !IsIconic(gHwnd)));
    applyPendingResize();
    acabou(forgetempo::Parte::Janela);

    acquireNextImage(pRenderer, pSwapChain, pImageAcquiredSemaphore, NULL, &gFrameImageIndex);

    gFrameElem = getNextGpuCmdRingElement(&gGraphicsCmdRing, true, 1);

    FenceStatus fenceStatus;
    getFenceStatus(pRenderer, gFrameElem.pFence, &fenceStatus);
    if (fenceStatus == FENCE_STATUS_INCOMPLETE)
        waitForFences(pRenderer, 1, &gFrameElem.pFence);
    acabou(forgetempo::Parte::Placa);

    // Antes de usar a imagem: com a placa caida, o indice dela nem e valido.
    fecharSeAPlacaCaiu(m_desc.appName);
    RenderTarget* pRenderTarget = pSwapChain->ppRenderTargets[gFrameImageIndex];

    resetCmdPool(pRenderer, gFrameElem.pCmdPool);

    gFrameCmd = gFrameElem.pCmds[0];
    beginCmd(gFrameCmd);
    forgetempo::placa().abrir(gFrameCmd, gFrameIndex);
    if (cengine::core::Profiler& medida = cengine::core::profiler(); medida.on())
    {
        const forgetempo::Desenho& d = forgetempo::relogio().ultimoDesenho(); // o de dois quadros atras
        medida.time("placa", d.quadro);
        medida.time("placa: sombra", d.sombra);
        medida.time("placa: corpos", d.corpos);
        medida.time("placa: halo", d.halo);
        medida.time("placa: tela", d.tela);
    }
    if (forgetrava::placa().abrir(gFrameCmd->mDx.pCmdList, gFrameIndex))
    {
        LOGF(eINFO, "[trava] registro ligado: no primeiro quadro a placa anotou %s", forgetrava::placa().resumo().c_str());
    }

    RenderTargetBarrier barrier = { pRenderTarget, RESOURCE_STATE_PRESENT, RESOURCE_STATE_RENDER_TARGET };
    cmdResourceBarrier(gFrameCmd, 0, NULL, 0, NULL, 1, &barrier);

    // Com `mesh.hdr` a cena se desenha a parte, e so vai para a tela no fim dela.
    RenderTarget* const pCena = forgemesh::openScene(gFrameCmd);
    RenderTarget* const pAlvo = pCena ? pCena : pRenderTarget;

    BindRenderTargetsDesc bindRenderTargets = {};
    bindRenderTargets.mRenderTargetCount = 1;
    bindRenderTargets.mRenderTargets[0] = { pAlvo, LOAD_ACTION_CLEAR };
    // Sem pedido, vale a cor com que o swapchain foi criado (a da desc).
    bindRenderTargets.mRenderTargets[0].mOverrideClearValue =
        forgeframe::takeClearColor(bindRenderTargets.mRenderTargets[0].mClearValue) ? 1 : 0;
    // Sem depth ligado isto e `{ NULL, LOAD_ACTION_DONTCARE }`, exatamente como
    // antes da task 10 — os jogos 2D nao mudam um byte.
    bindRenderTargets.mDepthStencil = { pDepthBuffer, pDepthBuffer ? LOAD_ACTION_CLEAR : LOAD_ACTION_DONTCARE };
    cmdBindRenderTargets(gFrameCmd, &bindRenderTargets);
    cmdSetViewport(gFrameCmd, 0.0f, 0.0f, (float)pRenderTarget->mWidth, (float)pRenderTarget->mHeight, 0.0f, 1.0f);
    cmdSetScissor(gFrameCmd, 0, 0, pRenderTarget->mWidth, pRenderTarget->mHeight);

    // O quadro fica visivel de fora (task 09) DEPOIS de o alvo estar ligado e o
    // viewport posto: quem ler o `forgeframe` ja recebe um quadro em que da para
    // desenhar, e nao um meio-quadro.
    forgeframe::Target frameTarget = {};
    frameTarget.colorFormat = pAlvo->mFormat;
    frameTarget.depthFormat = pDepthBuffer ? pDepthBuffer->mFormat : TinyImageFormat_UNDEFINED;
    frameTarget.sampleCount = pRenderTarget->mSampleCount;
    frameTarget.sampleQuality = pRenderTarget->mSampleQuality;
    frameTarget.width = pRenderTarget->mWidth;
    frameTarget.height = pRenderTarget->mHeight;
    forgeframe::beginFrame(gFrameCmd, frameTarget, gFrameIndex, pAlvo, pDepthBuffer);
    if (pCena)
    {
        forgeframe::drawSceneApart(pRenderTarget, forgemesh::detalhe::levarParaATela);
    }

    forgesprite::begin(gFrameCmd, (float)pRenderTarget->mWidth, (float)pRenderTarget->mHeight, gFrameIndex);
    forgeline::begin(gFrameCmd, (float)pRenderTarget->mWidth, (float)pRenderTarget->mHeight, gFrameIndex);
    // A ponte 3D nao recebe largura/altura: ela nao projeta de pixels, recebe
    // matriz. E a diferenca entre as tres pontes 2D e esta, em uma assinatura.
    forgemesh::begin(gFrameCmd, gFrameIndex);
    forgeskeleton::begin(gFrameCmd, gFrameIndex);
    forgeui::beginDraw(gFrameCmd, (float)pRenderTarget->mWidth, (float)pRenderTarget->mHeight, gFontID);
}

void TheForgeWindowManager::present()
{
    // Fim do quadro (task 16 da cengine): a cauda dos lotes (sprites e linhas),
    // fecha o command buffer que as fases desenharam, submete e apresenta. Roda
    // inclusive no ultimo quadro.
    acabou(forgetempo::Parte::Jogo);
    if (forgeframe::sceneIsApart())
    {
        forgeframe::enterOverlay(); // o quadro que nao teve texto: a cena ainda nao foi para a tela
    }
    forgesprite::flush();
    forgeline::flush();
    forgemesh::end();
    forgeskeleton::end();

    RenderTarget* pRenderTarget = pSwapChain->ppRenderTargets[gFrameImageIndex];

    cmdBindRenderTargets(gFrameCmd, NULL);

    RenderTargetBarrier barrier = { pRenderTarget, RESOURCE_STATE_RENDER_TARGET, RESOURCE_STATE_PRESENT };
    cmdResourceBarrier(gFrameCmd, 0, NULL, 0, NULL, 1, &barrier);

    forgetrava::placa().fechar();
    forgetempo::placa().fechar(gFrameCmd);
    endCmd(gFrameCmd);

    FlushResourceUpdateDesc flushUpdateDesc = {};
    flushUpdateDesc.mNodeIndex = 0;
    flushResourceUpdates(&flushUpdateDesc);
    Semaphore* waitSemaphores[2] = { flushUpdateDesc.pOutSubmittedSemaphore, pImageAcquiredSemaphore };

    QueueSubmitDesc submitDesc = {};
    submitDesc.mCmdCount = 1;
    submitDesc.mSignalSemaphoreCount = 1;
    submitDesc.mWaitSemaphoreCount = TF_ARRAY_COUNT(waitSemaphores);
    submitDesc.ppCmds = &gFrameCmd;
    submitDesc.ppSignalSemaphores = &gFrameElem.pSemaphore;
    submitDesc.ppWaitSemaphores = waitSemaphores;
    submitDesc.pSignalFence = gFrameElem.pFence;
    queueSubmit(pGraphicsQueue, &submitDesc);
    if (forgetrava::placa().quedaPedida())
    {
        forgetrava::derrubar(pRenderer->mDx.pDevice);
    }
    fecharSeAPlacaCaiu(m_desc.appName); // o `queuePresent` esperaria cinco segundos
    acabou(forgetempo::Parte::Envio);

    QueuePresentDesc presentDesc = {};
    presentDesc.mIndex = (uint8_t)gFrameImageIndex;
    presentDesc.mWaitSemaphoreCount = 1;
    presentDesc.pSwapChain = pSwapChain;
    presentDesc.ppWaitSemaphores = &gFrameElem.pSemaphore;
    presentDesc.mSubmitDone = true;
    queuePresent(pGraphicsQueue, &presentDesc);
    acabou(forgetempo::Parte::Tela);

    forgeframe::endFrame(); // o `cmd()` volta a ser NULL fora do quadro
    gFrameCmd = NULL;
    gFrameIndex = (gFrameIndex + 1) % kDataBufferCount;
}

bool TheForgeWindowManager::shouldClose() const { return gCloseRequested; }

void TheForgeWindowManager::cleanup()
{
    waitQueueIdle(pGraphicsQueue);

    ReloadDesc reloadAll = { RELOAD_TYPE_ALL };
    forgesprite::unload(&reloadAll);
    forgeline::unload(&reloadAll);
    forgemesh::unload(&reloadAll);
    forgeskeleton::unload(&reloadAll);

    unloadFontSystem(RELOAD_TYPE_ALL);
    exitFontSystem();

    forgesprite::exit();
    forgeline::exit();
    forgemesh::exit();
    forgeskeleton::exit();
    forgeanim::exit(); // no-op se a cena nao carregou nada

    forgetempo::placa().sair();
    forgetrava::placa().sair();
    if (forgeconferencia::placa().ligada())
    {
        anotarConferencia();
        LOGF(eINFO, "[conferir] ao fechar: %s", forgeconferencia::placa().resumo().c_str());
        forgeconferencia::placa().sair();
    }
    removeGameDepthBuffer();
    removeSwapChain(pRenderer, pSwapChain);
    exitGpuCmdRing(pRenderer, &gGraphicsCmdRing);
    exitSemaphore(pRenderer, pImageAcquiredSemaphore);

    exitRootSignature(pRenderer);
    exitResourceLoaderInterface(pRenderer);

    exitQueue(pRenderer, pGraphicsQueue);
    exitRenderer(pRenderer);
    exitGPUConfiguration();
    forgeframe::unpublish();
    pRenderer = NULL;

    platformExitFontSystem();
    exitWindowSystem();

    soltarPonteiro();
    DestroyWindow(gHwnd);
    gHwnd = NULL;
    UnregisterClassW(kWindowClass, GetModuleHandleW(NULL));
}
