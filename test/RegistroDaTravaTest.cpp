#include "RegistroDaTrava.h"

#include <gtest/gtest.h>

namespace {

using forgetrava::Quadro;
using forgetrava::onde;

/// 1 inicio, 2 sombra, 3 cubo, 4 opacos, 5 cubo, 6 lajes, 7 fim.
Quadro quadro(const uint32_t comecou, const uint32_t terminou)
{
    return { { { "inicio", true }, { "sombra", true }, { "cubo.bin" }, { "opacos", true }, { "cubo.bin" }, { "lajes.bin" }, { "fim", true } },
             comecou,
             terminou };
}

} // namespace

TEST(RegistroDaTravaTest, UmDesenhoSoTemNomeEParteDoQuadro)
{
    EXPECT_EQ(onde(quadro(6, 6)), "em 'opacos': 'lajes.bin' (6 de 7)");
    EXPECT_EQ(onde(quadro(3, 3)), "em 'sombra': 'cubo.bin' (3 de 7)"); // o mesmo objeto, noutra parte
}

TEST(RegistroDaTravaTest, VariosEmAndamentoVaoDoPrimeiroAoUltimo)
{
    EXPECT_EQ(onde(quadro(6, 3)), "em 'sombra': de 'cubo.bin' a 'lajes.bin' (3 a 6 de 7)");
}

TEST(RegistroDaTravaTest, NoComecoDeUmaParteAindaNaoHaObjeto)
{
    EXPECT_EQ(onde(quadro(4, 4)), "em 'opacos' (4 de 7)");
}

TEST(RegistroDaTravaTest, QuemAcabouOuNemComecouNaoSeCulpa)
{
    EXPECT_EQ(onde(quadro(7, 7)), "");
    EXPECT_EQ(onde(quadro(0, 0)), "");
    EXPECT_EQ(onde({}), "");
}

TEST(RegistroDaTravaTest, ComecouENadaTerminou)
{
    EXPECT_EQ(onde(quadro(2, 0)), "em 'inicio': de 'inicio' a 'sombra' (1 a 2 de 7)");
}

TEST(RegistroDaTravaTest, NumeroEstragadoNaoSaiDaLista)
{
    EXPECT_EQ(onde(quadro(4000, 3)), ""); // a memoria de uma placa que caiu pode vir com qualquer coisa
    EXPECT_EQ(onde(quadro(3, 5)), "em 'opacos': 'cubo.bin' (5 de 7)");
}
