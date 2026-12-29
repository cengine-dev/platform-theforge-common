#include <gtest/gtest.h>

#include "CurvaDeTom.h"

TEST(CurvaDeTomTest, AteOJoelhoNadaMuda)
{
    for (float pico = 0.0f; pico <= 0.8f; pico += 0.01f)
    {
        EXPECT_EQ(comprimirTom(pico, 0.8f), pico);
    }
}

TEST(CurvaDeTomTest, SobeSempreENuncaPassaDeUm)
{
    for (const float joelho : { 0.0f, 0.5f, 0.8f, 0.95f })
    {
        float antes = 0.0f;
        for (float pico = 0.01f; pico < 60.0f; pico *= 1.05f)
        {
            const float agora = comprimirTom(pico, joelho);
            EXPECT_GT(agora, antes) << pico;
            EXPECT_LT(agora, 1.0f) << pico;
            antes = agora;
        }
    }
}

TEST(CurvaDeTomTest, OJoelhoNaoTemQuina)
{
    // Numa quina, a cor pararia de crescer de repente, e a luz ganharia uma borda.
    const float passo = 1e-3f;
    const float depois = (comprimirTom(0.8f + passo, 0.8f) - 0.8f) / passo;
    EXPECT_NEAR(depois, 1.0f, 0.02f);
}

TEST(CurvaDeTomTest, ClareiaAosPoucosESemChegarAoBranco)
{
    EXPECT_EQ(clarearTom(0.0f), 0.0f);
    float antes = 0.0f;
    for (float tirado = 0.1f; tirado < 60.0f; tirado *= 1.2f)
    {
        EXPECT_GT(clarearTom(tirado), antes);
        EXPECT_LT(clarearTom(tirado), 1.0f);
        antes = clarearTom(tirado);
    }
}

TEST(CurvaDeTomTest, OLaranjaDeUmaExplosaoContinuaLaranja)
{
    // O chao da muralha a 1 m de uma explosao da arena: 4,07 2,10 0,69. A tela, sozinha, cortaria
    // para 1 1 0,69, que e amarelo claro.
    const float cor[3] = { 4.07f, 2.10f, 0.69f };
    const float novo = comprimirTom(cor[0], 0.8f);
    const float branco = clarearTom(cor[0] - novo);
    float       saiu[3];
    for (int i = 0; i < 3; ++i)
    {
        saiu[i] = cor[i] * novo / cor[0] * (1.0f - branco) + novo * branco;
    }
    EXPECT_GT(saiu[0], 0.95f);
    EXPECT_LT(saiu[1], 0.75f);
    EXPECT_LT(saiu[2], saiu[1] - 0.15f);
}

TEST(CurvaDeTomTest, SoOQuePassaDoLimiteViraHalo)
{
    // Branco ao sol comum da arena, com a ambiente: 0,34. Nada disso pode brilhar.
    for (float pico = 0.0f; pico <= 1.0f; pico += 0.01f)
    {
        EXPECT_EQ(sobraDoHalo(pico, 1.0f), 0.0f);
    }
    float antes = 0.0f;
    for (float pico = 1.01f; pico < 1000.0f; pico *= 1.1f)
    {
        const float agora = sobraDoHalo(pico, 1.0f);
        EXPECT_GT(agora, antes) << pico;
        EXPECT_LT(agora, 10.0f) << pico;
        antes = agora;
    }
    EXPECT_LT(sobraDoHalo(1.001f, 1.0f), 0.002f); // comeca do zero, sem salto
}
