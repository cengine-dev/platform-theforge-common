#include <gtest/gtest.h>

#include "CamadasDeClipes.h"

#include <cmath>
#include <random>

using namespace forgeanim;

namespace {

enum : uint32_t { kParado, kAndando, kGolpe, kQuantas };

float somaNaCamada(const CamadasDeClipes& c)
{
    float s = 0.0f;
    for (uint32_t i = 0; i < kQuantas; ++i) s += c.pesoNaCamada(i);
    return s;
}
float somaNoResto(const CamadasDeClipes& c)
{
    float s = 0.0f;
    for (uint32_t i = 0; i < kQuantas; ++i) s += c.pesoNoResto(i);
    return s;
}

} // namespace

TEST(CamadasDeClipesTest, SemCamadaEATransicaoDoCorpoSemUmaContaAMais)
{
    CamadasDeClipes   c;
    TransicaoDeClipes t;
    c.iniciar(kQuantas);
    t.iniciar(kQuantas);
    c.irPara(kAndando, 0.2f);
    t.irPara(kAndando, 0.2f);
    for (int i = 0; i < 20; ++i)
    {
        c.avancar(0.0137f);
        t.avancar(0.0137f);
        for (uint32_t f = 0; f < kQuantas; ++f)
        {
            EXPECT_EQ(c.pesoNoResto(f), t.peso(f)); // identico, e nao parecido
            EXPECT_EQ(c.pesoNaCamada(f), t.peso(f));
        }
    }
}

TEST(CamadasDeClipesTest, ACamadaGolpeiaEAsPernasSeguemAndando)
{
    CamadasDeClipes c;
    c.iniciar(kQuantas, kAndando);
    c.porCima(kGolpe, 0.1f);
    c.avancar(0.05f);
    EXPECT_NEAR(c.pesoNaCamada(kGolpe), 0.5f, 1e-5f);
    EXPECT_EQ(c.pesoNoResto(kAndando), 1.0f); // nem um pouco menos
    c.avancar(0.1f);
    EXPECT_EQ(c.pesoNaCamada(kGolpe), 1.0f);
    EXPECT_EQ(c.pesoNaCamada(kAndando), 0.0f);

    c.tirarDeCima(0.1f);
    c.avancar(0.2f);
    EXPECT_EQ(c.pesoNaCamada(kAndando), 1.0f);
    EXPECT_TRUE(c.parada(kGolpe));
}

TEST(CamadasDeClipesTest, EspalhadaElaEOCorpoInteiro)
{
    CamadasDeClipes c;
    c.iniciar(kQuantas);
    c.espalhar(1.0f, 0.0f);
    c.porCima(kGolpe, 0.0f);
    EXPECT_EQ(c.pesoNoResto(kGolpe), 1.0f);

    c.irPara(kAndando, 0.1f); // comecou a andar no meio do golpe
    c.espalhar(0.0f, 0.1f);
    c.avancar(0.05f);
    EXPECT_NEAR(c.pesoNoResto(kGolpe), 0.5f, 1e-5f);
    c.avancar(0.1f);
    EXPECT_EQ(c.pesoNoResto(kAndando), 1.0f);
    EXPECT_EQ(c.pesoNaCamada(kGolpe), 1.0f);
}

/// O golpe de antes nao pode aparecer no meio da entrada do seguinte.
TEST(CamadasDeClipesTest, ACamadaVaziaEntraDiretoNoClipeNovo)
{
    CamadasDeClipes c;
    c.iniciar(kQuantas, kAndando);
    c.porCima(kGolpe, 0.0f);
    c.tirarDeCima(0.0f);
    c.porCima(kParado, 0.1f);
    c.avancar(0.05f);
    EXPECT_EQ(c.pesoNaCamada(kGolpe), 0.0f);
    EXPECT_NEAR(c.pesoNaCamada(kParado), 0.5f, 1e-5f);
}

TEST(CamadasDeClipesTest, PedirOMesmoACadaPassoNaoAtrasa)
{
    CamadasDeClipes c;
    c.iniciar(kQuantas, kAndando);
    c.porCima(kGolpe, 0.0f);
    for (int i = 0; i < 12; ++i) // 0,2 s
    {
        c.tirarDeCima(0.15f);
        c.avancar(1.0f / 60.0f);
    }
    EXPECT_EQ(c.forca(), 0.0f);
}

TEST(CamadasDeClipesTest, SorteadoASomaESempreUmENadaSalta)
{
    std::mt19937    sorteio(7);
    CamadasDeClipes c;
    c.iniciar(kQuantas);
    float antes[2][kQuantas] = {};
    for (uint32_t f = 0; f < kQuantas; ++f)
    {
        antes[0][f] = c.pesoNaCamada(f);
        antes[1][f] = c.pesoNoResto(f);
    }
    for (int i = 0; i < 20000; ++i)
    {
        const uint32_t faixa = sorteio() % kQuantas;
        switch (sorteio() % 24)
        {
        case 0: c.irPara(faixa, 0.12f); break;
        case 1: c.porCima(faixa, 0.12f); break;
        case 2: c.tirarDeCima(0.12f); break;
        case 3: c.espalhar(static_cast<float>(sorteio() % 3) * 0.5f, 0.12f); break;
        default: break;
        }
        c.avancar(1.0f / 60.0f);
        ASSERT_NEAR(somaNaCamada(c), 1.0f, 1e-4f);
        ASSERT_NEAR(somaNoResto(c), 1.0f, 1e-4f);
        for (uint32_t f = 0; f < kQuantas; ++f)
        {
            // Tres rampas juntas, de 0,12 s cada.
            ASSERT_LT(std::fabs(c.pesoNaCamada(f) - antes[0][f]), 0.45f) << i;
            ASSERT_LT(std::fabs(c.pesoNoResto(f) - antes[1][f]), 0.45f) << i;
            ASSERT_GE(c.pesoNaCamada(f), 0.0f);
            antes[0][f] = c.pesoNaCamada(f);
            antes[1][f] = c.pesoNoResto(f);
        }
    }
}
