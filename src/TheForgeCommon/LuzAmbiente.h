#pragma once

// LuzAmbiente — a luz que vem do ceu e a que volta do chao, prontas para o shader (task 45).
//
// So conta, sem The-Forge. Uma face ve um pedaco do ceu e um do chao, conforme a altura da normal
// dela. A soma dos dois e uma RETA em `n.y`: por isso a placa so precisa do meio e do quanto varia,
// e nao paga nada a mais quando as duas cores sao a mesma.

#include "ForgeMeshDesc.h"

namespace forgemesh {

/// A ambiente de uma normal `n` e `meio + variacao * n.y`.
struct AmbienteEmReta
{
    float meio[3] = {};     ///< a de uma face de pe
    float variacao[3] = {}; ///< zero quando ceu e chao sao iguais
};

[[nodiscard]] inline AmbienteEmReta ambienteEmReta(const Ambient& ceu, const Ambient& chao)
{
    AmbienteEmReta r;
    for (int i = 0; i < 3; ++i)
    {
        const float cima = ceu.color[i] * ceu.intensity;
        const float baixo = chao.color[i] * chao.intensity;
        r.meio[i] = 0.5f * (cima + baixo);
        r.variacao[i] = 0.5f * (cima - baixo);
    }
    return r;
}

} // namespace forgemesh
