#pragma once

// CamadasDeClipes — quanto cada clipe pesa em cada parte do corpo (task 41).
//
// So conta, sem The-Forge. O corpo toca um clipe, e a CAMADA, que comeca num osso e pega tudo o
// que sai dele, toca outro por cima: as pernas andam e os bracos golpeiam.
//
// Em cada osso a soma dos pesos e sempre um, em qualquer ponto de qualquer transicao. Sem
// camada, os pesos sao os da `TransicaoDeClipes` do corpo, sem uma conta a mais.

#include "TransicaoDeClipes.h"

namespace forgeanim {

/// Um numero que vai de um valor a outro em tanto tempo.
class Rampa
{
public:
    /// Pedir de novo o valor para onde ela ja vai nao recomeca o tempo.
    void irPara(const float alvo, const float segundos)
    {
        if (alvo == m_alvo && segundos > 0.0f)
        {
            return;
        }
        m_alvo = alvo;
        m_porSegundo = segundos > 0.0f ? (alvo - m_valor) / segundos : 0.0f;
        if (m_porSegundo == 0.0f)
        {
            m_valor = alvo;
        }
    }
    void avancar(const float dt)
    {
        if (m_porSegundo == 0.0f)
        {
            return;
        }
        m_valor += m_porSegundo * (dt > 0.0f ? dt : 0.0f);
        if (m_porSegundo > 0.0f ? m_valor >= m_alvo : m_valor <= m_alvo)
        {
            m_valor = m_alvo; // exato: e com zero que a camada deixa de custar
            m_porSegundo = 0.0f;
        }
    }
    [[nodiscard]] float valor() const { return m_valor; }

private:
    float m_valor = 0.0f;
    float m_alvo = 0.0f;
    float m_porSegundo = 0.0f;
};

class CamadasDeClipes
{
public:
    void iniciar(const uint32_t quantas, const uint32_t faixa = 0)
    {
        *this = {};
        m_quantas = quantas;
        m_corpo.iniciar(quantas, faixa);
        m_camada.iniciar(quantas, faixa);
    }

    void irPara(const uint32_t faixa, const float segundos) { m_corpo.irPara(faixa, segundos); }

    /// A camada passa a tocar `faixa`. Se ela estava vazia, entra ja nela, sem passar pelo que
    /// tocou da outra vez.
    void porCima(const uint32_t faixa, const float segundos)
    {
        if (faixa >= m_quantas)
        {
            return;
        }
        m_camada.irPara(faixa, m_forca.valor() > 0.0f ? segundos : 0.0f);
        m_forca.irPara(1.0f, segundos);
    }
    void tirarDeCima(const float segundos) { m_forca.irPara(0.0f, segundos); }

    /// Quanto a camada toma do resto do corpo, de 0 a 1. No 1, ela e o corpo inteiro.
    void espalhar(const float quanto, const float segundos)
    {
        m_espalha.irPara(quanto > 0.0f ? (quanto < 1.0f ? quanto : 1.0f) : 0.0f, segundos);
    }

    void avancar(const float dt)
    {
        m_corpo.avancar(dt);
        m_camada.avancar(dt);
        m_forca.avancar(dt);
        m_espalha.avancar(dt);
    }

    [[nodiscard]] float pesoNaCamada(const uint32_t faixa) const { return misturar(faixa, m_forca.valor()); }
    [[nodiscard]] float pesoNoResto(const uint32_t faixa) const
    {
        return misturar(faixa, m_forca.valor() * m_espalha.valor());
    }
    [[nodiscard]] bool parada(const uint32_t faixa) const
    {
        return pesoNaCamada(faixa) == 0.0f && pesoNoResto(faixa) == 0.0f;
    }

    [[nodiscard]] uint32_t alvoDoCorpo() const { return m_corpo.alvo(); }
    [[nodiscard]] uint32_t alvoDaCamada() const { return m_camada.alvo(); }
    [[nodiscard]] float    forca() const { return m_forca.valor(); }

private:
    [[nodiscard]] float misturar(const uint32_t faixa, const float quanto) const
    {
        return m_corpo.peso(faixa) * (1.0f - quanto) + m_camada.peso(faixa) * quanto;
    }

    TransicaoDeClipes m_corpo;
    TransicaoDeClipes m_camada;
    Rampa             m_forca;   ///< da camada, sobre os ossos dela
    Rampa             m_espalha; ///< da camada, sobre os outros
    uint32_t          m_quantas = 0;
};

} // namespace forgeanim
