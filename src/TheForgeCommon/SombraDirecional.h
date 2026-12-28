#pragma once

// SombraDirecional — a camera da SOMBRA: o que a luz enxerga (task 24).
//
// **EXPERIMENTAL** (cengine, ADR 0004). So conta, sem The-Forge: a suite do
// `diorama` a cobre.
//
// A sombra e a cena desenhada do ponto de vista da luz. A luz direcional nao tem
// posicao, entao quem diz ONDE ha sombra e a cena: uma esfera em volta do que
// importa. Fora dela tudo fica iluminado.

#include <cmath>
#include <cstdint>

namespace forgemesh {

/// Onde ha sombra. Raio zero desliga.
///
/// **O raio e tambem a nitidez:** o mapa inteiro cobre o diametro. Um raio duas
/// vezes maior deixa a borda duas vezes mais grossa.
struct AreaDeSombra
{
    float center[3] = { 0.0f, 0.0f, 0.0f };
    float radius = 0.0f;
};

/// O tamanho, no mundo, de um ponto do mapa de sombra.
[[nodiscard]] inline float texelDaSombra(const AreaDeSombra& area, const uint32_t ladoDoMapa)
{
    return ladoDoMapa > 0 ? 2.0f * area.radius / (float)ladoDoMapa : 0.0f;
}

/// Mundo -> mapa de sombra, em coluna-maior: X e Y em [-1,1] e Z em [0,1].
///
/// `viaja` e para onde a luz VAI (a convencao do `DirectionalLight`), de qualquer
/// comprimento. Devolve `false` sem tocar em `m` quando nao ha sombra a fazer:
/// raio, mapa ou direcao zerados.
///
/// **O centro anda em passos de um ponto do mapa.** Se a area seguir um
/// personagem, sem isso a borda de toda sombra parada cintilaria a cada passo.
[[nodiscard]] inline bool matrizDaSombra(const float (&viaja)[3], const AreaDeSombra& area, const uint32_t ladoDoMapa,
                                         float (&m)[16])
{
    const float comprimento = std::sqrt(viaja[0] * viaja[0] + viaja[1] * viaja[1] + viaja[2] * viaja[2]);
    if (!(comprimento > 1e-6f) || !(area.radius > 0.0f) || ladoDoMapa == 0)
    {
        return false;
    }
    const float f[3] = { viaja[0] / comprimento, viaja[1] / comprimento, viaja[2] / comprimento };

    // Direita e cima da luz. A prumo, o +Y e a propria direcao e nao serve de
    // referencia; ai vale o -Z.
    const bool  aPrumo = std::fabs(f[1]) > 0.99f;
    const float ref[3] = { 0.0f, aPrumo ? 0.0f : 1.0f, aPrumo ? -1.0f : 0.0f };
    float       r[3] = { f[1] * ref[2] - f[2] * ref[1], f[2] * ref[0] - f[0] * ref[2], f[0] * ref[1] - f[1] * ref[0] };
    const float rl = std::sqrt(r[0] * r[0] + r[1] * r[1] + r[2] * r[2]);
    r[0] /= rl;
    r[1] /= rl;
    r[2] /= rl;
    const float u[3] = { r[1] * f[2] - r[2] * f[1], r[2] * f[0] - r[0] * f[2], r[0] * f[1] - r[1] * f[0] };

    const float* c = area.center;
    const float  texel = texelDaSombra(area, ladoDoMapa);
    const float  cx = std::floor((r[0] * c[0] + r[1] * c[1] + r[2] * c[2]) / texel + 0.5f) * texel;
    const float  cy = std::floor((u[0] * c[0] + u[1] * c[1] + u[2] * c[2]) / texel + 0.5f) * texel;
    const float  cz = f[0] * c[0] + f[1] * c[1] + f[2] * c[2];

    const float s = 1.0f / area.radius;
    for (int i = 0; i < 3; ++i)
    {
        m[i * 4 + 0] = r[i] * s;
        m[i * 4 + 1] = u[i] * s;
        m[i * 4 + 2] = f[i] * s * 0.5f;
        m[i * 4 + 3] = 0.0f;
    }
    m[12] = -cx * s;
    m[13] = -cy * s;
    m[14] = -cz * s * 0.5f + 0.5f;
    m[15] = 1.0f;
    return true;
}

} // namespace forgemesh
