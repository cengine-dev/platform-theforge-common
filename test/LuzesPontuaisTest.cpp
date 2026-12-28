#include <gtest/gtest.h>

#include "LuzesPontuais.h"

#include <cengine/camera3d/Camera.hpp>

using namespace forgemesh;

namespace {

/// Uma camera em (0, 0, 10) olhando para a origem, em linhas.
struct Linhas
{
    float m[4][4] = {};

    Linhas()
    {
        const auto vp = cengine::camera3d::multiply(cengine::camera3d::perspective(0.8f, 1.0f, 0.1f, 50.0f),
                                                    cengine::camera3d::view({ .distance = 10.0f }));
        for (int linha = 0; linha < 4; ++linha)
        {
            for (int coluna = 0; coluna < 4; ++coluna)
            {
                m[linha][coluna] = vp.m[coluna * 4 + linha];
            }
        }
    }
};

PointLight em(const float x, const float y, const float z, const float alcance = 2.0f, const float forca = 1.0f)
{
    return { .position = { x, y, z }, .intensity = forca, .range = alcance };
}

} // namespace

TEST(LuzesPontuaisTest, SaiAQueNaoIluminaNadaVisivel)
{
    const Linhas c;
    EXPECT_GT(pesoDaLuz(em(0, 0, 0), c.m), 0.0f);
    EXPECT_EQ(pesoDaLuz(em(20, 0, 0), c.m), 0.0f);   // ao lado
    EXPECT_EQ(pesoDaLuz(em(0, 0, 15), c.m), 0.0f);   // atras da camera
    EXPECT_EQ(pesoDaLuz(em(0, 0, -60), c.m), 0.0f);  // alem do fundo
    EXPECT_EQ(pesoDaLuz(em(0, 0, 0, 0.0f), c.m), 0.0f);
    EXPECT_EQ(pesoDaLuz(em(0, 0, 0, 2.0f, 0.0f), c.m), 0.0f);
}

// O centro esta fora da tela, mas o que ela clareia nao.
TEST(LuzesPontuaisTest, FicaAQueSoAlcancaATela)
{
    const Linhas c;
    EXPECT_GT(pesoDaLuz(em(5.0f, 0, 0, 2.0f), c.m), 0.0f); // a borda da tela esta em x = 4,2
    EXPECT_GT(pesoDaLuz(em(0, 0, 11.0f, 2.0f), c.m), 0.0f); // atras da camera, mas chegando a ela
}

TEST(LuzesPontuaisTest, PassandoDoTetoFicamAsQueMaisAparecem)
{
    const Linhas            c;
    std::vector<PointLight> luzes = { em(0, 0, -20), em(0, 0, 0, 2.0f, 0.1f), em(30, 0, 0, 2.0f, 99.0f),
                                      em(0, 0, 5), em(0, 0, 0) };
    EXPECT_EQ(escolherLuzes(luzes, c.m, 2), 2u); // a de x=30 nao conta: nao apareceria
    ASSERT_EQ(luzes.size(), 2u);
    EXPECT_EQ(luzes[0].position[2], 5.0f);
    EXPECT_EQ(luzes[1].position[2], 0.0f);
    EXPECT_EQ(luzes[1].intensity, 1.0f);
}

TEST(LuzesPontuaisTest, CabendoTodasAOrdemNaoMuda)
{
    const Linhas            c;
    std::vector<PointLight> luzes = { em(0, 0, -20), em(0, 0, 5) };
    EXPECT_EQ(escolherLuzes(luzes, c.m, 8), 0u);
    ASSERT_EQ(luzes.size(), 2u);
    EXPECT_EQ(luzes[0].position[2], -20.0f);
}
