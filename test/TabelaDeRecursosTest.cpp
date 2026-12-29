#include <gtest/gtest.h>

#include "TabelaDeRecursos.h"

#include <vector>

namespace {

constexpr uint32_t kQuadros = 2; // os quadros em voo do casco

struct TabelaDeRecursosTest : testing::Test
{
    TabelaDeRecursos      tabela;
    std::vector<uint32_t> soltas;

    void SetUp() override { tabela.iniciar(2); }
    void quadro()
    {
        tabela.passarQuadro([this](const uint32_t vaga) { soltas.push_back(vaga); });
    }
};

} // namespace

TEST_F(TabelaDeRecursosTest, OHandleMorreNaHoraEORecursoSoDepoisDaGpu)
{
    const uint32_t h = tabela.ocupar();
    ASSERT_TRUE(tabela.vale(h));

    EXPECT_TRUE(tabela.aposentar(h, kQuadros));
    EXPECT_FALSE(tabela.vale(h));
    EXPECT_EQ(tabela.esperando(), 1u);

    quadro(); // a GPU pode estar desenhando o quadro em que ele foi liberado
    EXPECT_TRUE(soltas.empty());
    quadro();
    EXPECT_EQ(soltas, std::vector<uint32_t>{ TabelaDeRecursos::vagaDe(h) });
    quadro();
    EXPECT_EQ(soltas.size(), 1u); // uma vez so
}

TEST_F(TabelaDeRecursosTest, OHandleAntigoNaoApontaParaONovoRecurso)
{
    const uint32_t antigo = tabela.ocupar();
    tabela.aposentar(antigo, kQuadros);
    quadro();
    quadro();

    const uint32_t novo = tabela.ocupar();
    EXPECT_EQ(TabelaDeRecursos::vagaDe(novo), TabelaDeRecursos::vagaDe(antigo)); // mesma vaga
    EXPECT_TRUE(tabela.vale(novo));
    EXPECT_FALSE(tabela.vale(antigo));
    EXPECT_FALSE(tabela.aposentar(antigo, kQuadros)); // e nao libera o novo por engano
    EXPECT_TRUE(tabela.vale(novo));
}

TEST_F(TabelaDeRecursosTest, VagaEsperandoAGpuNaoEReocupada)
{
    const uint32_t a = tabela.ocupar();
    (void)tabela.ocupar();
    tabela.aposentar(a, kQuadros);
    EXPECT_FALSE(tabela.temVaga());
    EXPECT_EQ(tabela.ocupar(), TabelaDeRecursos::kInvalido);
    quadro();
    quadro();
    EXPECT_TRUE(tabela.temVaga());
}

TEST_F(TabelaDeRecursosTest, RecarregarMuitasVezesNaoAcumula)
{
    uint32_t h = tabela.ocupar();
    for (int i = 0; i < 200000; ++i) // passa da volta da geracao
    {
        tabela.aposentar(h, kQuadros);
        const uint32_t novo = tabela.ocupar();
        ASSERT_NE(novo, TabelaDeRecursos::kInvalido);
        ASSERT_NE(novo, h);
        h = novo;
        quadro();
        quadro();
        soltas.clear();
    }
    EXPECT_EQ(tabela.vivos(), 1u);
    EXPECT_EQ(tabela.esperando(), 0u);
}

TEST(TabelaDeRecursosVaziaTest, HandleInvalidoNuncaVale)
{
    TabelaDeRecursos tabela;
    EXPECT_FALSE(tabela.vale(0));
    EXPECT_FALSE(tabela.vale(TabelaDeRecursos::kInvalido));
    EXPECT_FALSE(tabela.temVaga());
}

// Os atores do `forgeanim`: nada deles esta na GPU.
TEST(TabelaDeRecursosSemEsperaTest, AVagaVoltaNaHoraEOHandleAntigoNaoVale)
{
    TabelaDeRecursos      tabela{ 1 };
    std::vector<uint32_t> soltas;
    const auto            soltar = [&soltas](const uint32_t vaga) { soltas.push_back(vaga); };

    const uint32_t antigo = tabela.ocupar();
    EXPECT_EQ(tabela.ocupar(), TabelaDeRecursos::kInvalido);
    EXPECT_TRUE(tabela.aposentar(antigo, 0));
    tabela.passarQuadro(soltar);
    EXPECT_EQ(soltas.size(), 1u);

    const uint32_t novo = tabela.ocupar();
    EXPECT_NE(novo, TabelaDeRecursos::kInvalido);
    EXPECT_FALSE(tabela.vale(antigo));
    EXPECT_FALSE(tabela.aposentar(antigo, 0)); // destruir duas vezes nao leva o novo junto
    tabela.passarQuadro(soltar);
    EXPECT_EQ(soltas.size(), 1u);
    EXPECT_TRUE(tabela.vale(novo));
    EXPECT_FALSE(tabela.vale(TabelaDeRecursos::kInvalido));
}

// Um esqueleto e os atores que o usam.
TEST(TabelaDeRecursosPresaTest, OPresoSoSaiDepoisQueTodosLargam)
{
    TabelaDeRecursos tabela{ 1 };
    const uint32_t   rig = tabela.ocupar();
    tabela.prender(rig);
    tabela.prender(rig);

    EXPECT_FALSE(tabela.aposentar(rig, 0));
    EXPECT_TRUE(tabela.vale(rig)); // recusado, e continua servindo a quem o usa
    tabela.largar(rig);
    EXPECT_FALSE(tabela.aposentar(rig, 0));
    tabela.largar(rig);
    EXPECT_TRUE(tabela.aposentar(rig, 0));
    tabela.passarQuadro([](uint32_t) {});

    // O proximo dono da vaga nasce solto, e o handle antigo nao o prende nem larga.
    const uint32_t novo = tabela.ocupar();
    tabela.prender(rig);
    EXPECT_EQ(tabela.presos(novo), 0u);
    tabela.prender(novo);
    tabela.largar(rig);
    EXPECT_EQ(tabela.presos(novo), 1u);
}

TEST(TabelaDeRecursosPresaTest, LargarAMaisNaoDaAVolta)
{
    TabelaDeRecursos tabela{ 1 };
    const uint32_t   h = tabela.ocupar();
    tabela.largar(h);
    EXPECT_EQ(tabela.presos(h), 0u);
    EXPECT_EQ(tabela.presos(TabelaDeRecursos::kInvalido), 0u);
    EXPECT_TRUE(tabela.aposentar(h, 0));
}

TEST_F(TabelaDeRecursosTest, AposentarTodasLiberaEInvalida)
{
    TabelaDeRecursos t{ 2 };
    const uint32_t   a = t.ocupar();
    const uint32_t   b = t.ocupar();
    t.prender(b);
    t.aposentarTodas();
    EXPECT_FALSE(t.vale(a));
    EXPECT_FALSE(t.vale(b));
    const uint32_t c = t.ocupar();
    EXPECT_TRUE(t.vale(c));
    EXPECT_NE(c, a);
    EXPECT_EQ(t.vivos(), 1u);
    EXPECT_EQ(t.presos(c), 0u);
}
