#include <gtest/gtest.h>

#include "VozesDeAudio.h"

#include <limits>

using namespace forgeaudio;

TEST(OuvidosTest, NoMeioOsDoisTocamPorInteiro)
{
    EXPECT_NEAR(ouvidos(1.0f, 0.0f).esquerdo, 1.0f, 1e-6f);
    EXPECT_NEAR(ouvidos(1.0f, 0.0f).direito, 1.0f, 1e-6f);
}

TEST(OuvidosTest, DeLadoAEnergiaEAMesmaENenhumOuvidoSeCala)
{
    float antes = 0.0f;
    for (float lado = -1.0f; lado <= 1.0f; lado += 0.05f)
    {
        const Ouvidos o = ouvidos(0.5f, lado);
        EXPECT_NEAR(o.esquerdo * o.esquerdo + o.direito * o.direito, 0.5f, 1e-5f) << lado;
        EXPECT_GT(o.esquerdo, 0.0f) << lado;
        EXPECT_GT(o.direito, antes) << lado; // so cresce para a direita
        antes = o.direito;
    }
    EXPECT_FLOAT_EQ(ouvidos(1.0f, 1.0f).direito, ouvidos(1.0f, -1.0f).esquerdo);
}

TEST(OuvidosTest, ForaDaFaixaNaoEstoura)
{
    const float nan = std::numeric_limits<float>::quiet_NaN();
    EXPECT_FLOAT_EQ(ouvidos(9.0f, 0.0f).direito, ouvidos(1.0f, 0.0f).direito);
    EXPECT_FLOAT_EQ(ouvidos(1.0f, 9.0f).direito, ouvidos(1.0f, 1.0f).direito);
    EXPECT_FLOAT_EQ(ouvidos(-1.0f, 0.0f).direito, 0.0f);
    EXPECT_FLOAT_EQ(ouvidos(nan, 0.0f).direito, 0.0f);
    EXPECT_FLOAT_EQ(ouvidos(1.0f, nan).direito, ouvidos(1.0f, 0.0f).direito);
}

TEST(EscolherVozTest, PrimeiroUmaLivre)
{
    const Voz vozes[] = { { false, 0.1f, 1 }, { true, 0.9f, 2 }, { false, 0.1f, 3 } };
    EXPECT_EQ(escolherVoz(vozes, 3, 0.01f), 1u);
}

TEST(EscolherVozTest, SemLivreCedeAMaisBaixaENoEmpateAMaisAntiga)
{
    const Voz vozes[] = { { false, 0.8f, 1 }, { false, 0.3f, 9 }, { false, 0.3f, 4 } };
    EXPECT_EQ(escolherVoz(vozes, 3, 0.5f), 2u);
    EXPECT_EQ(escolherVoz(vozes, 3, 0.3f), 2u); // empate com o novo: o novo entra
}

TEST(EscolherVozTest, OSomNovoMaisBaixoQueTodosNaoToca)
{
    const Voz vozes[] = { { false, 0.8f, 1 }, { false, 0.3f, 2 } };
    EXPECT_EQ(escolherVoz(vozes, 2, 0.2f), kNenhumaVoz);
}
