#include <gtest/gtest.h>

#include "LuzAmbiente.h"

using namespace forgemesh;

namespace {
float na(const AmbienteEmReta& a, const int canal, const float alturaDaNormal)
{
    return a.meio[canal] + a.variacao[canal] * alturaDaNormal;
}
} // namespace

TEST(LuzAmbienteTest, UmaCorSoEAImagemDeAntes)
{
    const Ambient        uma{ .color = { 0.26f, 0.27f, 0.31f }, .intensity = 1.3f };
    const AmbienteEmReta a = ambienteEmReta(uma, uma);
    for (int i = 0; i < 3; ++i)
    {
        for (const float altura : { -1.0f, -0.3f, 0.0f, 0.7f, 1.0f })
        {
            EXPECT_EQ(na(a, i, altura), uma.color[i] * uma.intensity); // exato, e nao parecido
        }
    }
}

TEST(LuzAmbienteTest, ParaCimaEOCeuParaBaixoEOChaoEDePeEOMeio)
{
    const Ambient        ceu{ .color = { 0.2f, 0.4f, 0.8f }, .intensity = 0.5f };
    const Ambient        chao{ .color = { 0.3f, 0.2f, 0.0f }, .intensity = 2.0f };
    const AmbienteEmReta a = ambienteEmReta(ceu, chao);
    for (int i = 0; i < 3; ++i)
    {
        const float cima = ceu.color[i] * ceu.intensity;
        const float baixo = chao.color[i] * chao.intensity;
        EXPECT_FLOAT_EQ(na(a, i, 1.0f), cima);
        EXPECT_NEAR(na(a, i, -1.0f), baixo, 1e-6f);
        EXPECT_FLOAT_EQ(na(a, i, 0.0f), 0.5f * (cima + baixo));
    }
}
