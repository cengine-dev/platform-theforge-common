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

#include "Common_3/Utilities/Math/MathTypes.h"

[[nodiscard]] inline mat4 deColunaMaior(const float (&m)[16])
{
    return mat4(vec4(m[0], m[1], m[2], m[3]), vec4(m[4], m[5], m[6], m[7]), vec4(m[8], m[9], m[10], m[11]),
                vec4(m[12], m[13], m[14], m[15]));
}

/// A volta: a junta de um esqueleto vira pai no `attach` da engine (task 28).
/// **EXPERIMENTAL** (cengine, ADR 0004).
///
///     Mat4 mao;
///     paraColunaMaior(deColunaMaior(corpo.m) * forgeanim::jointMatrices(ator)[junta], mao.m);
///     const Mat4 bola = attach(mao, naPalma);
inline void paraColunaMaior(const mat4& de, float (&m)[16])
{
    const vec4 colunas[4] = { de.getCol0(), de.getCol1(), de.getCol2(), de.getCol3() };
    for (int c = 0; c < 4; ++c)
    {
        m[c * 4 + 0] = colunas[c].getX();
        m[c * 4 + 1] = colunas[c].getY();
        m[c * 4 + 2] = colunas[c].getZ();
        m[c * 4 + 3] = colunas[c].getW();
    }
}
