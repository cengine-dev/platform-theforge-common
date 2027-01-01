#include "jogo/Mundo.h"

#include <gtest/gtest.h>

using jogo::Mundo;

namespace {

constexpr float kDt = 1.0f / 60.0f;

void andar(Mundo& mundo, const cengine::math3d::Vec3& direcao, const float segundos)
{
    for (float t = 0.0f; t < segundos; t += kDt)
    {
        mundo.avancar(direcao, kDt);
    }
}

} // namespace

TEST(MundoTest, ComecaSemNenhumaEntregue)
{
    EXPECT_EQ(Mundo{}.entregues(), 0);
    EXPECT_FALSE(Mundo{}.venceu());
}

TEST(MundoTest, AParedeSegura)
{
    Mundo mundo;
    andar(mundo, { 1.0f, 0.0f, 0.0f }, 5.0f);
    EXPECT_GT(mundo.jogador().x, 8.0f);
    EXPECT_LT(mundo.jogador().x, 8.4f);
    EXPECT_NEAR(mundo.jogador().y, 0.0f, 0.02f);
}

TEST(MundoTest, EmpurrarEmFrenteEntregaACaixaDoMeio)
{
    Mundo mundo;
    andar(mundo, { 0.0f, 0.0f, -1.0f }, 3.0f);
    EXPECT_EQ(mundo.entregues(), 1);
}
