#pragma once

// ForgeMeshCena — o que a cena 3D tem de posicao e direcao: luzes e billboards
// (task 31).
//
// Separado do `ForgeMeshDesc.h` porque usa o `Vec3` da engine, e aquele e incluido
// por projetos que nao tem a `math3d`. Sem The-Forge, para ser testado no CI.

#include <cengine/math3d/Math.hpp>

#include <cstdint>

namespace forgemesh {

/// A luz DIRECIONAL da cena (task 13) -- o Sun do Blender.
///
/// **`direction` e para onde a luz VIAJA**, que e a convencao do Blender (o Sun
/// emite ao longo do `-Z` local dele) e a que os `.txt` de captura do `diorama`
/// gravam. O `forgemesh` nega e normaliza internamente, uma vez por quadro;
/// quem chama nao precisa saber que o shader quer o sentido oposto.
///
/// Trocar o sentido nao da erro: **ilumina exatamente as faces erradas**, e a
/// imagem continua parecendo uma imagem iluminada.
struct DirectionalLight
{
    cengine::math3d::Vec3 direction = { 0.0f, -1.0f, 0.0f }; // de cima para baixo
    float                 color[3] = { 1.0f, 1.0f, 1.0f };
    float                 intensity = 1.0f;
};

/// Uma luz PONTUAL: uma bola de fogo, uma tocha (task 27).
///
/// Ilumina para todo lado e **nao faz sombra**: atravessa parede. Vale so para o
/// quadro em que foi pedida.
struct PointLight
{
    cengine::math3d::Vec3 position = {};
    float color[3] = { 1.0f, 1.0f, 1.0f };
    /// Na unidade da `DirectionalLight`, medida encostada na luz. A 1 m sobra
    /// metade; a 3 m, um decimo.
    float intensity = 10.0f;
    /// Onde ela chega a zero. **Pequeno e melhor:** e por ele que se decide quais
    /// luzes ficam quando passam de `kMaxLuzesPontuais`.
    float range = 6.0f;
};

/// Quantas luzes pontuais iluminam um quadro. Passando disto ficam as que mais
/// aparecem, e `Stats::luzesDeFora` conta o resto.
inline constexpr uint32_t kMaxLuzesPontuais = 8;

/// Como a luz da cena vira cor na tela, com `mesh.hdr` ligado (task 43).
///
/// O padrao so mexe no que passa de `knee`: as cores comuns saem como sairiam sem ele.
struct Tone
{
    /// Multiplica toda a luz, como a abertura de uma camera.
    float exposure = 1.0f;
    /// Onde a compressao comeca, de 0 a 1. Menor suaviza mais cedo, e escurece os tons claros
    /// comuns. **Em 1 nada se comprime:** o que passa e cortado, como sem `hdr`.
    float knee = 0.8f;
};

/// O brilho em volta do que e mais claro que a tela, com `mesh.halo` ligado (task 44).
struct Halo
{
    /// Onde comeca, ja com a exposicao. Em 1, so o que passa do teto da tela brilha. Uma cor
    /// comum, mesmo ao sol, fica de fora.
    float threshold = 1.0f;
    /// **Zero desliga,** e a placa nao faz nada por ele.
    float strength = 1.0f;
    /// De 0, colado em quem brilha, a 1, espalhado pela tela.
    float size = 0.8f;
};

/// Um circulo macio virado para a camera (task 26).
struct Billboard
{
    cengine::math3d::Vec3 position = {};
    float radius = 0.1f;
    /// Com `mesh.hdr` pode passar de 1, e e assim que uma chama tem halo.
    float color[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    /// 1 SOMA luz ao que esta atras (faisca); 0 COBRE (poeira). Entre os dois,
    /// mistura.
    float glow = 0.0f;
};

} // namespace forgemesh
