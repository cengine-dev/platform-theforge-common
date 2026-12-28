#include <gtest/gtest.h>

#include "SombraDirecional.h"

#include <array>
#include <cmath>

namespace {

using forgemesh::AreaDeSombra;

std::array<float, 3> levar(const float (&m)[16], const float x, const float y, const float z)
{
    std::array<float, 3> r = {};
    for (int i = 0; i < 3; ++i)
    {
        r[i] = m[i] * x + m[4 + i] * y + m[8 + i] * z + m[12 + i];
    }
    return r;
}

constexpr float kInclinada[3] = { -0.4f, -1.0f, -0.6f };

} // namespace

TEST(SombraDirecionalTest, OCentroFicaNoMeioDoMapa)
{
    float              m[16] = {};
    const AreaDeSombra area = { { 5.0f, 1.0f, -3.0f }, 8.0f };
    ASSERT_TRUE(forgemesh::matrizDaSombra(kInclinada, area, 2048, m));
    const auto p = levar(m, 5.0f, 1.0f, -3.0f);
    EXPECT_NEAR(p[0], 0.0f, 1.0f / 2048.0f); // menos do que um ponto do mapa
    EXPECT_NEAR(p[1], 0.0f, 1.0f / 2048.0f);
    EXPECT_NEAR(p[2], 0.5f, 1e-5f);
}

TEST(SombraDirecionalTest, PontosNoMesmoRaioCaemNoMesmoLugarEOMaisPertoDaLuzVence)
{
    float m[16] = {};
    ASSERT_TRUE(forgemesh::matrizDaSombra(kInclinada, { { 0, 0, 0 }, 10.0f }, 1024, m));
    const auto alto = levar(m, 0.0f, 2.0f, 0.0f);
    // andando com a luz ate o chao
    const auto chao = levar(m, 0.0f + 2.0f * -0.4f, 0.0f, 0.0f + 2.0f * -0.6f);
    EXPECT_NEAR(alto[0], chao[0], 1e-5f);
    EXPECT_NEAR(alto[1], chao[1], 1e-5f);
    EXPECT_LT(alto[2], chao[2]);
}

TEST(SombraDirecionalTest, AEsferaInteiraCabeNoMapa)
{
    float m[16] = {};
    for (const auto& luz : { std::array<float, 3>{ -0.4f, -1.0f, -0.6f }, { 0.0f, -1.0f, 0.0f }, { 1.0f, -0.01f, 0.0f } })
    {
        const float dir[3] = { luz[0], luz[1], luz[2] };
        ASSERT_TRUE(forgemesh::matrizDaSombra(dir, { { 1.0f, 2.0f, 3.0f }, 5.0f }, 512, m));
        for (float a = 0.0f; a < 6.3f; a += 0.3f)
        {
            for (float b = -1.5f; b < 1.5f; b += 0.3f)
            {
                const auto p = levar(m, 1.0f + 5.0f * std::cos(b) * std::cos(a), 2.0f + 5.0f * std::sin(b),
                                     3.0f + 5.0f * std::cos(b) * std::sin(a));
                EXPECT_LE(std::fabs(p[0]), 1.0f + 2.0f / 512.0f);
                EXPECT_LE(std::fabs(p[1]), 1.0f + 2.0f / 512.0f);
                EXPECT_GE(p[2], -1e-4f);
                EXPECT_LE(p[2], 1.0f + 1e-4f);
            }
        }
    }
}

// O enrolamento da malha tem de chegar igual ao da camera: e o mesmo sinal do
// determinante das projecoes da `camera3d` (vista destra, Z de 0 a 1).
TEST(SombraDirecionalTest, NaoEspelhaACena)
{
    float m[16] = {};
    ASSERT_TRUE(forgemesh::matrizDaSombra(kInclinada, { { 0, 0, 0 }, 1.0f }, 1024, m));
    const float det = m[0] * (m[5] * m[10] - m[9] * m[6]) - m[4] * (m[1] * m[10] - m[9] * m[2]) +
                      m[8] * (m[1] * m[6] - m[5] * m[2]);
    EXPECT_LT(det, 0.0f);
}

TEST(SombraDirecionalTest, AndarMenosQueUmPontoNaoMexeNaSombraParada)
{
    float a[16] = {};
    float b[16] = {};
    const float texel = forgemesh::texelDaSombra({ { 0, 0, 0 }, 8.0f }, 1024);
    ASSERT_TRUE(forgemesh::matrizDaSombra(kInclinada, { { 0.0f, 0.0f, 0.0f }, 8.0f }, 1024, a));
    ASSERT_TRUE(forgemesh::matrizDaSombra(kInclinada, { { texel * 0.3f, 0.0f, 0.0f }, 8.0f }, 1024, b));
    const auto pa = levar(a, 2.0f, 0.0f, 1.0f);
    const auto pb = levar(b, 2.0f, 0.0f, 1.0f);
    EXPECT_FLOAT_EQ(pa[0], pb[0]);
    EXPECT_FLOAT_EQ(pa[1], pb[1]);
}

TEST(SombraDirecionalTest, SemRaioSemMapaOuSemLuzNaoHaSombra)
{
    float       m[16] = {};
    const float nada[3] = { 0.0f, 0.0f, 0.0f };
    EXPECT_FALSE(forgemesh::matrizDaSombra(kInclinada, {}, 1024, m));
    EXPECT_FALSE(forgemesh::matrizDaSombra(kInclinada, { { 0, 0, 0 }, 1.0f }, 0, m));
    EXPECT_FALSE(forgemesh::matrizDaSombra(nada, { { 0, 0, 0 }, 1.0f }, 1024, m));
}
