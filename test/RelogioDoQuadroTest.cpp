#include <gtest/gtest.h>

#include "RelogioDoQuadro.h"

using namespace forgetempo;

TEST(RelogioDoQuadroTest, PartidoEmPartes)
{
    RelogioDoQuadro r;
    EXPECT_FALSE(r.comecar(100.0, 5.0)); // nao ha anterior
    r.acabou(Parte::Janela, 101.0);
    r.acabou(Parte::Placa, 171.0);
    r.acabou(Parte::Jogo, 174.0);
    r.acabou(Parte::Envio, 175.0);
    r.acabou(Parte::Tela, 180.0);
    const auto q = r.comecar(180.5, 9.0);
    ASSERT_TRUE(q);
    EXPECT_EQ(q->numero, 1u);
    EXPECT_DOUBLE_EQ(q->total, 80.5);
    EXPECT_DOUBLE_EQ(q->partes[0], 1.0);
    EXPECT_DOUBLE_EQ(q->partes[1], 70.0);
    EXPECT_DOUBLE_EQ(q->partes[2], 3.0);
    EXPECT_DOUBLE_EQ(q->partes[3], 1.0);
    EXPECT_DOUBLE_EQ(q->partes[4], 5.0);
    EXPECT_DOUBLE_EQ(q->processador, 4.0);
}

TEST(RelogioDoQuadroTest, UmQuadroNaoHerdaAsPartesDoAnterior)
{
    RelogioDoQuadro r;
    r.comecar(0.0, 0.0);
    r.acabou(Parte::Placa, 10.0);
    r.comecar(16.0, 0.0);
    r.acabou(Parte::Jogo, 20.0);
    const auto q = r.comecar(32.0, 0.0);
    ASSERT_TRUE(q);
    EXPECT_DOUBLE_EQ(q->partes[1], 0.0);
    EXPECT_DOUBLE_EQ(q->partes[2], 4.0);
}

TEST(RelogioDoQuadroTest, OResumoDizQualFoiOPior)
{
    RelogioDoQuadro r;
    for (const double t: { 0.0, 16.0, 32.0, 122.0, 138.0 })
    {
        r.comecar(t, 0.0);
    }
    const Resumo s = r.tirar();
    EXPECT_EQ(s.quadros, 4u);
    EXPECT_EQ(s.lentos, 1u);
    EXPECT_DOUBLE_EQ(s.pior, 90.0);
    EXPECT_EQ(s.qualFoiOPior, 3u);
    EXPECT_DOUBLE_EQ(s.media, 34.5);
}

TEST(RelogioDoQuadroTest, AoTirarOQuadroEmAndamentoNaoConta)
{
    RelogioDoQuadro r;
    r.comecar(0.0, 0.0);
    r.comecar(16.0, 0.0);
    r.tirar(); // no meio de uma carga longa
    EXPECT_FALSE(r.comecar(500.0, 0.0));
    const auto q = r.comecar(516.0, 0.0);
    ASSERT_TRUE(q);
    EXPECT_EQ(q->numero, 1u);
    EXPECT_DOUBLE_EQ(r.tirar().pior, 16.0);
    EXPECT_EQ(r.tirar().quadros, 0u);
}

TEST(RelogioDoQuadroTest, OResumoTrazQuantoAPlacaDesenhou)
{
    RelogioDoQuadro r;
    r.desenhou({ .quadro = 4.0, .tela = 0.5, .halo = 1.0, .sombra = 0.25, .corpos = 2.0 });
    r.desenhou({ .quadro = 8.0, .tela = 0.25, .halo = 2.0, .sombra = 0.75, .corpos = 1.0 });
    EXPECT_DOUBLE_EQ(r.ultimoDesenho().quadro, 8.0);
    const Resumo s = r.tirar();
    EXPECT_DOUBLE_EQ(s.desenho.quadro, 6.0);
    EXPECT_DOUBLE_EQ(s.desenho.tela, 0.375);
    EXPECT_DOUBLE_EQ(s.desenho.halo, 1.5);
    EXPECT_DOUBLE_EQ(s.piorDesenho.halo, 2.0);
    EXPECT_DOUBLE_EQ(s.desenho.sombra, 0.5);
    EXPECT_DOUBLE_EQ(s.desenho.corpos, 1.5);
    EXPECT_DOUBLE_EQ(s.piorDesenho.corpos, 2.0);
    EXPECT_DOUBLE_EQ(s.piorDesenho.quadro, 8.0);
    EXPECT_DOUBLE_EQ(s.piorDesenho.tela, 0.5);
    EXPECT_DOUBLE_EQ(r.tirar().desenho.quadro, 0.0); // sem medida, e nao uma divisao por zero
}
