#include "jogo/Mundo.h"

#include <cengine/collision3d/Walk.hpp>
#include <cengine/core/Profiler.hpp>

#include <cmath>

namespace jogo {
namespace {

using namespace cengine::collision3d;
using namespace cengine::math3d;
using cengine::physics3d::Shape;

constexpr float kPasso = 4.0f;      // m/s
constexpr float kForca = 500.0f;    // newtons, para empurrar
constexpr float kGravidade = 20.0f; // de quem anda
constexpr float kDegrau = 0.35f;
constexpr float kMetade = 9.0f;     // da sala

} // namespace

Mundo::Mundo()
{
    m_lugar.push_back({ { -kMetade, -1.0f, -kMetade }, { kMetade, 0.0f, kMetade } });
    for (const float s: { -1.0f, 1.0f })
    {
        m_lugar.push_back({ { s * kMetade - 0.3f, 0.0f, -kMetade }, { s * kMetade + 0.3f, 1.5f, kMetade } });
        m_lugar.push_back({ { -kMetade, 0.0f, s * kMetade - 0.3f }, { kMetade, 1.5f, s * kMetade + 0.3f } });
    }
    m_area = { { -2.5f, 0.0f, -7.5f }, { 2.5f, 1.5f, -3.5f } };
    for (const Vec3 onde: { Vec3{ -3.0f, kCaixa, 2.0f }, Vec3{ 0.0f, kCaixa, 1.0f }, Vec3{ 3.0f, kCaixa, 2.5f } })
    {
        m_caixas.push_back(m_fisica.add({ .shape = Shape::box({ kCaixa, kCaixa, kCaixa }), .position = onde, .mass = 30.0f }));
    }
}

void Mundo::avancar(const Vec3& direcao, const float dt)
{
    const Vec3 quer = normalized(Vec3{ direcao.x, 0.0f, direcao.z }) * kPasso;
    if (dot(quer, quer) > 0.0f)
    {
        m_giro = std::atan2(quer.x, quer.z);
    }

    {
        const cengine::core::ProfileScope mede{ "fisica" };
        m_fisica.push(standing(m_pes, kAltura, kRaio), quer, kForca);
        m_fisica.step(dt, m_lugar);
    }

    m_soltas.clear();
    m_fisica.collectBoxes(m_soltas);
    m_queda -= kGravidade * dt;
    const Walk passo = walk(standing(m_pes, kAltura, kRaio), { quer.x, m_queda, quer.z }, dt, Solids{ m_lugar, m_soltas }, kDegrau);
    m_pes = m_pes + passo.displacement;
    m_queda = passo.verticalVelocity;
}

int Mundo::entregues() const
{
    int n = 0;
    for (const auto id: m_caixas)
    {
        const Vec3 p = m_fisica.body(id).position;
        n += p.x > m_area.min.x && p.x < m_area.max.x && p.z > m_area.min.z && p.z < m_area.max.z;
    }
    return n;
}

} // namespace jogo
