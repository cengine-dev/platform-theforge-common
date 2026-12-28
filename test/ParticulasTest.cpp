#include <gtest/gtest.h>

#include "Particulas.h"

#include <algorithm>

namespace {
constexpr cengine::math3d::Vec3 kOrigem = { 1.0f, 2.0f, 3.0f };
}

TEST(ParticulasTest, NascemTodasNoMesmoPontoEVaoParaTodoLado)
{
    Particulas p{ 100 };
    p.explodir({ .quantas = 50, .gravidade = 0.0f }, kOrigem);
    ASSERT_EQ(p.vivas().size(), 50u);
    for (const auto& b : p.vivas())
    {
        EXPECT_EQ(b.position.x, 1.0f);
        EXPECT_EQ(b.position.y, 2.0f);
    }
    p.avancar(0.05f);
    int direita = 0;
    int cima = 0;
    for (const auto& b : p.vivas())
    {
        direita += b.position.x > 1.0f;
        cima += b.position.y > 2.0f;
    }
    EXPECT_GT(direita, 10);
    EXPECT_LT(direita, 40);
    EXPECT_GT(cima, 10);
    EXPECT_LT(cima, 40);
}

TEST(ParticulasTest, EncolhemESomem)
{
    Particulas p{ 100 };
    p.explodir({ .quantas = 30, .vida = 0.5f, .tamanho = 0.2f }, kOrigem);
    p.avancar(0.1f);
    for (const auto& b : p.vivas())
    {
        EXPECT_LT(b.radius, 0.2f);
        EXPECT_GT(b.radius, 0.0f);
    }
    p.avancar(0.2f);
    p.avancar(0.21f);
    EXPECT_TRUE(p.vivas().empty());
}

TEST(ParticulasTest, OTetoValeEAsQueVoamNaoSomem)
{
    Particulas p{ 10 };
    p.explodir({ .quantas = 8 }, kOrigem);
    const cengine::math3d::Vec3 segunda = { 50.0f, 0.0f, 0.0f };
    p.explodir({ .quantas = 8 }, segunda);
    ASSERT_EQ(p.vivas().size(), 10u);
    EXPECT_EQ(p.vivas()[7].position.x, 1.0f);
    EXPECT_EQ(p.vivas()[9].position.x, 50.0f);
}

// A remocao troca a morta pela ultima: a ultima nao pode perder nem ganhar um passo.
TEST(ParticulasTest, RemoverUmaNaoAtrasaAsOutras)
{
    Particulas p{ 64, 7 };
    p.explodir({ .quantas = 40, .velocidade = 0.0f, .vida = 1.0f, .gravidade = 10.0f }, kOrigem);
    for (int i = 0; i < 7; ++i)
    {
        p.avancar(0.1f);
    }
    ASSERT_FALSE(p.vivas().empty());
    ASSERT_LT(p.vivas().size(), 40u);
    for (const auto& b : p.vivas())
    {
        EXPECT_FLOAT_EQ(b.position.y, p.vivas()[0].position.y); // todas cairam o mesmo
    }
}

namespace {
constexpr Rastro kParado = { .porSegundo = 100.0f,
                             .particula = { .velocidade = 0.0f, .vida = 10.0f, .gravidade = 0.0f } };
}

TEST(ParticulasTest, ORastroNaoDependeDaTaxaDeQuadros)
{
    // O mesmo caminho em 6 e em 60 quadros: as mesmas particulas, nos mesmos lugares.
    const auto rodar = [](const int quadros) {
        Particulas  p{ 500 };
        FioDeRastro fio;
        Rastro      r = kParado;
        r.particula.velocidade = 1.0f;
        const float dt = 0.6f / (float)quadros;
        p.soltar(fio, r, kOrigem, 0.0f);
        for (int i = 1; i <= quadros; ++i)
        {
            p.avancar(dt);
            p.soltar(fio, r, { kOrigem.x + 20.0f * dt * (float)i, kOrigem.y, kOrigem.z }, dt);
        }
        return p.vivas();
    };
    const auto poucos = rodar(6);
    const auto muitos = rodar(60);
    ASSERT_NEAR((double)poucos.size(), 60.0, 1.0);
    ASSERT_NEAR((double)muitos.size(), (double)poucos.size(), 1.0);
    for (std::size_t i = 0; i < std::min(poucos.size(), muitos.size()); ++i)
    {
        EXPECT_NEAR(poucos[i].position.x, muitos[i].position.x, 2e-3f);
        EXPECT_NEAR(poucos[i].radius, muitos[i].radius, 1e-3f);
    }
}

TEST(ParticulasTest, ORastroDeUmTiroRapidoNaoTemBuraco)
{
    Particulas  p{ 500 };
    FioDeRastro fio;
    p.soltar(fio, kParado, { 0.0f, 0.0f, 0.0f }, 0.0f);
    for (int i = 1; i <= 10; ++i)
    {
        p.soltar(fio, kParado, { 5.0f * (float)i, 0.0f, 0.0f }, 0.05f); // 5 por quadro
    }
    ASSERT_GE(p.vivas().size(), 49u);
    for (std::size_t i = 1; i < p.vivas().size(); ++i)
    {
        EXPECT_NEAR(p.vivas()[i].position.x - p.vivas()[i - 1].position.x, 1.0f, 1e-2f);
    }
}

TEST(ParticulasTest, ORastroComecaOndeOObjetoEstaENaoNaOrigem)
{
    Particulas  p{ 500 };
    FioDeRastro fio;
    p.soltar(fio, kParado, kOrigem, 0.1f);
    ASSERT_GE(p.vivas().size(), 9u);
    for (const auto& b : p.vivas())
    {
        EXPECT_EQ(b.position.x, kOrigem.x);
    }
}

TEST(ParticulasTest, ORastroRespeitaOTetoENaoGuardaDivida)
{
    Particulas  p{ 5 };
    FioDeRastro fio;
    p.soltar(fio, kParado, kOrigem, 1.0f);
    EXPECT_EQ(p.vivas().size(), 5u);
    EXPECT_LT(fio.sobra, 1.0f);
}
