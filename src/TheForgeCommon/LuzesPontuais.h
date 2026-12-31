#pragma once

// LuzesPontuais — quais luzes do quadro valem, quando ha mais do que cabem
// (task 27).
//
// So conta, sem The-Forge: a suite do
// `diorama` a cobre.
//
// Cada ponto da tela soma todas as luzes, entao ha um teto. O que passa dele nao e
// "as ultimas pedidas", que faria a bola de fogo apagar porque uma tocha entrou na
// lista antes: sai a que menos aparece.

#include "ForgeMeshCena.h"

#include <cengine/math3d/Bounds.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace forgemesh {

/// A camera do quadro: a matriz e os planos dela.
struct VistaDaCamera
{
    explicit VistaDaCamera(const cengine::math3d::Mat4& projecaoVezesVista)
        : viewProj(projecaoVezesVista), planos(frustumOf(projecaoVezesVista))
    {
    }

    cengine::math3d::Mat4    viewProj;
    cengine::math3d::Frustum planos;
};

/// O quanto a luz aparece: o tamanho do alcance na tela vezes a forca dela. Zero e
/// a que nao ilumina nada visivel.
[[nodiscard]] inline float pesoDaLuz(const PointLight& luz, const VistaDaCamera& vista)
{
    const float forca = luz.intensity * std::max({ luz.color[0], luz.color[1], luz.color[2] });
    if (!(forca > 0.0f) || !(luz.range > 0.0f))
    {
        return 0.0f;
    }
    const cengine::math3d::Vec3 onde = { luz.position.x, luz.position.y, luz.position.z };
    if (!touches(vista.planos, { onde, luz.range }))
    {
        return 0.0f; // nada do que a luz toca esta na tela
    }

    // `w` e a distancia ate a camera na perspectiva, e 1 na ortografica. Mais perto
    // do que o alcance, a camera esta dentro da luz: nao ha o que crescer mais.
    const float* m = vista.viewProj.m;
    const float  w = m[3] * onde.x + m[7] * onde.y + m[11] * onde.z + m[15];
    return forca * luz.range / std::max(w, luz.range);
}

/// Deixa em `luzes` no maximo `teto`, as que mais aparecem. Devolve quantas que
/// apareceriam ficaram de fora por falta de lugar.
inline uint32_t escolherLuzes(std::vector<PointLight>& luzes, const VistaDaCamera& vista, const uint32_t teto)
{
    std::erase_if(luzes, [&vista](const PointLight& l) { return pesoDaLuz(l, vista) <= 0.0f; });
    if (luzes.size() <= teto)
    {
        return 0;
    }
    std::stable_sort(luzes.begin(), luzes.end(), [&vista](const PointLight& a, const PointLight& b)
                     { return pesoDaLuz(a, vista) > pesoDaLuz(b, vista); });
    const auto fora = (uint32_t)(luzes.size() - teto);
    luzes.resize(teto);
    return fora;
}

} // namespace forgemesh
