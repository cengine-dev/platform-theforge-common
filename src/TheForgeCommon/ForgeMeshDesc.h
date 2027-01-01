#pragma once

// A DESC da ponte 3D, separada do `ForgeMesh.h` de proposito.
//
// O `TheForgeWindowDesc` precisa da `MeshBatcherDesc` por valor, e o
// `TheForgeWindowManager.h` e incluido pelo `main` de todo jogo do ecossistema.
// Se a desc morasse no `ForgeMesh.h`, todo consumidor receberia junto o
// `Common_3/Graphics/FSL/defaults.h` -- que despeja 20 macros na unidade de
// traducao, entre elas `CAT`, `VARNAME` e `DESCRIPTOR_TABLE`.
//
// **Isso nao seria uma adicao pura.** Macro generica em cabecalho de uso geral e
// a mesma familia de problema que fechou a task 09: uma mudanca que parece
// aditiva no codigo e obriga o consumidor a mudar. Os irmaos 2D nao tem esta
// questao porque a implementacao deles mora num `.cpp`, e la o `defaults.h`
// fica confinado.
//
// Quem chama `loadMesh`/`draw` inclui o `ForgeMesh.h` e aceita o `defaults.h`
// junto -- escolha de quem desenha 3D, e nao imposicao a quem desenha 2D.
//
// **Nada daqui pode usar o `Vec3` da engine** (task 31): os projetos antigos incluem
// este arquivo e nao tem a `math3d` no caminho. O que tem posicao ou direcao mora no
// `ForgeMeshCena.h`.

#include <cstdint>

namespace forgemesh {

/// Identificador de uma malha carregada. `kSemMalha` e o "nao carregou".
using Handle = uint32_t;
inline constexpr Handle kSemMalha = 0xffffffffu;

// Configuracao da ponte — fornecida pelo jogo na montagem do casco.
struct MeshBatcherDesc
{
    /// false DESLIGA: nenhum shader, pipeline ou buffer e criado, e todas as
    /// funcoes viram no-op. Mesmo espirito do `atlasPath` nulo do forgesprite e
    /// do `enabled` do forgeline.
    ///
    /// **Ligar isto exige `depth.enabled` tambem.** Malha 3D sem profundidade e
    /// ordem do pintor, que e exatamente o que a task 10 substituiu -- o `load`
    /// recusa e loga, em vez de desenhar algo plausivel e errado.
    bool enabled = false;

    /// Quantos objetos podem ser desenhados por quadro.
    ///
    /// Cada um custa 92 bytes por quadro em voo: com 1024 sao 188 KB ao todo. Estourou, dropa o desenho e loga uma vez -- e o `Stats::dropped` diz
    /// quanto sumiu, porque **corpo que some sem erro visivel e o pior jeito de
    /// errar**.
    uint32_t maxInstances = 1024;

    /// Quantas malhas distintas podem estar carregadas ao mesmo tempo.
    uint32_t maxMeshes = 16;

    /// Quantos materiais distintos. O `+1` do padrao (mapas brancos/planos)
    /// e reservado pelo modulo, e nao conta aqui.
    uint32_t maxMaterials = 16;

    /// Liga a malha DEFORMADA (task 14): `loadSkinnedMesh` e `drawSkinned`.
    /// Desligada, o segundo shader e o segundo pipeline nao sao criados.
    bool skinning = false;

    /// Quantas matrizes de junta cabem num quadro, somando todos os corpos
    /// animados. 1024 sao 20 personagens de 50 juntas. Estourou, o corpo e
    /// dropado e contado em `Stats::dropped`.
    uint32_t maxJuntas = 1024;

    /// O lado do mapa de SOMBRA, em pontos (task 24). **Zero desliga:** nenhum
    /// mapa e nenhum pipeline sao criados. 2048 serve para uma arena de ~20 m.
    /// Ligado, ainda e a cena quem diz onde ha sombra, com `setShadow`.
    uint32_t shadowMapSize = 0;

    /// O lado de um SEGUNDO mapa, para o que esta longe (task 48). Zero desliga, e nada
    /// se paga. Serve a quem olha ao longe: o primeiro mapa fica pequeno e nitido em volta de quem
    /// olha, e este cobre o resto. Tudo o que faz sombra e desenhado nos dois.
    uint32_t farShadowMapSize = 0;

    /// Quantos billboards (particulas) cabem num quadro (task 26). Zero desliga.
    uint32_t maxBillboards = 0;

    /// A luz da cena pode passar de 1 sem ser cortada, e o `setTone` diz como ela chega a tela
    /// (task 43). **Nao e a tela HDR** dos monitores.
    ///
    /// Custa uma imagem do tamanho da janela, com 4 bytes por ponto, e uma passada por ela a cada
    /// quadro. Desligado, nada disso existe e a cena se desenha direto na tela.
    bool hdr = false;

    /// A imagem do `hdr` com 16 bits por canal em vez de 11 (task 55). Pesa o dobro. A diferenca e de ate 3 niveis em 255,
    /// nos tons claros: so se liga se um degrade largo, como um ceu, aparecer em faixas.
    bool hdrPreciso = false;

