#pragma once

// Quando o mouse fica preso a janela, e quando solta. So a decisao, sem Windows: o
// `TheForgeWindowManager` obedece. Testado em `test/PonteiroPresoTest.cpp`.
//
// A cena pede com `forgeui::mouse().capture(true)`. Soltar e a parte seria: um ponteiro preso
// num jogo travado, ou atras de outra janela, tira o computador das maos de quem joga.

namespace forgeponteiro {

class PonteiroPreso
{
public:
    /// Todo quadro: o que a cena quer e se a janela esta na frente. Devolve se ele fica preso.
    bool decidir(const bool querem, const bool naFrente)
    {
        if (!querem)
        {
            m_soltou = false; // a proxima cena que pedir prende na hora
        }
        else if (m_preso && !naFrente)
        {
            m_soltou = true; // ao voltar, espera o clique: quem volta pode querer so mover a janela
        }
        m_preso = querem && naFrente && !m_soltou;
        return m_preso;
    }

    /// ESC, a janela perdeu o foco, abriu um menu. `true` se ele estava preso: a tecla foi gasta nisso.
    bool soltar()
    {
        const bool estava = m_preso;
        m_soltou = m_soltou || estava;
        m_preso = false;
        return estava;
    }

    /// Um clique dentro da janela. `true` se foi para prender de novo, e nao e do jogo.
    bool clicou()
    {
        const bool prende = m_soltou;
        m_soltou = false;
        return prende;
    }

private:
    bool m_preso = false;
    bool m_soltou = false; ///< a cena quer, mas quem joga soltou
};

} // namespace forgeponteiro
