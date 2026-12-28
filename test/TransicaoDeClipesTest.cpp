#include <gtest/gtest.h>

#include "TransicaoDeClipes.h"

// A passagem de um clipe para outro (casco, task 14). O que se cobra e o que o
// olho veria: nenhum salto, e nenhum clipe alheio no meio do caminho.

using forgeanim::kMaxFaixas;
using forgeanim::TransicaoDeClipes;

namespace {

float soma(const TransicaoDeClipes& t)
{
    float total = 0.0f;
    for (uint32_t i = 0; i < kMaxFaixas; ++i)
    {
        total += t.peso(i);
    }
    return total;
}

} // namespace

TEST(TransicaoDeClipes, ComecaInteiraNaPrimeiraFaixa)
{
    TransicaoDeClipes t;
    t.iniciar(3);
    EXPECT_EQ(t.peso(0), 1.0f);
    EXPECT_EQ(t.peso(1), 0.0f);
    EXPECT_FALSE(t.emTransicao());
}

TEST(TransicaoDeClipes, NoMeioCadaUmValeMetade)
{
    TransicaoDeClipes t;
    t.iniciar(2);
    t.irPara(1, 0.4f);
    t.avancar(0.2f);
    EXPECT_NEAR(t.peso(0), 0.5f, 1e-5f);
    EXPECT_NEAR(t.peso(1), 0.5f, 1e-5f);
}

TEST(TransicaoDeClipes, TerminaEmZeroEXATO)
{
    TransicaoDeClipes t;
    t.iniciar(2);
    t.irPara(1, 0.4f);
    for (int i = 0; i < 40; ++i)
    {
        t.avancar(1.0f / 60.0f);
    }
    EXPECT_EQ(t.peso(0), 0.0f); // com resto, o clipe velho seguiria amostrado
    EXPECT_EQ(t.peso(1), 1.0f);
    EXPECT_FALSE(t.emTransicao());
}

// O CROSS_DISSOLVE do The-Forge passaria pela faixa 1.
TEST(TransicaoDeClipes, NaoPassaPelaFaixaDoMeio)
{
    TransicaoDeClipes t;
    t.iniciar(3);
    t.irPara(2, 0.3f);
    for (int i = 0; i < 30; ++i)
    {
        t.avancar(0.01f);
        EXPECT_EQ(t.peso(1), 0.0f);
    }
}

TEST(TransicaoDeClipes, InterromperNaoDaSALTO)
{
    TransicaoDeClipes t;
    t.iniciar(3);
    t.irPara(1, 0.4f);
    t.avancar(0.1f);
    const float antes0 = t.peso(0);
    const float antes1 = t.peso(1);

    t.irPara(2, 0.4f);
    t.avancar(0.0f);
    EXPECT_NEAR(t.peso(0), antes0, 1e-5f);
    EXPECT_NEAR(t.peso(1), antes1, 1e-5f);
}

TEST(TransicaoDeClipes, OsPesosSomamSempreUM)
{
    TransicaoDeClipes t;
    t.iniciar(3);
    const uint32_t pedidos[] = { 1, 2, 0, 2, 1 };
    for (const uint32_t faixa : pedidos)
    {
        t.irPara(faixa, 0.25f);
        for (int i = 0; i < 7; ++i) // interrompe antes do fim
        {
            t.avancar(1.0f / 60.0f);
            EXPECT_NEAR(soma(t), 1.0f, 1e-5f);
        }
    }
}

TEST(TransicaoDeClipes, DuracaoZeroTrocaNaHora)
{
    TransicaoDeClipes t;
    t.iniciar(2);
    t.irPara(1, 0.0f);
    EXPECT_EQ(t.peso(1), 1.0f);
    EXPECT_FALSE(t.emTransicao());
}

TEST(TransicaoDeClipes, FaixaInvalidaNaoMudaNada)
{
    TransicaoDeClipes t;
    t.iniciar(2);
    t.irPara(7, 0.2f);
    t.avancar(1.0f);
    EXPECT_EQ(t.alvo(), 0u);
    EXPECT_EQ(t.peso(0), 1.0f);
}
