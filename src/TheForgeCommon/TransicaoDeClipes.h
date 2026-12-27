#pragma once

// TransicaoDeClipes — quanto cada clipe pesa enquanto um da lugar ao outro.
//
// **EXPERIMENTAL** (cengine, ADR 0004): pode mudar ate a arena usar.
//
// So conta, sem The-Forge: por isso e testavel sem janela (a suite do `diorama`
// a cobre). Quem aplica os pesos aos clipes e o `ForgeAnimation.h`.
//
// ## Por que nao o CROSS_DISSOLVE do The-Forge
//
// Ele percorre os clipes NA ORDEM em que foram registrados: ir do 1o ao 3o
// passaria pelo 2o. Um personagem vai de parado para atacando sem andar no meio.
//
// ## A interrupcao
//
// A transicao parte dos pesos de AGORA, e nao de "um clipe em 1 e o resto em 0".
// Trocar de ideia no meio (andar -> parar -> andar, em menos de um fade) nao da
// salto, e e o caso comum com um jogador no teclado.

#include <cstdint>

namespace forgeanim {

/// O teto do The-Forge (`MAX_NUM_CLIPS`), conferido no `ForgeAnimation.h`.
inline constexpr uint32_t kMaxFaixas = 10;

class TransicaoDeClipes
{
public:
    /// Comeca com `faixa` valendo 1 e as outras 0.
    void iniciar(const uint32_t quantas, const uint32_t faixa = 0)
    {
        m_quantas = quantas < kMaxFaixas ? quantas : kMaxFaixas;
        m_alvo = faixa < m_quantas ? faixa : 0;
        m_tempo = 0.0f;
        m_duracao = 0.0f;
        for (uint32_t i = 0; i < kMaxFaixas; ++i)
        {
            m_pesos[i] = (i == m_alvo && m_quantas > 0) ? 1.0f : 0.0f;
            m_partida[i] = m_pesos[i];
        }
    }

    /// Passa para `faixa` ao longo de `segundos`. Zero ou menos troca na hora.
    /// Faixa invalida e ignorada.
    void irPara(const uint32_t faixa, const float segundos)
    {
        if (faixa >= m_quantas)
        {
            return;
        }
        if (!(segundos > 0.0f))
        {
            iniciar(m_quantas, faixa);
            return;
        }
        m_alvo = faixa;
        m_tempo = 0.0f;
        m_duracao = segundos;
        for (uint32_t i = 0; i < m_quantas; ++i)
        {
            m_partida[i] = m_pesos[i];
        }
    }

    void avancar(const float dt)
    {
        if (m_duracao <= 0.0f)
        {
            return;
        }
        m_tempo += dt > 0.0f ? dt : 0.0f;
        const float t = m_tempo < m_duracao ? m_tempo / m_duracao : 1.0f;
        for (uint32_t i = 0; i < m_quantas; ++i)
        {
            const float chegada = (i == m_alvo) ? 1.0f : 0.0f;
            m_pesos[i] = m_partida[i] + (chegada - m_partida[i]) * t;
        }
        if (t >= 1.0f)
        {
            // Zero EXATO: e com peso zero que o The-Forge deixa de amostrar o
            // clipe, e um resto de 1e-8 pagaria a conta inteira.
            iniciar(m_quantas, m_alvo);
        }
    }

    [[nodiscard]] float    peso(const uint32_t faixa) const { return faixa < m_quantas ? m_pesos[faixa] : 0.0f; }
    [[nodiscard]] uint32_t alvo() const { return m_alvo; }
    [[nodiscard]] bool     emTransicao() const { return m_duracao > 0.0f; }

private:
    float    m_pesos[kMaxFaixas] = {};
    float    m_partida[kMaxFaixas] = {};
    uint32_t m_quantas = 0;
    uint32_t m_alvo = 0;
    float    m_tempo = 0.0f;
    float    m_duracao = 0.0f; // 0 = parada
};

} // namespace forgeanim
