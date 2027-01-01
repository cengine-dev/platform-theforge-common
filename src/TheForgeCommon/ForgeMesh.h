#pragma once

// ForgeMesh — **o quarto irmao das pontes de desenho** (task 11), e o primeiro
// que desenha em TRES dimensoes.
//
//   forgeui      texto
//   forgesprite  quads texturizados
//   forgeline    linhas e triangulos 2D
//   forgemesh    malha 3D vinda de um `.bin` do AssetPipelineCmd   <- este
//
// ## A diferenca que muda tudo
//
// As tres pontes 2D recebem posicao **ja em NDC**: quem calcula onde o vertice
// cai na tela e a CPU, todo quadro, vertice a vertice. O `line.vert.fsl` diz
// isso por escrito -- *"sem SRT: este shader nao le recurso nenhum"*.
//
// Esta ponte recebe **uma matriz**. A geometria sobe uma vez para a GPU, fica
// la, e o que viaja por quadro sao 64 bytes por objeto.
//
// **O custo de nao ter isto foi medido.** O Vigil pedia
// `GEOMETRY_LOAD_FLAG_SHADOWED` para trazer a malha de volta para a CPU --
// ignorando os vertex buffers que o `loadGeometry` ja tinha enchido --,
// reprojetava tudo a cada quadro e empurrava o resultado pelo vertex buffer
// dinamico do `forgeline`. Dai vinham a projecao a mao, o descarte de face a
// mao, a iluminacao a mao e o teto de lote (`Stats::dropped`), que so existia
// por causa disso. Sao 684 linhas em `ForgeMalha.h` que esta ponte substitui.
//
// ## A LUZ e da CENA, e nao do objeto (task 13)
//
// `setLight` e `setAmbient` valem para o quadro inteiro, como o `setCamera`.
// Dois corpos na mesma cena reagem a mesma luz **sem cada um carregar o seu
// rig** -- que e exatamente o que o Vigil nao conseguia fazer, porque a
// iluminacao dele era um conjunto de numeros ajustados a mao dentro do laco de
// desenho de um corpo so.
//
// Uma direcional, uma ambiente e poucas pontuais, e nao um sistema de luzes: quantas luzes
// uma cena tem e decisao de JOGO, e o casco nao opina sobre isso.
//
// ## Duas regras que ele NAO compartilha com os irmaos 2D
//
// **1. Nao ha lote.** Um `draw` = um `cmdDrawIndexed`. Batching existe para
// amortizar a chamada quando cada primitiva e minuscula; uma malha nao e
// minuscula, e cada uma tem matriz propria. As duas coisas resolvem problemas
// opostos.
//
// **1b. O `draw` ENFILEIRA, e a GPU so desenha no fim da cena** (task 24): a
// sombra e desenhada antes de tudo, e os transparentes depois dos opacos. A
// ordem em que a cena chama nao importa. Quem gravar comando proprio pelo
// `forgeframe::cmd()` no meio da cena grava ANTES das malhas.
//
// **2. Ele desenha ANTES do overlay, e nunca depois.** As pontes 2D chamam
// `forgeframe::enterOverlay()` no primeiro desenho do quadro, e a partir dali o
// quadro nao tem mais profundidade (ver `ForgeFrame.h`). Esta ponte **nao**
// chama -- ela e quem usa o passe com depth. Consequencia pratica para a cena:
// desenhe a malha primeiro, o HUD depois. Que e a ordem que toda cena deste
// ecossistema ja usa.
//
// ## Por que isto e SO um cabecalho
//
// Mesma razao do `ForgeFrame.h`, e ela agora e regra do repo: **o casco nao e
// biblioteca com alvo de build.** Cada jogo enumera os `.cpp` do casco no
// proprio `.vcxproj`, entao um `.cpp` novo aqui nao e aditivo -- e uma edicao
// obrigatoria em 8+ projetos que ja existem. Foi assim que a 0.16.0 quebrou o
// link de todo mundo. Estado em variavel `inline` (C++17): uma instancia por
// programa, zero unidade de traducao nova.

#if !defined(THEFORGE_COMMON_3D)
#error "O ForgeMesh.h precisa de <TheForgeCommon3D>true</TheForgeCommon3D> no .vcxproj, antes do Import do TheForgeCommon.props"
#endif

