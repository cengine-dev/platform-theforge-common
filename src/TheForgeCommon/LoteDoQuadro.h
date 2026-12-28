#pragma once

// A conta de um lote que enche e esvazia varias vezes por quadro, dentro de um
// buffer com um trecho para cada quadro em voo. So conta: nao conhece o The-Forge.
//
// Peca interna do `ForgeLote.h`. Mora separada para ter teste.

#include <cstdint>

class LoteDoQuadro
{
public:
    static constexpr uint32_t kNaoCabe = 0xffffffffu;

    /// O que falta desenhar. `noQuadro` conta do inicio do quadro; `noBuffer`, do
    /// inicio do buffer inteiro.
    struct Trecho
    {
        uint32_t noQuadro = 0;
        uint32_t noBuffer = 0;
        uint32_t quantos = 0;
    };

    void iniciar(const uint32_t tetoPorQuadro)
    {
        *this = {};
        m_teto = tetoPorQuadro;
    }

    /// Comeca o quadro `emVoo` (0, 1...), vazio.
    void abrir(const uint32_t emVoo)
    {
        m_base = emVoo * m_teto;
        m_fechados = 0;
        m_pendentes = 0;
        m_descartes = 0;
    }

    /// Onde escrever `quantos` vertices, contado do inicio do quadro. `kNaoCabe`
    /// recusa o pedido INTEIRO e conta um descarte: meio triangulo nao serve.
    [[nodiscard]] uint32_t reservar(const uint32_t quantos)
    {
        const uint32_t usados = m_fechados + m_pendentes;
        if (quantos > m_teto - usados)
        {
            ++m_descartes;
            return kNaoCabe;
        }
        m_pendentes += quantos;
        return usados;
    }

    /// O pendente vira desenho, e o proximo pedido comeca depois dele: a GPU ainda
    /// vai ler o que ja saiu.
    [[nodiscard]] Trecho fechar()
    {
        const Trecho trecho = { m_fechados, m_base + m_fechados, m_pendentes };
        m_fechados += m_pendentes;
        m_pendentes = 0;
        return trecho;
    }

    [[nodiscard]] uint32_t pendentes() const { return m_pendentes; }
    [[nodiscard]] uint32_t teto() const { return m_teto; }
    /// Pedidos recusados neste quadro.
    [[nodiscard]] uint32_t descartes() const { return m_descartes; }

private:
    uint32_t m_teto = 0;
    uint32_t m_base = 0;
    uint32_t m_fechados = 0;
    uint32_t m_pendentes = 0;
    uint32_t m_descartes = 0;
};
