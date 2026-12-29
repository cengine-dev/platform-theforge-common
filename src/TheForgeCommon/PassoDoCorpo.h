#pragma once

// PassoDoCorpo — para onde apontam as pernas de quem olha para um lado e anda para outro
// (task 42).
//
// So conta, sem The-Forge. O tronco olha para o alvo, e as pernas seguem o caminho. Ate certo
// angulo o tronco torce; alem dele, as pernas se viram e andam PARA TRAS.
//
// Os angulos sao em radianos, em volta do eixo vertical: zero olha para +Z, como o
// `atan2(x, z)` de uma direcao.

#include <cmath>

namespace forgeanim {

struct AjusteDoPasso
{
    float maiorTorcao = 1.2f; ///< do tronco sobre as pernas, para cada lado
    float folga = 0.26f;      ///< alem de 90 graus, antes de trocar frente por tras; evita o vaivem
    float tronco = 25.0f;     ///< radianos por segundo: meia-volta em 0,13 s
    float pernas = 14.0f;     ///< idem, das pernas sob o tronco
};

class PassoDoCorpo
{
public:
    static constexpr float kPi = 3.14159265f;

    /// O mesmo angulo, entre -pi e pi.
    [[nodiscard]] static float dobrar(const float angulo) { return std::remainder(angulo, 2.0f * kPi); }

    void iniciar(const float giro)
    {
        m_tronco = dobrar(giro);
        m_pernas = 0.0f;
        m_paraTras = false;
    }

    /// `olhar` e para onde o tronco quer apontar; `rumo`, para onde o corpo anda, e so vale se
    /// ele `anda`. Uma vez por quadro.
    void avancar(const float olhar, const bool anda, const float rumo, const float dt, const AjusteDoPasso& ajuste = {})
    {
        const float virou = limitar(dobrar(olhar - m_tronco), ajuste.tronco * dt);
        m_tronco = dobrar(m_tronco + virou);

        float querem = 0.0f; // as pernas, a partir de para onde se olha
        if (anda)
        {
            const float desvio = dobrar(rumo - olhar);
            const float limite = 0.5f * kPi + (m_paraTras ? -ajuste.folga : ajuste.folga);
            m_paraTras = std::fabs(desvio) > limite;
            querem = m_paraTras ? dobrar(desvio + kPi) : desvio;
        }
        else
        {
            m_paraTras = false;
        }

        // As pernas ficam onde estavam enquanto o tronco vira, e entao vao para o lugar delas. Por
        // serem um desvio limitado, e nao um angulo solto, elas passam sempre pela FRENTE do corpo.
        m_pernas = limitar(m_pernas - virou, ajuste.maiorTorcao);
        m_pernas += limitar(limitar(querem, ajuste.maiorTorcao) - m_pernas, ajuste.pernas * dt);
    }

    /// Para onde o tronco aponta. Chega a `olhar` depressa, e nao na hora.
    [[nodiscard]] float tronco() const { return m_tronco; }
    /// Para onde as pernas apontam: e o giro com que se desenha o corpo.
    [[nodiscard]] float pernas() const { return dobrar(m_tronco + m_pernas); }
    /// Quanto torcer o tronco sobre elas, no `twistLayer`.
    [[nodiscard]] float torcao() const { return -m_pernas; }
    /// O passo toca ao contrario: `setSpeed` com ritmo negativo.
    [[nodiscard]] bool paraTras() const { return m_paraTras; }

private:
    [[nodiscard]] static float limitar(const float v, const float maior)
    {
        return v > maior ? maior : (v < -maior ? -maior : v);
    }

    float m_tronco = 0.0f;
    float m_pernas = 0.0f; ///< a partir do tronco
    bool  m_paraTras = false;
};

} // namespace forgeanim
