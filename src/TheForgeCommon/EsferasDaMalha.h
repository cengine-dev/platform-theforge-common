#pragma once

// EsferasDaMalha — o tamanho de uma malha, para nao desenhar o que esta fora da vista (task 49).
//
// So conta, sem The-Forge. Testado em `test/EsferasDaMalhaTest.cpp`.
//
// Uma malha com esqueleto sai da esfera de repouso: um braco erguido passa dela. Por isso cada junta
// tem a sua, com os vertices que ela puxa. Um vertice na pose e a mistura do que cada junta dele faria,
// e a esfera em volta de todas elas tem de conte-lo.

#include <cengine/math3d/Bounds.hpp>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <span>
#include <vector>

namespace forgemesh {

/// Uma coluna de vertices como o arquivo a guarda: `passo` bytes de um para o outro.
struct ColunaDeVertices
{
    const void* dados = nullptr;
    uint32_t    passo = 0;
    uint32_t    quantos = 0;

    template <typename T>
    void ler(const uint32_t i, T& valor) const
    {
        std::memcpy(&valor, static_cast<const uint8_t*>(dados) + (std::size_t)i * passo, sizeof(T));
    }
    template <typename T>
    [[nodiscard]] bool guarda() const
    {
        return dados != nullptr && quantos > 0 && passo >= sizeof(T);
    }
};

struct EsferasDaMalha
{
    /// Sem saber o tamanho, ela aparece sempre: desenhar a mais e so lento, e a menos e um corpo que some.
    cengine::math3d::Sphere              repouso = { {}, std::numeric_limits<float>::infinity() };
    std::vector<cengine::math3d::Sphere> porJunta; ///< vazia sem esqueleto

    /// A malha na pose, no espaco dela. `poses`: uma matriz por junta da MALHA.
    [[nodiscard]] cengine::math3d::Sphere naPose(const std::span<const cengine::math3d::Mat4> poses) const
    {
        if (porJunta.empty() || poses.size() != porJunta.size())
        {
            return { {}, std::numeric_limits<float>::infinity() };
        }
        static std::vector<cengine::math3d::Sphere> levadas; // uma vez por corpo por quadro: sem pedir memoria
        levadas.clear();
        for (std::size_t i = 0; i < porJunta.size(); ++i)
        {
            levadas.push_back(transformed(poses[i], porJunta[i]));
        }
        cengine::math3d::Sphere s = enclosing(levadas);
        s.radius *= 1.01f; // os pesos somam 1 a menos de arredondamento
        return s;
    }
};

/// `juntas` e `pesos`: os quatro de cada vertice, so com esqueleto. O que nao se souber ler fica sem
/// tamanho, e aparece sempre.
[[nodiscard]] inline EsferasDaMalha medirMalha(const ColunaDeVertices& posicoes, const ColunaDeVertices& juntas = {},
                                               const ColunaDeVertices& pesos = {}, const uint32_t quantasJuntas = 0)
{
    using namespace cengine::math3d;
    struct Quatro
    {
        uint16_t v[4];
    };
    struct Pesos
    {
        float v[4];
    };
    struct Tres
    {
        float v[3];
    };

    EsferasDaMalha medida;
    if (!posicoes.guarda<Tres>())
    {
        return medida;
    }
    std::vector<Vec3> pontos(posicoes.quantos);
    for (uint32_t i = 0; i < posicoes.quantos; ++i)
    {
        Tres p = {};
        posicoes.ler(i, p);
        pontos[i] = { p.v[0], p.v[1], p.v[2] };
    }
    medida.repouso = enclosing(pontos);

    if (quantasJuntas == 0 || !juntas.guarda<Quatro>() || !pesos.guarda<Pesos>() || juntas.quantos != posicoes.quantos ||
        pesos.quantos != posicoes.quantos)
    {
        return medida;
    }
    std::vector<std::vector<Vec3>> daJunta(quantasJuntas);
    for (uint32_t i = 0; i < posicoes.quantos; ++i)
    {
        Quatro quais = {};
        Pesos  quanto = {};
        juntas.ler(i, quais);
        pesos.ler(i, quanto);
        for (int k = 0; k < 4; ++k)
        {
            if (quanto.v[k] <= 0.0f)
            {
                continue;
            }
            if (quais.v[k] >= quantasJuntas)
            {
                return medida; // o arquivo nao e o que se pensa
            }
            daJunta[quais.v[k]].push_back(pontos[i]);
        }
    }
    for (const std::vector<Vec3>& grupo : daJunta)
    {
        medida.porJunta.push_back(enclosing(grupo));
    }
    return medida;
}

} // namespace forgemesh