// Os assuntos, cada um num cabecalho interno (task 32).
#include "ForgeMeshFila.h"
#include "ForgeMeshPipelines.h"
#include "ForgeMeshRecursos.h"

namespace forgemesh {

// --- ciclo de vida (chamado pelo casco da plataforma) ---

inline void init(Renderer* renderer, const MeshBatcherDesc& desc)
{
    detalhe::gRenderer = renderer;
    detalhe::gDesc = desc;
    detalhe::gDesc.hdr = desc.hdr || desc.halo;
    detalhe::gEnabled = desc.enabled && renderer != NULL;
    if (!detalhe::gEnabled)
    {
        return;
    }
    detalhe::gAlocado = true;
    detalhe::gFalhas = 0;

    detalhe::gVagasDeMalha.iniciar(desc.maxMeshes);
    detalhe::gVagasDeMaterial.iniciar(desc.maxMaterials);
    detalhe::gMaterialTransparente.assign(desc.maxMaterials, false);
    detalhe::gOpacosDoQuadro.reserve(desc.maxInstances);
    detalhe::gOrdemDaSombra.reserve(desc.maxInstances);
    detalhe::gTransparentesDoQuadro.reserve(desc.maxInstances);
    forgebillboard::iniciar(desc.maxBillboards, desc.frameCount);

    detalhe::gMalhas = (Geometry**)tf_calloc(desc.maxMeshes, sizeof(Geometry*));
    detalhe::gDadosDeSkin = (GeometryData**)tf_calloc(desc.maxMeshes, sizeof(GeometryData*));
    detalhe::gNomesDeMalha.assign(desc.maxMeshes, {});
    detalhe::gEsferasDeMalha.assign(desc.maxMeshes, {});

    detalhe::gTexturas = (Texture**)tf_calloc(desc.maxMaterials * 2u, sizeof(Texture*));
}

inline void exit()
{
    // **`gAlocado`, e nao `gEnabled`.** Ver a declaracao dos dois: uma ponte que
    // o `load()` desligou continua tendo o que liberar.
    if (!detalhe::gAlocado)
    {
        return;
    }
    detalhe::soltarCena();
    // As malhas sao liberadas aqui: quem chamou `loadMesh` durante a carga da
    // cena nao tem como saber a ordem de teardown do casco, e vazar Geometry no
    // fim do processo esconderia vazamento de verdade em ferramenta de leak.
    //
    // Todas as vagas, inclusive as que esperavam a GPU: o casco ja a deixou ociosa.
    for (uint32_t i = 0; i < detalhe::gVagasDeMalha.capacidade(); ++i)
    {
        detalhe::soltarMalha(i);
    }
    for (uint32_t i = 0; i < detalhe::gVagasDeMaterial.capacidade(); ++i)
    {
        detalhe::soltarMaterial(i);
    }
    tf_free(detalhe::gMalhas);
    tf_free(detalhe::gDadosDeSkin);
    tf_free(detalhe::gTexturas);
    detalhe::gMalhas = NULL;
    detalhe::gDadosDeSkin = NULL;
    detalhe::gTexturas = NULL;
    detalhe::gVagasDeMalha.iniciar(0);
    detalhe::gVagasDeMaterial.iniciar(0);
    forgeframe::detalhe::gBeforeOverlay = NULL;
    detalhe::gRenderer = NULL;
    detalhe::gEnabled = false;
    detalhe::gAlocado = false;
}

inline void begin(Cmd* cmd, const uint32_t frameIndex)
{
    if (!detalhe::gEnabled)
    {
        return;
    }
    // O casco ja esperou a GPU terminar o quadro que usava este `frameIndex`: o
    // que foi aposentado naquela epoca pode ser solto.
    detalhe::gVagasDeMalha.passarQuadro(detalhe::soltarMalha);
    detalhe::gVagasDeMaterial.passarQuadro(detalhe::soltarMaterial);

    detalhe::gCmd = cmd;
    detalhe::gFrameIndex = frameIndex;
    detalhe::gUsadas = 0;
    detalhe::gJuntasUsadas = 0;
    detalhe::gOpacosDoQuadro.clear();
    detalhe::gTransparentesDoQuadro.clear();
    detalhe::gLuzesPontuais.clear();
    forgebillboard::detalhe::gFila.clear();
    detalhe::gFilaExecutada = false;
    forgeframe::detalhe::gBeforeOverlay = detalhe::executarFila;

    detalhe::gLastFrame = detalhe::gCurrent;
    detalhe::gCurrent = {};
}

inline void end()
{
    detalhe::executarFila(); // o quadro que nao teve overlay
    detalhe::gCmd = NULL;
}

// --- desenho (modo imediato, dentro do quadro) ---

/// A camera do quadro: `projecao * vista`. Vale ate a proxima chamada.
///
/// Camera, luz, ambiente, sombra e modo valem para o QUADRO INTEIRO: vao a GPU no
/// fim da cena, e o ultimo valor posto e o que conta. A ordem em relacao aos
/// `draw` nao importa.
inline void setCamera(const mat4& viewProj)
{
    if (detalhe::gEnabled)
    {
        detalhe::gViewProj = viewProj;
    }
}

/// A luz direcional da cena. Vale ate a proxima chamada.
///
/// `direction` e **para onde a luz viaja** (a convencao do Blender); a negacao
/// e a normalizacao acontecem aqui dentro, uma vez por chamada, e nao por pixel.
inline void setLight(const DirectionalLight& luz)
{
    if (detalhe::gEnabled)
    {
        detalhe::gLuz = luz;
    }
}

/// A ambiente com duas cores: a que vem do ceu e a que volta do chao (task 45). Uma
/// face para cima recebe a do ceu, uma para baixo a do chao, e uma de pe, metade de cada.
///
/// E o que distingue as faces na SOMBRA, onde uma cor so deixa todas iguais. Vale ate a proxima
/// chamada de qualquer uma das duas.
inline void setAmbient(const Ambient& ceu, const Ambient& chao)
{
    if (detalhe::gEnabled)
    {
        detalhe::gCeu = ceu;
        detalhe::gChao = chao;
    }
}

/// A luz ambiente da cena, de uma cor so. Vale ate a proxima chamada.
inline void setAmbient(const Ambient& ambiente) { setAmbient(ambiente, ambiente); }

/// Acende uma luz pontual NESTE quadro (task 27). Como o `draw`: chamar todo quadro, antes do primeiro texto.
///
/// Pode pedir quantas quiser: ficam as `kMaxLuzesPontuais` que mais aparecem.
inline void addPointLight(const PointLight& luz)
{
    if (detalhe::gEnabled && detalhe::gCmd != NULL && !detalhe::gFilaExecutada)
    {
        detalhe::gLuzesPontuais.push_back(luz);
    }
}

/// Onde ha sombra (task 24). Vale ate a proxima chamada; raio
/// zero desliga. Exige `mesh.shadowMapSize` na desc.
///
/// A luz e a do `setLight`. Todo corpo opaco faz e recebe sombra.
///
/// `longe` e um segundo lugar, maior, com um mapa so dele (task 48): onde `area` nao
/// chega vale ele, e na borda os dois se misturam. Exige `mesh.farShadowMapSize`.
inline void setShadow(const AreaDeSombra& area, const AreaDeSombra& longe = {})
{
    if (detalhe::gEnabled)
    {
        const bool semPerto = area.radius > 0.0f && detalhe::gDesc.shadowMapSize == 0;
        const bool semLonge = longe.radius > 0.0f && detalhe::gDesc.farShadowMapSize == 0;
        if ((semPerto || semLonge) && !detalhe::gSombraDesligadaLogado)
        {
            LOGF(eWARNING, "[forgemesh] setShadow com mesh.%s zero - falta sombra na cena", semPerto ? "shadowMapSize" : "farShadowMapSize");
            detalhe::gSombraDesligadaLogado = true;
        }
        detalhe::gMapasDeSombra[detalhe::kPerto].area = area;
        detalhe::gMapasDeSombra[detalhe::kLonge].area = longe;
    }
}

/// Como a luz vira cor na tela (task 43, EXPERIMENTAL). Vale ate a proxima chamada, e so com
/// `mesh.hdr` na desc.
inline void setTone(const Tone& tom)
{
    if (detalhe::gEnabled)
    {
        detalhe::gTom = tom;
    }
}

/// O brilho em volta da luz forte (task 44). Vale ate a proxima chamada, e so com
/// `mesh.halo` na desc.
inline void setHalo(const Halo& halo)
{
    if (detalhe::gEnabled)
    {
        detalhe::gHalo = halo;
    }
}

/// O modo de conferencia (`usarMaterial = false` devolve a normal do vertice
/// como cor). Ate a task 19 transforma-lo em variante de pipeline.
inline void setModoDeConferencia(const ModoDeConferencia& modo)
{
    if (detalhe::gEnabled)
    {
        detalhe::gModo = modo;
    }
}

/// Desenha uma malha com a matriz de modelo dada.
///
/// A unica conta por objeto que a CPU faz e escrever essa matriz. Comparar com o
/// Vigil, que fazia uma conta por VERTICE.
inline void draw(const Handle h, const mat4& model, const MaterialHandle material = kSemMaterial)
{
    detalhe::desenhar(h, model, material, NULL, 0);
}

/// Desenha uma malha deformada por um esqueleto (task 14).
///
/// `juntas` sao as matrizes em espaco de MODELO, na ordem do esqueleto: o que o
/// `forgeanim::jointMatrices` devolve. Este modulo nao conhece o `forgeanim`;
/// quem produzir matrizes de outro jeito usa o mesmo caminho.
inline void drawSkinned(const Handle h, const mat4& model, const mat4* juntas, const uint32_t quantasJuntas,
                        const MaterialHandle material = kSemMaterial)
{
    // Um corpo na pose de repouso parece um personagem parado. Os dois jeitos de
    // cair nela sem querer tem de falar.
    const bool malhaSimples =
        detalhe::gVagasDeMalha.vale(h) && detalhe::gDadosDeSkin[TabelaDeRecursos::vagaDe(h)] == NULL;
    if (detalhe::gEnabled && (malhaSimples || juntas == NULL) && !detalhe::gSkinInvalidoLogado)
    {
        LOGF(eWARNING, "[forgemesh] drawSkinned %s - fica a pose de repouso",
             malhaSimples ? "com malha do loadMesh (use loadSkinnedMesh)" : "sem matrizes (o ator e valido?)");
        detalhe::gSkinInvalidoLogado = true;
    }
    detalhe::desenhar(h, model, material, juntas, quantasJuntas);
}

/// Um circulo macio virado para a camera (task 26). Exige
/// `mesh.maxBillboards` na desc. Uma parede na frente esconde; nao faz sombra.
inline void drawBillboard(const Billboard& b)
{
    if (!detalhe::gEnabled || detalhe::gCmd == NULL)
    {
        return;
    }
    if (detalhe::gFilaExecutada || !forgebillboard::enfileirar(b))
    {
        if (!detalhe::gBillboardEstouradoLogado)
        {
            LOGF(eWARNING, "[forgemesh] billboard dropado: passou de maxBillboards (%u), ou veio depois do HUD",
                 detalhe::gDesc.maxBillboards);
            detalhe::gBillboardEstouradoLogado = true;
        }
        ++detalhe::gCurrent.dropped;
        return;
    }
    ++detalhe::gCurrent.billboards;
}

// --- as mesmas, com a matriz da engine (task 36) ---

inline void setCamera(const cengine::math3d::Mat4& viewProj) { setCamera(deColunaMaior(viewProj.m)); }

inline void draw(const Handle h, const cengine::math3d::Mat4& model, const MaterialHandle material = kSemMaterial)
{
    draw(h, deColunaMaior(model.m), material);
}

/// As juntas continuam a ser as do `forgeanim`.
inline void drawSkinned(const Handle h, const cengine::math3d::Mat4& model, const mat4* juntas,
                        const uint32_t quantasJuntas, const MaterialHandle material = kSemMaterial)
{
    drawSkinned(h, deColunaMaior(model.m), juntas, quantasJuntas, material);
}

inline Stats lastFrameStats()
{
    // O teto e respondido na LEITURA, e nao acumulado: assim o primeiro quadro
    // ja devolve um teto valido em vez de zero. Mesma escolha do forgeline.
    Stats stats = detalhe::gLastFrame;
    stats.instanceCapacity = detalhe::gDesc.maxInstances;
    stats.malhas = detalhe::gVagasDeMalha.vivos();
    stats.materiais = detalhe::gVagasDeMaterial.vivos();
    stats.esperandoGpu = detalhe::gVagasDeMalha.esperando() + detalhe::gVagasDeMaterial.esperando();
    stats.falhas = detalhe::gFalhas;
    return stats;
}

} // namespace forgemesh
