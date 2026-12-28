#pragma once

// SombraDirecional — a camera da SOMBRA: o que a luz enxerga (task 24).
//
// So conta, sem The-Forge: a suite do
// `diorama` a cobre.
//
// A sombra e a cena desenhada do ponto de vista da luz. A luz direcional nao tem
// posicao, entao quem diz ONDE ha sombra e a cena: uma esfera em volta do que
// importa. Fora dela tudo fica iluminado.

#include <cengine/math3d/Math.hpp>

#include <cmath>
#include <cstdint>

namespace forgemesh {

/// Onde ha sombra. Raio zero desliga.
///
/// **O raio e tambem a nitidez:** o mapa inteiro cobre o diametro. Um raio duas
/// vezes maior deixa a borda duas vezes mais grossa.
struct AreaDeSombra
{
    cengine::math3d::Vec3 center = {};
    float                 radius = 0.0f;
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
[[nodiscard]] inline bool matrizDaSombra(const cengine::math3d::Vec3& viaja, const AreaDeSombra& area,
                                         const uint32_t ladoDoMapa, float (&m)[16])
{
    using namespace cengine::math3d;
    if (!(length(viaja) > 1e-6f) || !(area.radius > 0.0f) || ladoDoMapa == 0)
    {
        return false;
    }

    // Direita e cima da luz. A prumo, o +Y e a propria direcao e nao serve de
    // referencia; ai vale o -Z.
    const Vec3 f = normalized(viaja);
    const Vec3 ref = std::fabs(f.y) > 0.99f ? Vec3{ 0.0f, 0.0f, -1.0f } : Vec3{ 0.0f, 1.0f, 0.0f };
    const Vec3 r = normalized(cross(f, ref));
    const Vec3 u = cross(r, f);

    const float texel = texelDaSombra(area, ladoDoMapa);
    const float cx = std::floor(dot(r, area.center) / texel + 0.5f) * texel;
    const float cy = std::floor(dot(u, area.center) / texel + 0.5f) * texel;
    const float cz = dot(f, area.center);

    const float s = 1.0f / area.radius;
    const auto  coluna = [&](const int c, const float x, const float y, const float z) {
        m[c * 4 + 0] = x * s;
        m[c * 4 + 1] = y * s;
        m[c * 4 + 2] = z * s * 0.5f;
        m[c * 4 + 3] = 0.0f;
    };
    coluna(0, r.x, u.x, f.x);
    coluna(1, r.y, u.y, f.y);
    coluna(2, r.z, u.z, f.z);
    m[12] = -cx * s;
    m[13] = -cy * s;
    m[14] = -cz * s * 0.5f + 0.5f;
    m[15] = 1.0f;
    return true;
}

} // namespace forgemesh
