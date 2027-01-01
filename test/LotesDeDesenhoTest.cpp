// Quantos corpos vao em cada comando (task 55): ninguem some, ninguem se repete, e o quadro comeca leve.

#include "LotesDeDesenho.h"

#include <gtest/gtest.h>

#include <functional>
#include <numeric>
#include <utility>
#include <vector>

using namespace forgemesh::detalhe;

namespace {

std::vector<std::pair<std::size_t, uint32_t>> lotes(const std::vector<int>& corpos, Rampa& rampa)
{
    std::vector<std::pair<std::size_t, uint32_t>> feitos;
    emLotes(corpos, rampa, std::equal_to<int>{}, [&](const std::size_t primeiro, const uint32_t quantos) { feitos.emplace_back(primeiro, quantos); });
    return feitos;
}

/// Com a rampa ja no alto: cada grupo vai inteiro.
Rampa aberta()
{
    Rampa r;
    for (int i = 0; i < 12; ++i)
    {
        (void)r.proximo(1);
    }
    return r;
}

} // namespace

TEST(LotesDeDesenhoTest, VizinhosIguaisVaoJuntosEOResto)
{
    Rampa      rampa = aberta();
    const auto feitos = lotes({ 7, 7, 7, 3, 5, 5, 7 }, rampa);
    const std::vector<std::pair<std::size_t, uint32_t>> esperado = { { 0, 3 }, { 3, 1 }, { 4, 2 }, { 6, 1 } };
    EXPECT_EQ(feitos, esperado);
}

TEST(LotesDeDesenhoTest, CadaCorpoVaiUmaVezSoENaOrdem)
{
    std::vector<int> corpos;
    for (int i = 0; i < 5000; ++i)
    {
        corpos.push_back(i / 700);
    }
    Rampa       rampa;
    std::size_t proximo = 0;
    for (const auto& [primeiro, quantos] : lotes(corpos, rampa))
    {
        ASSERT_EQ(primeiro, proximo);
        ASSERT_GT(quantos, 0u);
        ASSERT_EQ(corpos[primeiro], corpos[primeiro + quantos - 1]); // nenhum comando mistura dois grupos
        proximo += quantos;
    }
    EXPECT_EQ(proximo, corpos.size());
}

TEST(LotesDeDesenhoTest, OQuadroComecaLeveEDobra)
{
    Rampa      rampa;
    const auto feitos = lotes(std::vector<int>(4000, 1), rampa);
    ASSERT_GE(feitos.size(), 11u);
    for (std::size_t i = 0; i < 11; ++i)
    {
        EXPECT_EQ(feitos[i].second, 1u << i); // 1, 2, 4... 1024
    }
    EXPECT_EQ(feitos.size(), 12u); // o resto de uma vez
}

TEST(LotesDeDesenhoTest, ARampaEDoQuadroENaoDeCadaPasse)
{
    Rampa rampa;
    lotes(std::vector<int>(15, 1), rampa); // 1, 2, 4, 8
    EXPECT_EQ(lotes(std::vector<int>(15, 1), rampa).size(), 1u);
}

TEST(LotesDeDesenhoTest, SemCorpoNaoHaComando)
{
    Rampa rampa;
    EXPECT_TRUE(lotes({}, rampa).empty());
}