    /// O que passa do teto da tela ganha um brilho em volta, e o `setHalo` o ajusta (task 44).
    /// Liga o `hdr` junto: sem ele nada passa do teto.
    ///
    /// Custa mais um terco da imagem do `hdr`, e nove passadas em imagens menores que a janela.
    bool halo = false;

    /// Frames in flight do casco. Preenchido pelo casco, nao pelo jogo.
    uint32_t frameCount = 2;
};

/// A luz AMBIENTE -- o World do Blender.
///
/// E o que impede o lado escuro de ser preto puro. Uma direcional sozinha deixa
/// metade de qualquer corpo em preto absoluto, e preto absoluto nao acontece em
/// lugar nenhum fora de um vacuo.
struct Ambient
{
    float color[3] = { 0.1f, 0.1f, 0.12f };
    float intensity = 1.0f;
};

/// Identificador de um material carregado. `kSemMaterial` usa os mapas padrao
/// (cor branca, normal plana) -- que NAO e um caso de erro, e sim o material
/// mais simples que existe.
using MaterialHandle = uint32_t;
inline constexpr MaterialHandle kSemMaterial = 0xffffffffu;

/// Um material: dois mapas e um fator (task 12).
///
/// **Caminho de arquivo COM extensao**, relativo ao `RD_TEXTURES` do
/// PathStatement do jogo -- ex.: `"textura/albedo.tex"`. O
/// `AssetPipelineCmd -pt` produz `.tex` (contentor DDS), e nao `.dds`; e o
/// `TextureLoadDesc` do The-Forge usa o nome como esta (o precedente e o
/// `28_Skinning`, com `"Stormtrooper_D.tex"`).
///
/// **Nulo nao e erro.** Sem `baseColorPath`, o mapa e branco 1x1 e sobra o
/// `baseColorFactor`; sem `normalPath`, o mapa e plano 1x1 e sobra a normal do
/// vertice. Nenhum `if` no shader, nenhuma variante de pipeline -- e assim que
/// *"material sem mapa e um valor constante, nao um erro"* se realiza.
struct MaterialDesc
{
    const char* baseColorPath = nullptr;
    const char* normalPath = nullptr;

    /// Multiplica o mapa de cor. Sozinho, e o material sem textura.
    float baseColorFactor[3] = { 1.0f, 1.0f, 1.0f };

    /// Abaixo de 1 o corpo e TRANSPARENTE (task 25), e o alfa do mapa de cor passa
    /// a contar. Ele e desenhado depois dos opacos, do mais longe para o mais
    /// perto, e nao faz sombra.
    ///
    /// A ordem e por OBJETO, pela origem dele: dois transparentes que se atravessam
    /// saem errados numa parte.
    float opacity = 1.0f;
};

/// O modo de CONFERENCIA, ate a task 19 transforma-lo em variante de pipeline.
///
/// `usarMaterial = false` faz a cor voltar a ser a normal do VERTICE
/// (`n * 0.5 + 0.5`), que e o instrumento com que os degraus 04, 05 e 06 do
/// `diorama` conferiram malha, orientacao e iluminacao. Ele existe para separar
/// as perguntas: *"a malha esta certa?"* e *"o material esta certo?"* nao podem
/// depender uma da outra.
struct ModoDeConferencia
{
    bool usarMaterial = true;
    /// `false` desenha tambem o que esta fora da vista (task 49). A imagem tem de ser a mesma.
    bool descartar = true;
};

// Contadores do quadro ANTERIOR (fechados no `begin()` seguinte).
struct Stats
{
    uint32_t draws = 0;      // pedidos pela cena
    uint32_t comandos = 0; // em quantos comandos a placa os recebeu: iguais vao juntos
    uint32_t foraDaVista = 0; // destes, os que nao foram a placa: ninguem os veria
    uint32_t dropped = 0; // objetos e billboards perdidos por lote cheio
    uint32_t sombras = 0; // objetos desenhados nos mapas de sombra: com dois mapas, cada um conta duas vezes
    uint32_t billboards = 0;
    uint32_t luzes = 0;       // pontuais que iluminaram o quadro
    uint32_t luzesDeFora = 0; // apareceriam, e nao couberam
    uint32_t instanceCapacity = 0;
    uint32_t juntas = 0; // matrizes de junta gastas pelos corpos animados

    // De AGORA, e nao do quadro anterior: quantos recursos estao carregados, e
    // quantos ja foram liberados e esperam a GPU terminar de usa-los.
    uint32_t malhas = 0;
    uint32_t materiais = 0;
    uint32_t esperandoGpu = 0;

    // Malhas, materiais e texturas pedidos que nao carregaram, desde que o casco abriu.
    // O log diz quais. Sem material o corpo sai BRANCO, o que parece uma escolha: quem
    // desenha um jogo mostra este numero na tela.
    uint32_t falhas = 0;
};

} // namespace forgemesh
