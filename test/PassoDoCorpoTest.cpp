#include <gtest/gtest.h>

#include "PassoDoCorpo.h"

#include <random>

using forgeanim::AjusteDoPasso;
using forgeanim::PassoDoCorpo;

namespace {

constexpr float kPi = PassoDoCorpo::kPi;
constexpr float kDt = 1.0f / 60.0f;

void esperar(PassoDoCorpo& p, const float olhar, const bool anda, const float rumo)
{
    for (int i = 0; i < 60; ++i)
    {
        p.avancar(olhar, anda, rumo, kDt);
    }
}

} // namespace

TEST(PassoDoCorpoTest, ParadoAsPernasFicamSobOTronco)
{
    PassoDoCorpo p;
    esperar(p, 1.0f, false, 0.0f);
    EXPECT_NEAR(p.tronco(), 1.0f, 1e-5f);
    EXPECT_NEAR(p.pernas(), 1.0f, 1e-5f);
    EXPECT_NEAR(p.torcao(), 0.0f, 1e-5f);
}

TEST(PassoDoCorpoTest, AteOLimiteOTroncoTorceEAsPernasSeguemOCaminho)
{
    PassoDoCorpo p;
    esperar(p, 0.0f, true, 1.0f);
    EXPECT_NEAR(p.pernas(), 1.0f, 1e-5f);
    EXPECT_NEAR(p.torcao(), -1.0f, 1e-5f);
    EXPECT_FALSE(p.paraTras());
}

TEST(PassoDoCorpoTest, FugindoDeQuemSeGolpeiaAsPernasAndamParaTras)
{
    PassoDoCorpo p;
    esperar(p, 0.0f, true, kPi - 0.3f);
    EXPECT_TRUE(p.paraTras());
    EXPECT_NEAR(p.pernas(), -0.3f, 1e-5f); // de costas para o caminho
    esperar(p, 0.0f, false, 0.0f);
    EXPECT_FALSE(p.paraTras());
}

TEST(PassoDoCorpoTest, BemDeLadoElasNaoFicamTrocando)
{
    PassoDoCorpo p;
    int          trocas = 0;
    bool         antes = false;
    for (int i = 0; i < 600; ++i)
    {
        p.avancar(0.0f, true, 0.5f * kPi + ((i / 5) % 2 ? 0.2f : -0.2f), kDt);
        trocas += p.paraTras() != antes;
        antes = p.paraTras();
    }
    EXPECT_LE(trocas, 1);
}

/// E o que mantem a mao, e o ponto de onde sai o tiro, no lugar que as regras dizem.
TEST(PassoDoCorpoTest, SorteadoPernasMaisTorcaoESempreOTroncoENadaSalta)
{
    const AjusteDoPasso                   a;
    std::mt19937                          sorteio(11);
    std::uniform_real_distribution<float> angulo(-kPi, kPi);
    PassoDoCorpo                          p;
    float                                 olhar = 0.0f;
    float                                 rumo = 0.0f;
    bool                                  anda = false;
    float                                 torcao = 0.0f;
    float                                 tronco = 0.0f;
    for (int i = 0; i < 50000; ++i)
    {
        if (sorteio() % 20 == 0) olhar = angulo(sorteio);
        if (sorteio() % 20 == 0) rumo = angulo(sorteio);
        if (sorteio() % 40 == 0) anda = !anda;
        p.avancar(olhar, anda, rumo, kDt);
        ASSERT_NEAR(PassoDoCorpo::dobrar(p.pernas() + p.torcao() - p.tronco()), 0.0f, 1e-5f);
        ASSERT_LE(std::fabs(p.torcao()), a.maiorTorcao + 1e-5f);
        ASSERT_LE(std::fabs(PassoDoCorpo::dobrar(p.tronco() - tronco)), a.tronco * kDt + 1e-4f);
        ASSERT_LE(std::fabs(p.torcao() - torcao), (a.tronco + a.pernas) * kDt + 1e-4f);
        torcao = p.torcao();
        tronco = p.tronco();
    }
}

TEST(PassoDoCorpoTest, VirarPeloCaminhoCurto)
{
    PassoDoCorpo p;
    p.iniciar(kPi - 0.1f);
    p.avancar(-kPi + 0.1f, false, 0.0f, 0.004f); // 0,1 dos 0,2 que faltam
    EXPECT_NEAR(std::fabs(p.tronco()), kPi, 1e-3f);
}
