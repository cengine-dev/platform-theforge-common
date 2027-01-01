#pragma once

// LotesDeDesenho — quantos corpos vao em cada comando (task 55). So a conta: nada de placa, e por isso se testa.
//
// Corpos de mesma malha e mesmo material vao juntos, num comando so. Quem chama ja os pos lado a lado.

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace forgemesh::detalhe {

/// Quantos corpos o proximo comando do quadro pode levar: 1, 2, 4, 8...
///
/// Existe por medicao (task 50): a placa do dono travava quando o quadro comecava com trabalho pesado. Um
/// comando com mil corpos logo no comeco seria isso de volta, e dobrar aos poucos custa dez comandos.
class Rampa
{
public:
    [[nodiscard]] uint32_t proximo(const std::size_t querem)
    {
        const uint32_t vao = (uint32_t)std::min<std::size_t>(querem, m_teto);
        m_teto = m_teto < kBasta ? m_teto * 2u : 0xffffffffu;
        return vao;
    }

private:
    static constexpr uint32_t kBasta = 1024;
    uint32_t                  m_teto = 1;
};

/// Divide `corpos` em comandos, na ordem em que vieram: `desenhar(primeiro, quantos)` para cada um.
/// `iguais(a, b)`: os dois cabem no mesmo comando?
template <typename Corpos, typename Iguais, typename Desenhar>
void emLotes(const Corpos& corpos, Rampa& rampa, const Iguais& iguais, const Desenhar& desenhar)
{
    for (std::size_t i = 0; i < corpos.size();)
    {
        std::size_t fim = i + 1;
        while (fim < corpos.size() && iguais(corpos[i], corpos[fim]))
        {
            ++fim;
        }
        while (i < fim)
        {
            const uint32_t quantos = rampa.proximo(fim - i);
            desenhar(i, quantos);
            i += quantos;
        }
    }
}

} // namespace forgemesh::detalhe
