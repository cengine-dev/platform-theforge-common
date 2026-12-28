#pragma once

// Particulas — o MOVIMENTO de uma explosao de pontos (task 26).
//
// **EXPERIMENTAL** (cengine, ADR 0004). So conta, sem The-Forge: a suite do
// `diorama` a cobre. Quem desenha e o `forgemesh::drawBillboard`:
//
//     Particulas faiscas{ 256 };
//     faiscas.explodir(kGolpe, ponto);                 // quando o golpe acerta
//     faiscas.avancar(dt);                             // uma vez por quadro
//     for (const auto& b : faiscas.vivas()) forgemesh::drawBillboard(b);

#include "ForgeMeshDesc.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

/// Uma explosao: `quantas` particulas saindo do mesmo ponto, para todo lado.
struct Explosao
{
    uint32_t quantas = 24;
    float    velocidade = 4.0f; ///< a da mais rapida, em unidades por segundo
    float    vida = 0.5f;       ///< a da mais longa, em segundos
    float    tamanho = 0.12f;   ///< raio ao nascer; encolhe ate zero
    float    gravidade = 9.0f;  ///< quanto cai por segundo ao quadrado
    float    cor[3] = { 1.0f, 0.8f, 0.3f };
    /// 1 soma luz (faisca); 0 cobre o que esta atras (poeira, fumaca).
    float brilho = 1.0f;
};

class Particulas
{
public:
    /// Passando de `teto`, as novas nao nascem: as que ja voam nao somem.
    explicit Particulas(const uint32_t teto, const uint32_t semente = 1u) : m_teto(teto), m_sorte(semente ? semente : 1u)
    {
        m_vivas.reserve(teto);
        m_dados.reserve(teto);
    }

    void explodir(const Explosao& e, const float (&onde)[3])
    {
        for (uint32_t i = 0; i < e.quantas && m_vivas.size() < m_teto && e.vida > 0.0f; ++i)
        {
            // Direcao uniforme na esfera: altura uniforme e giro uniforme.
            const float y = 2.0f * sortear() - 1.0f;
            const float giro = 6.2831853f * sortear();
            const float raio = std::sqrt(1.0f - y * y);
            const float rapidez = e.velocidade * (0.35f + 0.65f * sortear());

            Dado d = {};
            d.velocidade[0] = raio * std::cos(giro) * rapidez;
            d.velocidade[1] = y * rapidez;
            d.velocidade[2] = raio * std::sin(giro) * rapidez;
            d.vida = d.resta = e.vida * (0.5f + 0.5f * sortear());
            d.tamanho = e.tamanho;
            d.gravidade = e.gravidade;
            m_dados.push_back(d);

            forgemesh::Billboard b = {};
            for (int k = 0; k < 3; ++k)
            {
                b.position[k] = onde[k];
                b.color[k] = e.cor[k];
            }
            b.radius = e.tamanho;
            b.glow = e.brilho;
            m_vivas.push_back(b);
        }
    }

    void avancar(const float dt)
    {
        for (std::size_t i = 0; i < m_vivas.size();)
        {
            Dado& d = m_dados[i];
            d.resta -= dt;
            if (d.resta <= 0.0f)
            {
                m_dados[i] = m_dados.back();
                m_dados.pop_back();
                m_vivas[i] = m_vivas.back();
                m_vivas.pop_back();
                continue; // a que veio do fim ainda nao andou
            }
            forgemesh::Billboard& b = m_vivas[i];
            d.velocidade[1] -= d.gravidade * dt;
            for (int k = 0; k < 3; ++k)
            {
                b.position[k] += d.velocidade[k] * dt;
            }
            const float jovem = d.resta / d.vida; // 1 ao nascer, 0 ao morrer
            b.radius = d.tamanho * jovem;
            b.color[3] = jovem;
            ++i;
        }
    }

    void limpar()
    {
        m_vivas.clear();
        m_dados.clear();
    }

    [[nodiscard]] const std::vector<forgemesh::Billboard>& vivas() const { return m_vivas; }

private:
    struct Dado
    {
        float velocidade[3] = {};
        float vida = 0.0f;
        float resta = 0.0f;
        float tamanho = 0.0f;
        float gravidade = 0.0f;
    };

    /// [0, 1). Sequencia propria, e nao `rand()`: a mesma semente da a mesma
    /// explosao, e e isso que a deixa testavel.
    float sortear()
    {
        m_sorte ^= m_sorte << 13;
        m_sorte ^= m_sorte >> 17;
        m_sorte ^= m_sorte << 5;
        return (float)(m_sorte >> 8) / 16777216.0f;
    }

    uint32_t                          m_teto;
    uint32_t                          m_sorte;
    std::vector<forgemesh::Billboard> m_vivas;
    std::vector<Dado>                 m_dados; // o indice e o mesmo de `m_vivas`
};
