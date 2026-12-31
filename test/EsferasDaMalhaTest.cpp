#include <gtest/gtest.h>

#include "EsferasDaMalha.h"

#include <cengine/math3d/Transform.hpp>

#include <array>
#include <cmath>
#include <random>

using namespace forgemesh;
using namespace cengine::math3d;

namespace {

struct Malha
{
    std::vector<std::array<float, 3>>    posicoes;
    std::vector<std::array<uint16_t, 4>> juntas;
    std::vector<std::array<float, 4>>    pesos;

    [[nodiscard]] EsferasDaMalha medir(const uint32_t quantas) const
    {
        const auto n = (uint32_t)posicoes.size();
        return medirMalha({ posicoes.data(), 12, n }, { juntas.data(), 8, n }, { pesos.data(), 16, n }, quantas);
    }
};

} // namespace

TEST(EsferasDaMalhaTest, NenhumVerticeSaiDaEsferaEmPoseNenhuma)
{
    constexpr uint32_t kJuntas = 5;
    std::mt19937       motor(49);
    const auto         entre = [&](const float a, const float b) { return std::uniform_real_distribution<float>(a, b)(motor); };
    for (int caso = 0; caso < 200; ++caso)
    {
        Malha m;
        for (int i = 0; i < 80; ++i)
        {
            m.posicoes.push_back({ entre(-1, 1), entre(0, 3), entre(-1, 1) });
            m.juntas.push_back({ (uint16_t)(motor() % kJuntas), (uint16_t)(motor() % kJuntas), (uint16_t)(motor() % kJuntas), 0 });
            const float a = entre(0, 1), b = entre(0, 1.0f - a);
            m.pesos.push_back({ a, b, 1.0f - a - b, 0.0f });
        }
        std::vector<Mat4> poses(kJuntas);
        for (Mat4& p : poses)
        {
            p = matrix({ .position = { entre(-2, 2), entre(-2, 2), entre(-2, 2) }, .rotation = fromAxisAngle({ entre(-1, 1), 1.0f, entre(-1, 1) }, entre(0, 6)) });
        }
        const Sphere s = m.medir(kJuntas).naPose(poses);
        for (std::size_t i = 0; i < m.posicoes.size(); ++i)
        {
            const Vec3 v = { m.posicoes[i][0], m.posicoes[i][1], m.posicoes[i][2] };
            Vec3       naPose = {};
            for (int k = 0; k < 4; ++k)
            {
                naPose = naPose + transformed(poses[m.juntas[i][k]], Sphere{ v, 0.0f }).center * m.pesos[i][k];
            }
            ASSERT_LE(length(naPose - s.center), s.radius) << "caso " << caso;
        }
    }
}

TEST(EsferasDaMalhaTest, OQueNaoSeSabeLerNaoTemTamanho)
{
    const std::array<float, 3> um = { 1.0f, 2.0f, 3.0f };
    EXPECT_TRUE(std::isinf(medirMalha({}).repouso.radius));
    EXPECT_TRUE(std::isinf(medirMalha({ um.data(), 8, 1 }).repouso.radius)); // posicao empacotada
    EXPECT_EQ(medirMalha({ um.data(), 12, 1 }).repouso.radius, 0.0f);

    // Uma junta que nao existe, e uma pose com outro numero de juntas.
    Malha m;
    m.posicoes = { um };
    m.juntas = { { 9, 0, 0, 0 } };
    m.pesos = { { 1.0f, 0.0f, 0.0f, 0.0f } };
    EXPECT_TRUE(m.medir(2).porJunta.empty());
    EXPECT_TRUE(std::isinf(m.medir(10).naPose(std::vector<Mat4>(3)).radius));
}

TEST(EsferasDaMalhaTest, JuntaSemVerticeNaoIncha)
{
    Malha m;
    m.posicoes = { { 0.0f, 0.0f, 0.0f }, { 2.0f, 0.0f, 0.0f } };
    m.juntas = { { 0, 0, 0, 0 }, { 0, 0, 0, 0 } };
    m.pesos = { { 1.0f, 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f, 0.0f } };
    const std::vector<Mat4> poses = { Mat4::identity(), matrix({ .position = { 90.0f, 0.0f, 0.0f } }) };
    EXPECT_NEAR(m.medir(2).naPose(poses).radius, 1.01f, 1e-4f);
}
