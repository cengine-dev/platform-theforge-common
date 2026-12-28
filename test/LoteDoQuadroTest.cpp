#include <gtest/gtest.h>

#include "LoteDoQuadro.h"

#include <random>
#include <vector>

namespace {

LoteDoQuadro lote(const uint32_t teto, const uint32_t emVoo = 0)
{
    LoteDoQuadro l;
    l.iniciar(teto);
    l.abrir(emVoo);
    return l;
}

} // namespace

TEST(LoteDoQuadroTest, CadaPedidoComecaOndeOAnteriorTerminou)
{
    LoteDoQuadro l = lote(12);
    EXPECT_EQ(l.reservar(6), 0u);
    EXPECT_EQ(l.reservar(3), 6u);
    EXPECT_EQ(l.pendentes(), 9u);
}

TEST(LoteDoQuadroTest, DepoisDeDesenharContinuaDeOndeParou)
{
    LoteDoQuadro l = lote(12, 2); // o terceiro quadro em voo: o trecho dele comeca em 24
    (void)l.reservar(6);

    const auto primeiro = l.fechar();
    EXPECT_EQ(primeiro.noQuadro, 0u);
    EXPECT_EQ(primeiro.noBuffer, 24u);
    EXPECT_EQ(primeiro.quantos, 6u);
    EXPECT_EQ(l.pendentes(), 0u);

    EXPECT_EQ(l.reservar(3), 6u); // por cima do que a GPU ainda vai ler, nunca
    const auto segundo = l.fechar();
    EXPECT_EQ(segundo.noBuffer, 30u);
    EXPECT_EQ(segundo.quantos, 3u);
}

TEST(LoteDoQuadroTest, CabeExatamenteOTetoENadaMais)
{
    LoteDoQuadro l = lote(6);
    EXPECT_EQ(l.reservar(6), 0u);
    EXPECT_EQ(l.reservar(1), LoteDoQuadro::kNaoCabe);
    EXPECT_EQ(l.descartes(), 1u);
}

TEST(LoteDoQuadroTest, DesenharNaoDevolveEspacoNoMesmoQuadro)
{
    LoteDoQuadro l = lote(6);
    (void)l.reservar(6);
    (void)l.fechar();
    EXPECT_EQ(l.reservar(3), LoteDoQuadro::kNaoCabe);
}

TEST(LoteDoQuadroTest, OPedidoQueNaoCabeERecusadoInteiroEOMenorAindaEntra)
{
    LoteDoQuadro l = lote(8);
    (void)l.reservar(6);
    EXPECT_EQ(l.reservar(3), LoteDoQuadro::kNaoCabe);
    EXPECT_EQ(l.pendentes(), 6u); // nao ficou metade
    EXPECT_EQ(l.reservar(2), 6u);
    EXPECT_EQ(l.descartes(), 1u);
}

TEST(LoteDoQuadroTest, OQuadroNovoComecaVazioESemDescartes)
{
    LoteDoQuadro l = lote(3);
    (void)l.reservar(3);
    (void)l.reservar(3);
    l.abrir(1);
    EXPECT_EQ(l.descartes(), 0u);
    EXPECT_EQ(l.reservar(3), 0u);
    EXPECT_EQ(l.fechar().noBuffer, 3u);
}

TEST(LoteDoQuadroTest, SemIniciarNadaCabe)
{
    LoteDoQuadro l;
    EXPECT_EQ(l.reservar(2), LoteDoQuadro::kNaoCabe);
    EXPECT_EQ(l.teto(), 0u);
}

TEST(LoteDoQuadroTest, UmPedidoEnormeNaoDaAVolta)
{
    LoteDoQuadro l = lote(10);
    (void)l.reservar(4);
    EXPECT_EQ(l.reservar(0xfffffffeu), LoteDoQuadro::kNaoCabe);
}

TEST(LoteDoQuadroTest, NuncaEscreveDuasVezesNoMesmoLugarNemForaDoTrecho)
{
    std::mt19937 motor{ 20261228 };
    LoteDoQuadro l;
    l.iniciar(300);
    for (uint32_t quadro = 0; quadro < 200; ++quadro)
    {
        const uint32_t    emVoo = quadro % 2;
        std::vector<int>  escritas(600, 0);
        std::vector<bool> desenhado(600, false);
        l.abrir(emVoo);
        for (int i = 0; i < 80; ++i)
        {
            const uint32_t quantos = 1 + motor() % 6;
            const uint32_t onde = l.reservar(quantos);
            for (uint32_t k = 0; onde != LoteDoQuadro::kNaoCabe && k < quantos; ++k)
            {
                const uint32_t v = emVoo * 300 + onde + k;
                ASSERT_LT(v, (emVoo + 1) * 300);
                ASSERT_EQ(++escritas[v], 1);
            }
            if (motor() % 5 == 0 || i == 79)
            {
                const auto t = l.fechar();
                for (uint32_t k = 0; k < t.quantos; ++k)
                {
                    ASSERT_FALSE(desenhado[t.noBuffer + k]);
                    desenhado[t.noBuffer + k] = true;
                }
            }
        }
        for (std::size_t v = 0; v < escritas.size(); ++v)
        {
            ASSERT_EQ(escritas[v] == 1, desenhado[v]) << v; // tudo o que foi escrito sai
        }
    }
}
