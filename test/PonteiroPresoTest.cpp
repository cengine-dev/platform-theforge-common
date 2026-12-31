#include <gtest/gtest.h>

#include "PonteiroPreso.h"

using forgeponteiro::PonteiroPreso;

TEST(PonteiroPresoTest, SoPrendeQuemPedeEComAJanelaNaFrente)
{
    PonteiroPreso p;
    EXPECT_FALSE(p.decidir(false, true));
    EXPECT_FALSE(p.decidir(true, false)); // abriu atras de outra janela
    EXPECT_TRUE(p.decidir(true, true));   // e prende quando ela vem para a frente
    EXPECT_FALSE(p.decidir(false, true)); // a cena trocou
}

TEST(PonteiroPresoTest, OPrimeiroEscSoltaEOSegundoEDoJogo)
{
    PonteiroPreso p;
    p.decidir(true, true);
    EXPECT_TRUE(p.soltar());
    EXPECT_FALSE(p.decidir(true, true)) << "a cena segue pedindo, e ele tem de continuar solto";
    EXPECT_FALSE(p.soltar());
}

TEST(PonteiroPresoTest, OCliquePrendeDeNovoENaoGolpeia)
{
    PonteiroPreso p;
    p.decidir(true, true);
    EXPECT_FALSE(p.clicou()); // preso: o clique e do jogo
    p.soltar();
    EXPECT_TRUE(p.clicou());
    EXPECT_TRUE(p.decidir(true, true));
    EXPECT_FALSE(p.clicou());
}

TEST(PonteiroPresoTest, QuemVoltaDeOutraJanelaClicaParaPrender)
{
    PonteiroPreso p;
    p.decidir(true, true);
    EXPECT_FALSE(p.decidir(true, false)); // sem aviso do Windows: so a janela da frente mudou
    EXPECT_FALSE(p.decidir(true, true));
    EXPECT_TRUE(p.clicou());
    EXPECT_TRUE(p.decidir(true, true));
}

TEST(PonteiroPresoTest, TrocarDeCenaEsqueceQueFoiSolto)
{
    PonteiroPreso p;
    p.decidir(true, true);
    p.soltar();
    p.decidir(false, true);
    EXPECT_FALSE(p.clicou());
    EXPECT_TRUE(p.decidir(true, true));
}
