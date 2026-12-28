#pragma once

// LuzesPontuais — quais luzes do quadro valem, quando ha mais do que cabem
// (task 27).
//
// **EXPERIMENTAL** (cengine, ADR 0004). So conta, sem The-Forge: a suite do
// `diorama` a cobre.
//
// Cada ponto da tela soma todas as luzes, entao ha um teto. O que passa dele nao e
// "as ultimas pedidas", que faria a bola de fogo apagar porque uma tocha entrou na
// lista antes: sai a que menos aparece.

#include "ForgeMeshDesc.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace forgemesh {

/// O quanto a luz aparece: o tamanho do alcance na tela vezes a forca dela. Zero e
/// a que nao ilumina nada visivel.
///
/// `linhas` sao as quatro LINHAS da `viewProj`.
[[nodiscard]] inline float pesoDaLuz(const PointLight& luz, const float (&linhas)[4][4])
{
    const float forca = luz.intensity * std::max({ luz.color[0], luz.color[1], luz.color[2] });
    if (!(forca > 0.0f) || !(luz.range > 0.0f))
    {
        return 0.0f;
    }
    const auto valor = [&luz](const float (&p)[4]) {
        return p[0] * luz.position[0] + p[1] * luz.position[1] + p[2] * luz.position[2] + p[3];
    };

    // Os seis planos da camera. Fora de um deles por mais que o alcance, nada do
    // que a luz toca esta na tela. (Z vai de 0 a w.)
    for (int eixo = 0; eixo < 3; ++eixo)
    {
        for (const float sinal : { 1.0f, -1.0f })
        {
            float plano[4] = {};
            for (int k = 0; k < 4; ++k)
            {
                const float w = (eixo == 2 && sinal > 0.0f) ? 0.0f : linhas[3][k];
                plano[k] = w + sinal * linhas[eixo][k];
            }
            const float tamanho = std::sqrt(plano[0] * plano[0] + plano[1] * plano[1] + plano[2] * plano[2]);
            if (valor(plano) < -luz.range * tamanho)
            {
                return 0.0f;
            }
        }
    }

    // `w` e a distancia ate a camera na perspectiva, e 1 na ortografica. Mais perto
    // do que o alcance, a camera esta dentro da luz: nao ha o que crescer mais.
    const float w = valor(linhas[3]);
    return forca * luz.range / std::max(w, luz.range);
}

/// Deixa em `luzes` no maximo `teto`, as que mais aparecem. Devolve quantas que
/// apareceriam ficaram de fora por falta de lugar.
inline uint32_t escolherLuzes(std::vector<PointLight>& luzes, const float (&linhas)[4][4], const uint32_t teto)
{
    std::erase_if(luzes, [&linhas](const PointLight& l) { return pesoDaLuz(l, linhas) <= 0.0f; });
    if (luzes.size() <= teto)
    {
        return 0;
    }
    std::stable_sort(luzes.begin(), luzes.end(), [&linhas](const PointLight& a, const PointLight& b)
                     { return pesoDaLuz(a, linhas) > pesoDaLuz(b, linhas); });
    const auto fora = (uint32_t)(luzes.size() - teto);
    luzes.resize(teto);
    return fora;
}

} // namespace forgemesh
