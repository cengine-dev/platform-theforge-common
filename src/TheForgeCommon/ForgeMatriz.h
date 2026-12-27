#pragma once

// A ponte entre a matriz da engine e a do The-Forge (cengine, task 32, parte C).
//
// Os dois lados falam `float[16]` em coluna-maior, entao nem a cengine conhece o
// The-Forge nem este casco conhece a cengine:
//
//     forgemesh::draw(malha, deColunaMaior(matriz.m), material);
//
// **Nao ha transposicao, e e esse o ponto.** Transpor por engano da uma imagem
// plausivel e errada; por isso a conversao mora num lugar so, e nao em cada cena.
//
// EXPERIMENTAL (cengine, ADR 0004).

#include "Common_3/Utilities/Math/MathTypes.h"

[[nodiscard]] inline mat4 deColunaMaior(const float (&m)[16])
{
    return mat4(vec4(m[0], m[1], m[2], m[3]), vec4(m[4], m[5], m[6], m[7]), vec4(m[8], m[9], m[10], m[11]),
                vec4(m[12], m[13], m[14], m[15]));
}
